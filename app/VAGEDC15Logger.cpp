
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include "Core/Config.h"
#include "EDC15/EDC15File.h"
#include "EDC15/ECUMessageMapping.h"
#include "Logging/Logger.h"
#include "Protocol/ProtocolException.h"
#include "Transport/TransportException.h"
#include "EDC15/MeasurementCatalog.h"
#include "Protocol/ECUSession.h"
#include "Protocol/KWP1281/Protocol.h"
#include "Protocol/KWP2000/CustomProtocol.h"
#include "Transport/FTDITransport.h"
#include "Core/Utilities.h"
#include "Logging/CSVLogger.h"
#include "message_numbers.h"
#include "Protocol/Diagnostics.h"
#include "Core/Clock.h"
#include <atomic>
#include <signal.h>
#include <vector>
#include <memory>
#include <unordered_set>
#include <algorithm>
#include <string_view>
#include <filesystem>
#include <format>
#include <chrono>
#include <fstream>

#define ECU_SPECIFIC_CONFIG_FILENAME "ecu_message_ram_mapping.txt"
#define CONFIG_FILE "VAGEDC15Logger.cfg"
#define CATALOG_FILENAME "message_numbers.txt"

int main(int argc, char* argv[]);

void printUsage(std::string_view errorMessage = "");

std::atomic_bool shouldClose = false;

extern "C" {
    void sigINTHandler(int sig) {
        if (sig == SIGINT) {
            shouldClose = true;
        }
    }
}

/// <summary>
/// Create the message_numbers.txt file extracted from the executable
/// The file will be created only if it does not exist at the root
/// </summary>
void createMessageNumberIfNotExists() {
    if (std::filesystem::is_regular_file(CATALOG_FILENAME)) return;
    std::ofstream f{ CATALOG_FILENAME , std::ios::out | std::ios::trunc | std::ios::binary };
    f.write(static_cast<const char*>(MESSAGE_NUMBERS_TXT_DATA), sizeof(MESSAGE_NUMBERS_TXT_DATA) - 1);
}

