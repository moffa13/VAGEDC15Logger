#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include "console_input.h"
#include "Core/MeasurementSelection.h"
#include "EDC15/ECUMessageMapping.h"
#include "EDC15/ECUReadRam.h"
#include "EDC15/MeasurementCatalog.h"
#include "Logging/CSVLogger.h"
#include "message_numbers.h"
#include "Protocol/Diagnostics.h"
#include "Protocol/ECUSession.h"
#include "Protocol/KWP1281/Protocol.h"
#include "Protocol/KWP2000/CustomProtocol.h"
#include "Protocol/ProtocolException.h"
#include "Transport/FTDITransport.h"
#include "Transport/TransportException.h"
#include "version.h"
#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <format>
#include <fstream>
#include <fstream>
#include <memory>
#include <optional>
#include <ranges>
#include <signal.h>
#include <string>
#include <string_view>
#include <vagedc15/Core/CommandInterpreter.h>
#include <vagedc15/Core/Config.h>
#include <vagedc15/Core/Exceptions.h>
#include <vagedc15/Core/Utilities.h>
#include <vagedc15/EDC15/EDC15File.h>
#include <vagedc15/Logging/Logger.h>
#include <vector>


#define ECU_SPECIFIC_CONFIG_FILENAME_BASE "ecu_message_ram_mapping.txt"
#define CONFIG_FILE "VAGEDC15Logger.cfg"
#define CATALOG_FILENAME "message_numbers.txt"



namespace {

    void printUsage(std::string_view errorMessage = "");

    std::atomic_bool shouldClose = false;

    /// <summary>
    /// Create the message_numbers.txt file extracted from the executable
    /// The file will be created only if it does not exist at the root
    /// </summary>
    void createMessageNumberIfNotExists() {
        if (std::filesystem::is_regular_file(CATALOG_FILENAME)) return;
        std::ofstream f{ CATALOG_FILENAME , std::ios::out | std::ios::trunc | std::ios::binary };
        f.write(static_cast<const char*>(MESSAGE_NUMBERS_TXT_DATA), sizeof(MESSAGE_NUMBERS_TXT_DATA) - 1);
    }

    void bannerLine(std::string_view text, size_t width = 49) {
        size_t pad = text.size() < width ? (width - text.size()) / 2 : 0;
        std::string line(pad, ' ');
        line += text;
        line.resize(width, ' ');
        Logger::print("|" + line + "|");
    }

    void printBanner() {
        const std::string border = "+" + std::string(49, '-') + "+";
        Logger::print(border);
        bannerLine("VAGEDC15Logger  v" FILEVERSION_F);
        bannerLine("Fast KWP2000 logger for Bosch EDC15");
        bannerLine("");
        bannerLine("by Moffa13 - moffa13.com");
        Logger::print(border);
        Logger::breakLine(1);
    }

    bool checkIfECUSupportsCustomHandler(kwp2000::CustomProtocol& customKWP2000) {
        try {
            customKWP2000.readRam(0x0000, 2);
        }
        catch (const ProtocolException& e) {
            if (e.name == ProtocolException::ExceptionName::ERROR_RETURNED) {
                return false;
            }
            throw;
        }
        return true;
    }

