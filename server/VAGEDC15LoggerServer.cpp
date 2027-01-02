#include <crow.h>


#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include "console_input.h"
#include "LiveSession.h"
#include "RequestHandler.h"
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
#include <filesystem>
#include <format>
#include <fstream>
#include <memory>
#include <optional>
#include <ranges>
#include <signal.h>
#include <stdexcept>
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

    void printUsage(std::string_view errorMessage = "") {
        if (!errorMessage.empty()) {
            Logger::error(errorMessage);
            Logger::breakLine(1);
        }
        Logger::print("Usage: VAGEDC15LoggerServer.exe <command> [options]");
        Logger::breakLine(1);
        Logger::print("Commands:");
        Logger::print("  start-server                                                    Starts the API used for websocket");

        Logger::breakLine(1);
        Logger::print("Examples:");
        Logger::print("  VAGEDC15LoggerServer.exe start-server");

    }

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
        bannerLine("VAGEDC15Logger Server  v" FILEVERSION_F);
        bannerLine("Fast KWP2000 logger for Bosch EDC15");
        bannerLine("");
        bannerLine("by Moffa13 - moffa13.com");
        Logger::print(border);
        Logger::breakLine(1);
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
    

    const std::vector<CommandInterpreter::CommandSpec> specs{
        {
            .name = "start-server",
            .flags = {},
            .valued = {},
            .freeArgsError = "start-server takes no argument",
        }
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

#ifdef NDEBUG
        Logger::level = Logger::Level::Info;
#else
        Logger::level = Logger::Level::Debug;
#endif


        // The timing params to use with the KWP2000 protocol,
        // extracted from the config and from the default values in KWP2000TimingParams otherwise
        kwp2000::TimingParams timingParams;
        timingParams.P3 = kwp2000::TimingParams::defaultP3;
        timingParams.P4 = kwp2000::TimingParams::defaultP4;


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

        if (interpreter.isCommand("start-server")) {


            // Declared before the app because the websocket handlers use it
            LiveSession live{ timingParams };

            crow::SimpleApp app;

            CROW_WEBSOCKET_ROUTE(app, "/ws")
                .onopen([&live](crow::websocket::connection& conn) {
                    // Also sends the current status to the new client
                    live.addClient(conn);
                })
                .onclose([&live](crow::websocket::connection& conn, const std::string&, uint16_t) {
                    live.removeClient(conn);
                })
                .onmessage([&live](crow::websocket::connection& conn, const std::string& data, bool isBinary) {
                    if (isBinary) {
                        return;
                    }

                    const auto req = crow::json::load(data);
                    if (!req || !req.has("id") || !req.has("method")) {
                        return;
                    }

                    conn.send_text(handleRequest(req, live).dump());
                });

            // Only accept connections from this machine
            app.bindaddr("127.0.0.1").port(18080).run();

            // Crow handles CTRL+C itself, so run() returns when the user exits
            live.shutdown();

            return 0;
        }else {
            // Only reachable if a command is in commandSpecs() but has no branch here
            printUsage(std::format("command '{}' is not implemented", *interpreter.getCommand()));
            return 1;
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
