// VAGEDC15Logger.cpp : Ce fichier contient la fonction 'main'. L'exécution du programme commence et se termine à cet endroit.
//

#include <iostream>
#include <format>
#include "Logger.h"
#include "Transport/FTDITransport.h"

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
            FTDITransport ftdi{"A6000001"};
            if (ftdi.open()) {
                Logger::log("Successfully connected to FTDI interface");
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