int main(int argc, char* argv[])
{
    
    signal(SIGINT, sigINTHandler);

    Logger::print("----------- Welcome to VAGEDC15Logger -----------");
    Logger::print("        Created By Moffa13@moffa13.com           ");
    Logger::breakLine(1);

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

        if (argc > 1) {
            std::string cmd{ argv[1] };
            if (cmd == "list") {
                FTDITransport::printDevices();
                return 0;
            }

            std::vector<std::string> needInterface{ "log", "dump-ram", "diag", "find-dtc", "clear-dtc"};
            std::shared_ptr<FTDITransport> ftdi;

            // Make sure the interface is OK if needed
            if (Utilities::contains(needInterface, cmd)) {

                if (argc >= 3) {
                    ftdi = std::make_shared<FTDITransport>(argv[2], 9600);
                    ftdi->open();
                    Logger::info("Successfully connected to FTDI interface");
                }
                else {
                    printUsage("No interface specified");
                    return 1;
                }

            }

            if (cmd == "log") {


                if (argc <= 3) {
                    printUsage("You need to provide at least one variable to log!");
                    return 1;
                }

                std::string fileArg{ argv[3] };
                std::string filename{};
                size_t variablesStart = 3;

                if (fileArg == "--file") {
                    if (argc <= 5) {
                        Logger::error("--file requires a filename and at least one variable");
                        return 1;
                    }
                    filename = argv[4];
                    variablesStart = 5;
                }
                else {
                    Logger::warning("No file specified, the log won't be written!");
                }



                CSVLogger csvLogger{ filename, conf.readKey<char>("csv_separator", ',') };

                MeasurementCatalog catalog{ CATALOG_FILENAME };

                auto assoc = ECUMessageMapping::read(ECU_SPECIFIC_CONFIG_FILENAME);
                catalog.associateECUSpecificBranching(assoc);

                // The variables named by the user
                std::vector<std::string> logVariablesStr(argv + variablesStart, argv + argc);

                std::vector<const Measurement*> measurements;
                std::vector<size_t> widths;

                measurements.reserve(logVariablesStr.size());
                widths.reserve(logVariablesStr.size());

                {

                    std::vector<std::string> uniqueNames;
                    std::unordered_set<const Measurement*> seen;
                    uniqueNames.reserve(logVariablesStr.size());
                    seen.reserve(logVariablesStr.size());

                    for (const auto& var : logVariablesStr) {

                        // Try to get address early to inform user it does not exist
                        const auto& measurement = catalog.getFromName(var);

                        if (!measurement.ramVariable) {
                            Logger::warning("The bosch name '{}', used using '{}' has no associated ram variable in the ECU", measurement.boschName, var);
                            continue;
                        }

                        if (!seen.insert(&measurement).second) {
                            Logger::warning("Variable '{}' already requested, ignoring duplicate", var);
                            continue;
                        }

                        // Create a human readable value from a measurement, that will give e.g 1250rpm
                        auto testMeasuremenHR = catalog.rawToPhysicalValue(9999, &measurement);
                        // Create a vector containing the biggest size between the name and the HR value
                        widths.push_back((std::max)({ var.size(), testMeasuremenHR.size(), size_t{8} }));


                        measurements.push_back(&measurement);
                        uniqueNames.push_back(var);
                    }


                    logVariablesStr = std::move(uniqueNames);

                }


                csvLogger.writeNames(logVariablesStr, measurements);
                csvLogger.writeUnits(measurements);

                if (csvLogger.hasDerivedFilename()) {
                    Logger::warning("A new log file was created because the headers were not the same.");
                }
                else if (csvLogger.fileAlreadyExists()) {
                    Logger::warning("The log file already exists, appending to it.");
                }

                ECUSession kwpTransition{ 0x01, std::make_unique<kwp1281::Protocol>(ftdi), std::make_unique<kwp2000::CustomProtocol>(ftdi) };
                kwp2000::CustomProtocol& customKWP2000 = static_cast<kwp2000::CustomProtocol&>(kwpTransition.kwp2000());

                {

                    const int retryMax{ conf.readKey<int>("max_retry_first_connection", 2) };

                    for (int retryCount{ 0 }; retryCount < retryMax + 1; ++retryCount) {
                        if(shouldClose) break;
                        try {
                            if(retryCount > 0)
                                Logger::info("Trying to reconnect ({}/{})...", retryCount, retryMax);
                            kwpTransition.connectKWP2000();
                            break;
                        }
                        catch (const ProtocolException&) {
                            Logger::warning("Connection failed.");

                            // Added if the user restarts the program fast. It will fail all attempts if no wait
                            // Wait only for the first retry, if that does not work, it's probably not the problem
                            if(retryCount == 0)
                                Clock::threadWait(5000);
                        }
                    }
                }
                


                std::vector<uint16_t> logVariables;

                for (const auto measurement : measurements) {
                    logVariables.push_back(*(measurement->ramVariable));
                }

                customKWP2000.prepareLogVariables(logVariables);

                Logger::breakLine(2);
                Logger::print("---------- Measuring values ----------");
                Logger::breakLine(2);

                

                // Header
                Logger::print(Utilities::alignRow(logVariablesStr, widths));
                bool shouldCloseError{ false };

                auto lastResponse = std::chrono::steady_clock::now();

                while (!shouldClose && !shouldCloseError) {

                    try {
                        
                        const auto rawReponse = customKWP2000.customLogRead();
                        auto now = std::chrono::steady_clock::now();
                        auto responseTimeUs = std::chrono::duration_cast<std::chrono::microseconds>(now - lastResponse).count();
                        auto responseFrequency = responseTimeUs > 0 ? 1'000'000.0 / responseTimeUs : 0.0;
                        lastResponse = now;

                        // Formatted for the csv
                        const auto responseConvertedNoUnit = catalog.rawToPhysicalValuesNoUnit(rawReponse, measurements);
                        csvLogger.writeElements(responseConvertedNoUnit);

                        // Formatted for console output
                        const auto responseHumanreadable = catalog.rawToPhysicalValues(rawReponse, measurements);
                        Logger::overlay(std::format("{} sample rate: {:.1f} Hz", Utilities::alignRow(responseHumanreadable, widths), responseFrequency));

                    }
                    catch (const ProtocolException& e) {

                        Logger::breakLine(2);
                        csvLogger.warnConnectionLost();
                        Logger::error("A protocol error happened: {}", e.what());

                        const int retryMax{ conf.readKey<int>("max_retry_lost_connection", 5)};
                        int retryCount{ 0 };

                        for (; retryCount < retryMax; ++retryCount) {
                            if(shouldClose) break;
                            try {
                                Logger::info("Trying to reconnect ({}/{})...", retryCount + 1, retryMax);
                                kwpTransition.connectKWP2000();
                                customKWP2000.prepareLogVariables(logVariables);
                                Logger::print(Utilities::alignRow(logVariablesStr, widths));
                                break;
                            }
                            catch (const ProtocolException&) {
                                Logger::warning("Reconnecting failed.");
                            }
                        }
                       
                        if(retryCount >= retryMax)
                            shouldCloseError = true;
                    }
                    catch (const std::exception&) {
                        Logger::breakLine(2);
                        throw;
                    }
                }

                if (shouldClose) {
                    Logger::breakLine(2);
                    Logger::info("CTRL+C keystroke was pressed, Exiting...");
                }
               
                return 0;

            }
            else if (cmd == "write-ecu-config") {

                // Usage VAGEDC15Logger.exe write-ecu-config <binary_file>

                if (argc != 3) {
                    printUsage("write-ecu-config takes exactly one argument: a binary file");
                    return 1;
                }

                std::string outputFile = std::format("./{}", ECU_SPECIFIC_CONFIG_FILENAME);
  
                EDC15File edc15{ argv[2]};

                edc15.writeVagMessagesToFile(outputFile);

                Logger::info("Config file successfully written next to VAGEDC15Logger.exe");
                Logger::info("Please keep it there as it will be used for logging");

                return 0;
            }
            else if (cmd == "list-pid") {
                MeasurementCatalog catalog{ CATALOG_FILENAME };
                const auto& items = catalog.getCatalog();
                if (argc == 2) {
                    size_t maxNameSize{ 0 };
                    for (const auto& item : items) {
                        size_t n{ item.boschName.size() };
                        if (n > maxNameSize)
                            maxNameSize = n;
                    }
                    for (const auto& item : items) {
                        Logger::print("{:<{}}  {}", item.boschName, maxNameSize, item.description);
                    }
                    return 0;
                }
                else if (argc == 3 && std::string{ argv[2] } == "alias-only") {

                    size_t maxNameSize{ 0 };
                    for (const auto& item : items) {
                        size_t n{ Utilities::toString(item.aliases).size() };
                        if (n > maxNameSize)
                            maxNameSize = n;
                    }
                    for (const auto& item : items) {
                        if(item.aliases.size() > 0)
                            Logger::print("{:<{}}  {}", Utilities::toString(item.aliases), maxNameSize, item.description);
                    }
                    return 0;
                }
                printUsage("list-pid takes no argument, or 'alias-only'");
                return 1;                
            }
            else if (cmd == "dump-ram") {
                if (argc == 3) {
                    ECUSession kwpTransition{ 0x01, std::make_unique<kwp1281::Protocol>(ftdi), std::make_unique<kwp2000::CustomProtocol>(ftdi) };
                    kwp2000::CustomProtocol& customKWP2000 = static_cast<kwp2000::CustomProtocol&>(kwpTransition.kwp2000());
                    kwpTransition.connectKWP2000();
                    customKWP2000.dumpRamToFile("EDC15_ram.bin", 0x0000, 0x10000);

                    Logger::info("Ram successfully dumped from 0x0000 to 0x10000");
                }
                else {
                    printUsage("dump-ram takes exactly one argument: the interface serial");
                    return 1;
                }
                
            }
            else if (cmd == "diag") {

                bool shouldSave{ false };

                if (argc == 4 && std::string{ argv[3] } == "--save") {
                    shouldSave = true;
                }
                else if (argc != 3) {
                    printUsage("diag takes an interface serial, optionally followed by --save");
                    return 1;
                }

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
            else if (cmd == "find-dtc") {

                // VAGEDC15Logger.exe find-dtc <interface>

                if (argc != 3) {
                    printUsage("find-dtc takes exactly one argument: the interface serial");
                    return 1;
                }

                ECUSession kwpTransitionT{ 0x01, ftdi };
                kwpTransitionT.connectKWP1281();

                auto dtcs = kwpTransitionT.kwp1281().requestDTC();

                Logger::print(DTCListToString(dtcs));

                return 0;
                
            }
            else if (cmd == "clear-dtc") {

                // VAGEDC15Logger.exe find-dtc <interface>

                if (argc != 3) {
                    printUsage("clear-dtc takes exactly one argument: the interface serial");
                    return 1;
                }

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
                printUsage(std::format("unknown command '{}'", cmd));
                return 1;
            }
 
        }
        else {
            printUsage();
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

void printUsage(std::string_view errorMessage) {

    if (!errorMessage.empty()) {
        Logger::error(errorMessage);
        Logger::breakLine(1);
    }
    Logger::print("Usage: VAGEDC15Logger.exe <command> [options]");
    Logger::breakLine(1);
    Logger::print("Commands:");
    Logger::print("  list                                                            List all connected FTDI interfaces");
    Logger::print("  list-pid         [alias-only]                                   List all usable pids with their descriptions");
    Logger::print("  log              <serial>       [--file <file>] [variable...]   Log variables");
    Logger::print("  find-dtc         <serial>                                       Find ECU DTCs");
    Logger::print("  clear-dtc        <serial>                                       Clear ECU DTCs and show remaining ones");
    Logger::print("  diag             <serial>       [--save]                        Find the best P3, P4 values (--save to save into config file)");
    Logger::print("  write-ecu-config <binary-file>                                  Write ecu-specific config");

    Logger::breakLine(1);
    Logger::print("Examples:");
    Logger::print("  VAGEDC15Logger.exe list");
    Logger::print("  VAGEDC15Logger.exe list-pid");
    Logger::print("  VAGEDC15Logger.exe list-pid alias-only");
    Logger::print("  VAGEDC15Logger.exe log A6000001 dzmnmit anmWTF");
    Logger::print("  VAGEDC15Logger.exe log A6000001 rpm coolant-temp");
    Logger::print("  VAGEDC15Logger.exe log A6000001 --file test.csv dzmnmit anmWTF");
    Logger::print("  VAGEDC15Logger.exe find-dtc A6000001");
    Logger::print("  VAGEDC15Logger.exe clear-dtc A6000001");
    Logger::print("  VAGEDC15Logger.exe diag A6000001");
    Logger::print("  VAGEDC15Logger.exe diag A6000001 --save");
    Logger::print("  VAGEDC15Logger.exe write-ecu-config 038906019NJ.bin");
}
