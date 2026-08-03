#pragma once
#include "ITransport.h"
#include "ftdi/ftd2xx.h"

#include <string>

class FTDITransport :
    public ITransport
{



public:
    FTDITransport(std::string serialno);
    static void printDevices();
    bool open() override;
    virtual void read(uint8_t* data, size_t len) override;
    virtual void write(const uint8_t* data, size_t len) override;
private:
    FT_HANDLE _handle;
    std::string _serialno;

};