    /// <summary>
    /// Does its best to try finding the ECU specific file
    /// First looks into the filename it's supposed to have (e.g ecu_message_ram_mapping_038906019NJ.txt)
    /// If not, looks for any text file that can be parsed without error and containing the PN (in the comments)
    /// If no file could be found, an error is thrown
    /// </summary>
    /// <param name="pn">The bosch partnumber</param>
    /// <returns>A map of association name->ram</returns>
    std::map<uint16_t, uint16_t> tryFindAndReadEcuSpecificFile(std::string_view pn) {
        try {
            Logger::info("Loading ECU specific file for {}", pn);
            std::filesystem::path path{ ECU_SPECIFIC_CONFIG_FILENAME_BASE };
            Utilities::addToPath(path, pn, '_');
            return ECUMessageMapping::read(path);
        }
        catch (const vagedc15::FileNotFoundError&) {

            Logger::warning("ECU specific file not found, trying to load any txt file working...");
            for (const auto& entry : std::filesystem::directory_iterator{ std::filesystem::current_path() }) {

                // Any txt file between 1000 & 6000 bytes
                if (entry.is_regular_file() && entry.path().extension() == ".txt" && entry.file_size() > 1000 && entry.file_size() < 6000) {


                    std::ifstream f{ entry.path() };
                    if (!f) continue;
                    std::string line;

                    while (std::getline(f, line)) {
                        if (line.find(pn) != line.npos) {
                            f.clear();
                            f.seekg(0);
                            try {
                                auto assoc = ECUMessageMapping::parse(f);
                                Logger::info("Found a working candidate, using assoc file {}", entry.path().string());
                                return assoc;
                            }
                            catch (const std::exception& e) {
                                Logger::error("{} references {} but could not be parsed: {}", entry.path().string(), pn, e.what());
                                break;
                            }
                        }
                    }


                }
            }

            throw std::runtime_error{ std::format("ECU specific file for PN {} not found, cannot continue.", pn) };

        }
    }


    /// <summary>
    /// Parse the codeblock letter given by the user (case insensitive)
    /// </summary>
    /// <param name="str">The user input</param>
    /// <returns>The codeblock, or nullopt if it is not A, B or C</returns>
    std::optional<kwp2000::CODEBLOCK> parseCodeblock(std::string_view str) {
        if (str.size() != 1) return std::nullopt;

        switch (std::toupper(static_cast<unsigned char>(str[0]))) {
        case 'A':
            return kwp2000::CODEBLOCK::CODEBLOCK_1;
        case 'B':
            return kwp2000::CODEBLOCK::CODEBLOCK_2;
        case 'C':
            return kwp2000::CODEBLOCK::CODEBLOCK_3;
        default:
            return std::nullopt;
        }
    }

    const std::vector<CommandInterpreter::CommandSpec> specs{
        {
            .name = "list",
            .freeArgsError = "list takes no argument",
        },
        {
            .name = "list-pid",
            .flags = { "alias-only", "compatible-only" },
            .valued = { "assoc-file" },
            .freeArgsError = "list-pid takes no free argument, only '--alias-only' and '--compatible-only' with '--assoc-file'",
        },
        {
            .name = "log",
            .valued = { "interface", "file" },
            .minFreeArgs = 1,
            .maxFreeArgs = std::nullopt,
            .freeArgsError = "You need to provide at least one variable to log!",
        },
        {
            .name = "find-dtc",
            .valued = { "interface" },
            .freeArgsError = "find-dtc takes no free argument, only '--interface <serial>'",
        },
        {
            .name = "clear-dtc",
            .valued = { "interface" },
            .freeArgsError = "clear-dtc takes no free argument, only '--interface <serial>'",
        },
        {
            .name = "diag",
            .flags = { "save" },
            .valued = { "interface" },
            .freeArgsError = "diag takes no free argument, only '--interface <serial>' and '--save'",
        },
        {
            .name = "dump-ram",
            .valued = { "interface" },
            .freeArgsError = "dump-ram takes no free argument, only '--interface <serial>'",
        },
        {
            .name = "change-codeblock",
            .valued = { "interface" },
            .minFreeArgs = 1,
            .maxFreeArgs = 1,
            .freeArgsError = "change-codeblock takes exactly one argument: A, B or C",
        },
    };
}

extern "C" {
    static void sigINTHandler(int sig) {
        if (sig == SIGINT) {
            shouldClose = true;
        }
    }
}

