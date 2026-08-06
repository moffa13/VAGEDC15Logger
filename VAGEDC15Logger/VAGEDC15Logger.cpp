#include <iostream>
#include <format>
#include <memory>
#include <thread>
#include <chrono>

#include "Logger.h"
#include "Protocol/KWP1281/KWP1281.h"
#include "Protocol/KWP2000/KWP2000.h"
#include "Protocol/ECUSession.h"
#include "Protocol/IKWP.h"
#include "Protocol/KWP1281/KWP1281Block.h"
#include "Transport/Utilities.h"
#include "Transport/FTDITransport.h"

#include "Clock.h"

void printUsage();

int main(int argc, char* argv[])
{

    Logger::log("----------- Welcome to VAGEDC15Logger -----------");
    Logger::breakLine(2);

    if (argc > 1) {
        std::string cmd{ argv[1] };
        if (cmd == "log") {
            Logger::log("Logging");
            FTDITransport::printDevices();
            auto ftdi = std::make_shared<FTDITransport>("A6000001", 9600);
            if (ftdi->open()) {
                Logger::log("Successfully connected to FTDI interface");
                
                try {
                    ECUSession kwpTransition{ 0x01, ftdi };
                    Logger::log("Attempting 5 baud init...");
                    std::string ident;
                    ident = kwpTransition.connectKWP1281();
                    Logger::log("Successfully entered kwp1281 into session");
                    Logger::log(std::format("ECU identification: {}", ident));
                    for (int i{ 0 }; i < 5; i++) {
                        kwpTransition.kwp1281().sendACKBlockKeepAlive();
                        Logger::log("Keep-alive");
                        Clock::wait(1200);
                    }

                    kwpTransition.connectKWP2000();

                    ident = kwpTransition.connectKWP1281();
                    Logger::log("Successfully entered kwp1281 into session");
                    Logger::log(std::format("ECU identification: {}", ident));
                }
                catch(std::exception& e){
                    Logger::log(e.what());
                }
                
            }
            else {
                Logger::log("Error opening FTDI interface");
            }


            
        }
    }
    else {
        printUsage();
    }
    
}

void printUsage() {

    Logger::log("You are misusing the command prompt");

}

// Todo list:
// Fonction qui patch les valeurs ram hardcoded
// Fonction qui patch le fichier (ajouter au switch)
// Interface FTDI
// Block reponse KWP2000
// Interface KWP1281
// Interface KWP2000