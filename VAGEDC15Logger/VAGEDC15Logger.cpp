#include "Clock.h"
#include "Diagnostics.h"
#include "EDC15/EDC15File.h"
#include "Logging/Logger.h"
#include "MeasurementCatalog.h"
#include "Protocol/ECUSession.h"
#include "Protocol/KWP1281/KWP1281.h"
#include "Protocol/KWP2000/CustomKWP2000.h"
#include "Transport/FTDITransport.h"
#include "Utilities.h"

#include <vector>

#define ECU_SPECIFIC_CONFIG_FILENAME "ecu_message_ram_mapping.txt"
#define CATALOG_FILENAME "message_numbers.txt"

int main(int argc, char* argv[]);

void printUsage();

int main(int argc, char* argv[])
{

    Logger::print("----------- Welcome to VAGEDC15Logger -----------");
    Logger::breakLine(1);

    try {
        if (argc > 1) {
            std::string cmd{ argv[1] };
            if (cmd == "list") {
                FTDITransport::printDevices();
                return 0;
            }

            std::vector<std::string> needInterface{ "log" };
            std::shared_ptr<FTDITransport> ftdi;

            if (Utilities::contains(needInterface, cmd)) {

                if (argc >= 3) {
                    ftdi = std::make_shared<FTDITransport>(argv[2], 9600);
                    if (ftdi->open()) {
                        Logger::info("Successfully connected to FTDI interface");
                    }
                    else {
                        Logger::error("Error opening FTDI interface");
                        return 2;
                    }
                }
                else {
                    Logger::warning("No interface specified");
                    printUsage();
                    return 1;
                }

            }

            if (cmd == "log") {

                if (argc <= 3) {
                    Logger::error("You need to provide at least one variable to log!");
                    return 1;
                }


                MeasurementCatalog catalog{ CATALOG_FILENAME };

                auto assoc = catalog.readAssocRamVToMsgNumberFromFile(std::format("./{}", ECU_SPECIFIC_CONFIG_FILENAME));
                catalog.assocRamVToMsgNumber(assoc);

                std::vector<std::string> logVariablesStr(argv + 3, argv + argc);

                std::vector<const Measurement*> measurements;
                for (const auto& var : logVariablesStr) {
                    const auto& measurement = catalog.getFromName(var); // Try to get address early to inform user it does not exist
                    measurements.push_back(&measurement);
                }

                // Create a unique pointer that represents the kwp2000 protocol that implements our custom SID
                auto customKwp2000Ptr = std::make_unique<CustomKWP2000>(ftdi);
                CustomKWP2000& customKWP2000 = *customKwp2000Ptr;

                ECUSession kwpTransition{ 0x01, std::make_unique<KWP1281>(ftdi), std::move(customKwp2000Ptr) };
                kwpTransition.connectKWP2000();

                
                std::vector<uint16_t> logVariables;

                for (const auto measurement : measurements) {
                    
                    logVariables.push_back(measurement->ramVariable);
                }

                customKWP2000.prepareLogVariables(logVariables);

                Logger::breakLine(2);
                Logger::print("---------- Measuring values ----------");
                Logger::breakLine(2);

                try {
                    Logger::print("{}", Utilities::toString(logVariablesStr));
                    while (true) {
                        const auto response = catalog.rawToPhysicalValues(customKWP2000.customLogRead(), measurements);
                        Logger::overlay(response);
                    }
                }
                catch (const std::exception&) {
                    Logger::breakLine(1);
                    throw;
                }
                

                return 0;

            }
            else if (cmd == "write-ecu-config") {

                // Usage VAGEDC15Logger.exe write-ecu-config <binary_file>

                if (argc != 3) {
                    printUsage();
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
                printUsage();
                return 1;                
            }
 
        }
        else {
            printUsage();
            return 1;
        }
    }
    catch (const std::exception& e) {
        Logger::error("unhandled exception: {}", e.what());
        return 2;
    }

    
    
}

void printUsage() {
    Logger::print("Usage: VAGEDC15Logger.exe <command> [options]");
    Logger::breakLine(1);
    Logger::print("Commands:");
    Logger::print("  list                            List all connected FTDI interfaces");
    Logger::print("  list-pid [alias-only]           List all usable pids with their descriptions");
    Logger::print("  log <serial> [variable...]      Log variables");
    Logger::print("  write-ecu-config <binary-file>  write ecu-specific config");
    Logger::breakLine(1);
    Logger::print("Examples:");
    Logger::print("  VAGEDC15Logger.exe list");
    Logger::print("  VAGEDC15Logger.exe log A6000001 dzmnmit anmWTF");
    Logger::print("  VAGEDC15Logger.exe write-ecu-config 038906019NJ.bin");
}

// TODO add log-ram
// Make the program able to auto inject the custom handler in bin
// Make a function that iterates multiple times ram to be sure to find free spaces