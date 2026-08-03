// VAGEDC15Logger.cpp : Ce fichier contient la fonction 'main'. L'exécution du programme commence et se termine à cet endroit.
//

#include <iostream>
#include <format>
#include <memory>
#include "Logger.h"
#include "Transport/FTDITransport.h"
#include "Protocol/KWP2000.h"
#include "Protocol/IKWP.h"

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
            auto ftdi = std::make_unique<FTDITransport>("A6000001", 9600);
            if (ftdi->open()) {
                Logger::log("Successfully connected to FTDI interface");
            }
            else {
                Logger::log("Error opening FTDI interface");
            }

            IKWP kwp{ std::move(ftdi)};
            KWP2000 kwp2000{kwp};

            Logger::log("Attempting 5 baud init...");
            kwp.init5baud(0x01);
            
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