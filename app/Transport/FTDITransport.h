#pragma once
#include "Transport/ITransport.h"
#include "ftdi/ftd2xx.h"

#include <string>

class FTDITransport :
    public ITransport
{
public:
    FTDITransport(std::string serialno, int baudRate);
    ~FTDITransport();
    static void check(FT_STATUS status, std::string_view operation);
    void ensureOpen() const;
    static void printDevices();
    virtual bool open() override;
    virtual uint32_t read(uint8_t* data, size_t len) override;
    virtual uint32_t write(const uint8_t* data, size_t len) override;
    virtual void setBaudRate(int baudRate) override;
    void setFlowControl(uint16_t usFlowControl, uint8_t uXonChar, uint8_t uXoffChar);
    void setLatencyTimer(uint8_t latency);
    virtual void setParity(Parity parity) override;
    virtual void setDtr(bool on);
    virtual void setRts(bool on);
private:
    FT_HANDLE _handle;
    std::string _serialno;
    int _baudRate;
    virtual void setBreak(bool on) override;
    void setTimeouts(uint32_t readTimeout, uint32_t writeTimeout);
    virtual void emptyRXBuffer() override;
    virtual void emptyTXBuffer() override;

};

