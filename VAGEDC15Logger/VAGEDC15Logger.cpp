#include "Logger.h"
#include "Transport/FTDITransport.h"
#include "Protocol/ECUSession.h"
#include "Diagnostics.h"
#include "Utilities.h"
#include "EDC15File.h"
#include "Protocol/KWP2000/CustomKWP2000.h"
#include "Protocol/KWP1281/KWP1281.h"
#include "MeasurementCatalog.h"

#include <vector>

#define ECU_SPECIFIC_CONFIG_FILENAME "config.txt"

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
                    Logger::error("No interface specified");
                    printUsage();
                    return 1;
                }


            }


            if (cmd == "log") {

                if (argc <= 3) {
                    Logger::error("You need to provide at least one variable to log!");
                    return 1;
                }

                
               

                MeasurementCatalog catalog{ "./message_numbers.txt" };

                auto assoc = catalog.readAssocRamVToMsgNumberFromFile(std::format("./{}", ECU_SPECIFIC_CONFIG_FILENAME));
                catalog.assocRamVToMsgNumber(assoc);

                std::vector<std::string> logVariables(argv + 3, argv + argc);

                for (const auto& var : logVariables) {
                    catalog.getFromName(var); // Try to get address early to inform user it does not exist
                }

                // Create a unique pointer that represents the kwp2000 protocol that implements our custom SID
                auto customKwp2000Ptr = std::make_unique<CustomKWP2000>(ftdi);
                CustomKWP2000& customKWP2000 = *customKwp2000Ptr;

                ECUSession kwpTransition{ 0x01, std::make_unique<KWP1281>(ftdi), std::move(customKwp2000Ptr) };
                kwpTransition.connectKWP2000();

                

                customKWP2000.prepareLogVariables(logVariables, catalog);

                Logger::print("---------- Measuring values ----------");
                Logger::breakLine(2);

                try {
                    while (true) {
                        auto response = customKWP2000.customLogRead();
                        std::string resp{};
                        for (const auto& ramValue : response) {
                            resp += std::format("{} ", ramValue);
                        }
                        Logger::overlay(resp);
                    }
                }
                catch (const std::exception& e) {
                    Logger::breakLine(1);
                    throw e;
                }
                

                return 0;

            }
            else if (cmd == "write-ecu-config") {

                // Usage VAGEDC15Logger.exe get-ecu-config <binary_file>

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
            else {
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
    Logger::print("  log <serial> [variable...]      Log variables");
    Logger::print("  write-ecu-config <binary-file>  write ecu-specific config");
    Logger::breakLine(1);
    Logger::print("Examples:");
    Logger::print("  VAGEDC15Logger.exe log A6000001 dzmnmit anmWTF");
    Logger::print("  VAGEDC15Logger.exe diag A6000001 256");
}