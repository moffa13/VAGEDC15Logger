#include "Logger.h"
#include "Transport/FTDITransport.h"
#include "Protocol/ECUSession.h"
#include "Diagnostics.h"
#include "Utilities.h"

#include <vector>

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
                    ECUSession kwpTransition{ 0x01, ftdi };
                    Logger::info("Attempting 5 baud init...");
                    std::string ident;
                    /*ident = kwpTransition.connectKWP1281();
                    Logger::log("Successfully entered kwp1281 into session");
                    Logger::log(std::format("ECU identification: {}", ident));
                    for (int i{ 0 }; i < 5; i++) {
                        kwpTransition.kwp1281().sendACKBlockKeepAlive();
                        Logger::log("Keep-alive");
                        Clock::wait(1200);
                    }*/


                }
                catch (std::exception& e) {
                    Logger::error(e.what());
                }

            }
            else if (cmd == "diag") {
                Diagnostics diag{ ftdi };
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