// VAGEDC15Logger.cpp : Ce fichier contient la fonction 'main'. L'exécution du programme commence et se termine à cet endroit.
//

#include <iostream>
#include <format>
#include <memory>
#include "Logger.h"
#include "Transport/FTDITransport.h"
#include "Protocol/KWP1281.h"
#include "Protocol/KWP2000.h"
#include "Protocol/IKWP.h"
#include "Protocol/KWP1281Block.h"

void printUsage();

int main(int argc, char* argv[])
{

    Logger::log("----------- Welcome to VAGEDC15Logger -----------");
    Logger::breakLine(5);

    if (argc > 1) {
        std::string cmd{ argv[1] };
        if (cmd == "log") {
            Logger::log("Logging");
            FTDITransport::printDevices();
            auto ftdi = std::make_shared<FTDITransport>("A6000001", 9600);
            if (ftdi->open()) {
                Logger::log("Successfully connected to FTDI interface");
                KWP1281 kwp1281{ ftdi };
                KWP2000 kwp2000{ ftdi };
              
                Logger::log("Attempting 5 baud init...");
                if (kwp1281.wakeUp(0x01)) {
                    Logger::log("Successfully entered kwp1281 into session");


                    auto response = kwp1281.readBlock();
                    Logger::log(std::format("ECU identification: {}", std::string{ reinterpret_cast<char*>(response.data.data())}));


                    /*KWP1281Block endBlock;
                    endBlock.counter = 0x00;
                    endBlock.type = 0x06;
                    try {
                        kwp1281.sendBlock(endBlock);
                    }
                    catch (std::exception e) {
                        Logger::log(e.what());
                    }*/
                    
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