int main(int argc, char* argv[])
{

    signal(SIGINT, sigINTHandler);

    printBanner();

    try {

        createMessageNumberIfNotExists();

        std::filesystem::path configPath{ CONFIG_FILE };

        if (!std::filesystem::is_regular_file(CONFIG_FILE)) {
            Logger::warning("No config file detected, creating one.");
            Logger::breakLine(1);
        }

        Config conf{ configPath, true };

#ifdef NDEBUG
        Logger::level = conf.readKey<Logger::Level>("log_level", Logger::Level::Info);
#else
        Logger::level = Logger::Level::Debug;
#endif



        // The timing params to use with the KWP2000 protocol,
        // extracted from the config and from the default values in KWP2000TimingParams otherwise
        kwp2000::TimingParams timingParams;
        timingParams.P3 = conf.readKey<int>("p3", kwp2000::TimingParams::defaultP3);
        timingParams.P4 = conf.readKey<int>("p4", kwp2000::TimingParams::defaultP4);


        CommandInterpreter interpreter{ argc, argv };
        interpreter.setCommandSpecs(&specs);

        // Do that so validateCommandLine won't say that no command was provided but show printUsage
        if (!interpreter.getCommand().has_value()) {
            printUsage();
            return 1;
        }

        auto error = interpreter.validateCommandLine();

        if (error) {
            printUsage(*error);
            return 1;
        }

        const CommandInterpreter::CommandSpec* commandSpec = interpreter.getCommandSpec();
        const bool needsInterface = std::ranges::find(commandSpec->valued, "interface") != commandSpec->valued.end();

        if (interpreter.isCommand("list")) {
            FTDITransport::printDevices();
            return 0;
        }

        std::shared_ptr<FTDITransport> ftdi;

        // Make sure the interface is OK if needed
        if (needsInterface) {

            if (interpreter.hasOption("interface") && interpreter.optionHasValue("interface")) {
                ftdi = std::make_shared<FTDITransport>(std::string{ *interpreter.getOption("interface") }, 9600);
                ftdi->open();
                Logger::info("Successfully connected to FTDI interface");
            }
            else {
                printUsage("No interface specified");
                return 1;
            }

        }

        if (interpreter.isCommand("log")) {

            std::string filename{};

            if (interpreter.hasOption("file")) {
                if (!interpreter.optionHasValue("file")) {
                    Logger::error("--file requires a filename and at least one variable");
                    return 1;
                }
                filename = *interpreter.getOption("file");
            }
            else {
                Logger::warning("No file specified, the log won't be written!");
            }

            KeyboardPoller kbp;

            CSVLogger csvLogger{ filename, conf.readKey<char>("csv_separator", ','), true };

            MeasurementCatalog catalog{ CATALOG_FILENAME };

            // The variables named by the user
            const auto& logVariablesStr = interpreter.freeArgs();

            std::optional<MeasurementSelection> logging;


            ECUSession kwpTransition{ 0x01, std::make_unique<kwp1281::Protocol>(ftdi), std::make_unique<kwp2000::CustomProtocol>(ftdi, timingParams) };
            kwp2000::CustomProtocol& customKWP2000 = static_cast<kwp2000::CustomProtocol&>(kwpTransition.kwp2000());

            int returnCode{ 0 };
            bool shouldCloseError{ false };


            auto first = [&]() -> void {

                // Check that ECU supports our custom code
                if (!checkIfECUSupportsCustomHandler(customKWP2000)) {
                    Logger::error("Your ECU returned an error message trying to access custom handlers.");
                    Logger::error("That means it has not been flashed with a custom binary that makes fast logging available.");
                    returnCode = 2;
                    shouldCloseError = true;
                    return;
                }

                if (logging) return; // Init the MeasurementSelection

                auto pn = EDC15File::getVAGPartnumber(kwpTransition.kwp1281().getStoredEcuID());
                auto assoc = tryFindAndReadEcuSpecificFile(pn);

                catalog.associateECUSpecificBranching(assoc);

                logging.emplace(catalog, logVariablesStr);

                if (logging->empty()) {
                    Logger::error("None of the requested variables can be logged");
                    shouldCloseError = true;
                    returnCode = 1;
                    return;
                }

                csvLogger.writeNames(logging->names(), logging->measurements());
                csvLogger.writeUnits(logging->measurements());

                if (csvLogger.hasDerivedFilename()) {
                    Logger::warning("A new log file was created because the headers were not the same.");
                }
                else if (csvLogger.fileAlreadyExists()) {
                    Logger::warning("The log file already exists, appending to it.");
                }


                };

            auto retry = [&]() {
                Logger::breakLine(1);
                csvLogger.warnConnectionLost();
                };

            auto stopPredicate = [&]() -> bool {
                return shouldClose || shouldCloseError;
                };

            auto action = [&]() {

                Logger::breakLine(2);
                Logger::print("---------- Measuring values ----------");
                Logger::breakLine(2);

                Logger::print(Utilities::alignRow(logging->names(), logging->widths()));

                customKWP2000.prepareLogVariables(logging->logVariables());

                auto lastResponse = std::chrono::steady_clock::now();

                while (!stopPredicate()) {

                    auto pressed = kbp.poll();
                    if (pressed) {
                        char lc = std::tolower(*pressed);
                        if(lc == 'm') {
                            csvLogger.addPendingMarker();
                            Logger::overlay("Marker added");
                            Logger::breakLine(1);
                        }
                        else if (lc == 'a' || lc == 'b' || lc == 'c') {
                            const auto codeblock = parseCodeblock(std::string{ lc });
                            customKWP2000.changeCodeblock(*codeblock);
                        }
                    }

                    const auto rawReponse = customKWP2000.customLogRead();
                    auto now = std::chrono::steady_clock::now();
                    auto responseTimeUs = std::chrono::duration_cast<std::chrono::microseconds>(now - lastResponse).count();
                    auto responseFrequency = responseTimeUs > 0 ? 1'000'000.0 / responseTimeUs : 0.0;
                    lastResponse = now;

                    // Formatted for the csv
                    const auto responseConvertedNoUnit = catalog.rawToPhysicalValuesNoUnit(rawReponse, logging->measurements());
                    csvLogger.writeElements(responseConvertedNoUnit);

                    // Formatted for console output
                    const auto responseHumanreadable = catalog.rawToPhysicalValues(rawReponse, logging->measurements());
                    Logger::overlay(std::format("{} sample rate: {:.1f} Hz", Utilities::alignRow(responseHumanreadable, logging->widths()), responseFrequency));
                }

                };


            int configMaxRetry{ std::max(conf.readKey<int>("max_retry_connection", 5), 5) };

            if (kwpTransition.connectKWP2000Safe(action, first, retry, stopPredicate, configMaxRetry) != ECUSession::SessionResult::Stopped) {
                returnCode = 2;
            }

            if (shouldClose) {
                Logger::breakLine(2);
                Logger::info("CTRL+C keystroke was pressed, Exiting...");
            }

            return returnCode;

        }
        else if (interpreter.isCommand("list-pid")) {

            const bool aliasOnly = interpreter.hasOption("alias-only");
            const bool compatibleOnly = interpreter.hasOption("compatible-only");
            const auto assocFile = interpreter.getOption("assoc-file");

            MeasurementCatalog catalog{ CATALOG_FILENAME };

            // If the user asks for only compatible pids, we need to load what the ECU supports
            if (compatibleOnly) {
                if (!assocFile) {
                    Logger::error("To show compatible PIDs, an association file is needed (e.g ecu_message_ram_mapping_038906019NJ.txt)");
                    return 1;
                }

                auto assoc = ECUMessageMapping::read(*assocFile);
                catalog.associateECUSpecificBranching(assoc);
            }
            else if (assocFile) {
                Logger::error("The --assoc-file option should only be used with --compatible-only option");
                return 1;
            }

            const auto& items = catalog.getCatalog();

            // get the name that we will show, either the aliases or the bosch name
            auto nameOf = [&](const auto& item) -> std::string {
                return aliasOnly ? Utilities::toString(item.aliases) : std::string(item.boschName);
                };

            auto shouldShow = [&](const auto& item) -> bool {
                if (compatibleOnly && !item.ramVariable.has_value()) return false;
                if (aliasOnly && item.aliases.empty()) return false;
                return true;
                };

            auto shown = items | std::views::filter(shouldShow);

            auto sizes = shown | std::views::transform([&](const auto& it) -> size_t {
                return nameOf(it).size();
                });

            const size_t maxNameSize = std::ranges::empty(sizes) ? 0 : std::ranges::max(sizes);

            for (const auto& item : shown)
                Logger::print("{:<{}}  {}", nameOf(item), maxNameSize, item.description);

            return 0;
        }
        else if (interpreter.isCommand("dump-ram")) {

            ECUSession kwpTransition{ 0x01, std::make_unique<kwp1281::Protocol>(ftdi), std::make_unique<kwp2000::CustomProtocol>(ftdi, timingParams) };
            kwp2000::CustomProtocol& customKWP2000 = static_cast<kwp2000::CustomProtocol&>(kwpTransition.kwp2000());
            kwpTransition.connectKWP2000();

            // Check that ECU supports our custom code
            if (!checkIfECUSupportsCustomHandler(customKWP2000)) {
                Logger::error("Your ECU returned an error message trying to access custom handlers.");
                Logger::error("That means it has not been flashed with a custom binary that makes fast logging available.");
                return 2;
            }

            auto stopPredicate = [&]() -> bool { return shouldClose; };


            ECUReadRam::dumpRamToFile(kwpTransition, stopPredicate, "EDC15_ram.bin", 0x0000, 0x10000);

            Logger::info("Ram successfully dumped from 0x0000 to 0x10000");

            return 0;
        }
        else if (interpreter.isCommand("change-codeblock")) {

            // VAGEDC15Logger.exe change-codeblock --interface <serial> <A|B|C>

            const std::string codeblockStr{ interpreter.freeArgs()[0] };
            const auto codeblock = parseCodeblock(codeblockStr);

            if (!codeblock) {
                printUsage(std::format("Invalid codeblock '{}', expected A, B or C", codeblockStr));
                return 1;
            }

            ECUSession kwpTransition{ 0x01, std::make_unique<kwp1281::Protocol>(ftdi), std::make_unique<kwp2000::CustomProtocol>(ftdi, timingParams) };
            kwp2000::CustomProtocol& customKWP2000 = static_cast<kwp2000::CustomProtocol&>(kwpTransition.kwp2000());
            kwpTransition.connectKWP2000();

            // Check that ECU supports our custom code
            if (!checkIfECUSupportsCustomHandler(customKWP2000)) {
                Logger::error("Your ECU returned an error message trying to access custom handlers.");
                Logger::error("It has not been flashed with a custom binary that supports custom commands.");
                return 2;
            }

            try {
                customKWP2000.changeCodeblock(*codeblock);
            }
            catch (const ProtocolException& e) {
                if (e.name != ProtocolException::ExceptionName::ERROR_RETURNED) throw;

                // Older patches do not know this sub command
                Logger::error("The ECU refused to change the codeblock: {}", e.what());
                Logger::error("Its patch may be too old, try patching the binary again.");
                return 2;
            }

            // The ECU answers before switching its DPPs, so this only confirms the request
            Logger::info("ECU accepted the change to codeblock {}", codeblockStr);

            return 0;
        }
        else if (interpreter.isCommand("diag")) {

            const bool shouldSave = interpreter.hasOption("save");

            int p3{ 0 }, p4{ 0 };

            {
                Diagnostics d{ ftdi };
                p3 = d.measureKWP2000P3();
                p4 = d.measureKWP2000P4();
            }


            // VAGEDC15Logger.exe diag <interface> --save

            if (shouldSave) {
                conf.saveKey<int>("p3", p3);
                conf.saveKey<int>("p4", p4);
                Logger::info("Successfully saved P3 and P4 into the config file");
            }
            else {
                Logger::info("Successfully determined P3 and P4 timings");
            }

            return 0;

        }
        else if (interpreter.isCommand("find-dtc")) {

            // VAGEDC15Logger.exe find-dtc --interface <serial>

            ECUSession kwpTransitionT{ 0x01, ftdi };
            kwpTransitionT.connectKWP1281();

            auto dtcs = kwpTransitionT.kwp1281().requestDTC();

            Logger::print(DTCListToString(dtcs));

            return 0;

        }
        else if (interpreter.isCommand("clear-dtc")) {

            // VAGEDC15Logger.exe clear-dtc --interface <serial>

            // Writing EEPROM probably triggers normal read timeout
            ftdi->setTimeouts(2000, 500);

            ECUSession kwpTransitionT{ 0x01, ftdi };
            kwpTransitionT.connectKWP1281();

            auto dtcs = kwpTransitionT.kwp1281().clearDTC();

            Logger::info("Successfully cleared all error codes");

            Logger::info("Remaining codes: ");

            Logger::print(DTCListToString(dtcs));

            return 0;
        }
        else {
            // Only reachable if a command is in commandSpecs() but has no branch here
            printUsage(std::format("command '{}' is not implemented", *interpreter.getCommand()));
            return 1;
        }

    }
    catch (const ProtocolException& e) {
        Logger::error("A protocol error happened before logging: {}", e.what());
        return 2;
    }
    catch (const TransportException& e) {
        Logger::breakLine(2);
        Logger::error("A transport error happened: {}", e.what());
        Logger::error("It means there is a problem related to your communicating device (ftdi cable)");
        Logger::error("Check it's plugged in right and try again");
        return 2;
    }
    catch (const std::exception& e) {
        Logger::error("unhandled exception: {}", e.what());
        return 2;
    }
}

