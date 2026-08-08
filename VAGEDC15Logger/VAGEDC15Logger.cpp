#include "Logger.h"
#include "Transport/FTDITransport.h"
#include "Protocol/ECUSession.h"
#include "Diagnostics.h"
#include "Utilities.h"
#include "EDC15.h"
#include <vector>
#include "Protocol/KWP2000/CustomKWP2000.h"
#include "Protocol/KWP1281/KWP1281.h"

void printUsage();

int main(int argc, char* argv[])
{

    Logger::print("----------- Welcome to VAGEDC15Logger -----------");
    Logger::breakLine(2);

    try {
        if (argc > 1) {
            std::string cmd{ argv[1] };
            if (cmd == "list") {
                FTDITransport::printDevices();
                return 0;
            }

            std::vector<std::string> needInterface{ "log", "diag" };
            std::shared_ptr<FTDITransport> ftdi;

            if (Utilities::contains(needInterface, cmd)) {

                //A6000001
                // .exe log interface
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
                Logger::print("--- Logging ---");


                try {
                    // Create a unique pointer that represents the kwp2000 protocol that implements our custom SID
                    auto customKwp2000Ptr = std::make_unique<CustomKWP2000>(ftdi);
                    CustomKWP2000& customKWP2000 = *customKwp2000Ptr;

                    ECUSession kwpTransition{ 0x01, std::make_unique<KWP1281>(ftdi), std::move(customKwp2000Ptr) };
                    kwpTransition.connectKWP2000();
                    
                    customKWP2000.customLogRamSetVars({ 0xC034, 0xF94A, 0xEC38 });
                    customKWP2000.customLogRead();

                }
                catch (std::exception& e) {
                    Logger::error(e.what());
                }

            }
            else if (cmd == "diag") {
                Logger::level = Logger::Level::Debug;
                Diagnostics diag{ftdi};
                diag.measureKWP2000Throughput(128);
            }
        }
        else {
            printUsage();
        }
    }
    catch (const std::exception& e) {
        Logger::error("unhandled exception: {}", e.what());
    }

    
    
}

void printUsage() {
    Logger::error("Correct usage: VAGEDC15Logger.exe log/diag/list interface_serial");
}

// Todo list:
// Fonction qui patch les valeurs ram hardcoded
// Fonction qui patch le fichier (ajouter au switch)
// Interface FTDI
// Block reponse KWP2000
// Interface KWP1281
// Interface KWP2000