namespace {
    void printUsage(std::string_view errorMessage) {

        if (!errorMessage.empty()) {
            Logger::error(errorMessage);
            Logger::breakLine(1);
        }
        Logger::print("Usage: VAGEDC15Logger.exe <command> [options]");
        Logger::breakLine(1);
        Logger::print("Commands:");
        Logger::print("  list                                                            List all connected FTDI interfaces");
        Logger::print("  list-pid  [--alias-only] [--compatible-only]                    List all usable pids with their descriptions");
        Logger::print("  log       --interface <serial>  [--file <file>] [variable...]   Log variables");
        Logger::print("  find-dtc  --interface <serial>                                  Find ECU DTCs");
        Logger::print("  clear-dtc --interface <serial>                                  Clear ECU DTCs and show remaining ones");
        Logger::print("  diag      --interface <serial>  [--save]                        Find the best P3, P4 values (--save to save into config file)");
        Logger::print("  dump-ram  --interface <serial>                                  Dumps the whole ECU's RAM and put the file next to the executable");

        Logger::print("  change-codeblock --interface <serial> <A|B|C>                   Change the ECU's current codeblock until it resets");

        Logger::breakLine(1);
        Logger::print("Examples:");
        Logger::print("  VAGEDC15Logger.exe list");
        Logger::print("  VAGEDC15Logger.exe list-pid");
        Logger::print("  VAGEDC15Logger.exe list-pid --alias-only");
        Logger::print("  VAGEDC15Logger.exe list-pid --alias-only --compatible-only");
        Logger::print("  VAGEDC15Logger.exe log --interface A6000001 dzmnmit anmWTF");
        Logger::print("  VAGEDC15Logger.exe log --interface A6000001 rpm coolant-temp");
        Logger::print("  VAGEDC15Logger.exe log --interface A6000001 --file test.csv dzmnmit anmWTF");
        Logger::print("  VAGEDC15Logger.exe find-dtc --interface A6000001");
        Logger::print("  VAGEDC15Logger.exe clear-dtc --interface A6000001");
        Logger::print("  VAGEDC15Logger.exe diag --interface A6000001");
        Logger::print("  VAGEDC15Logger.exe diag --interface A6000001 --save");
        Logger::print("  VAGEDC15Logger.exe dump-ram --interface A6000001");
        Logger::print("  VAGEDC15Logger.exe change-codeblock --interface A6000001 B");
    }
}