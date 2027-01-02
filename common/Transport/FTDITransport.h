#pragma once
#include "Transport/ITransport.h"
#include "ftdi/ftd2xx.h"

#include <string>
#include <vector>
#include <stdexcept>

inline UCHAR toFTDI(Parity p)
{
    switch (p) {
    case Parity::None:  return FT_PARITY_NONE;
    case Parity::Odd:   return FT_PARITY_ODD;
    case Parity::Even:  return FT_PARITY_EVEN;
    case Parity::Mark:  return FT_PARITY_MARK;
    case Parity::Space: return FT_PARITY_SPACE;
    }
    throw std::invalid_argument{ "Unknown parity" };
}

class FTDITransport :
    public ITransport
{
public:
    FTDITransport(std::string serialno, int baudRate);
    ~FTDITransport();
    static void check(FT_STATUS status, std::string_view operation);
    void ensureOpen() const;
    static void printDevices();
    static std::vector<std::string> devices();
    virtual bool open() override;
    virtual uint32_t read(uint8_t* data, size_t len) override;
    virtual uint32_t write(const uint8_t* data, size_t len) override;
    virtual void setBaudRate(int baudRate) override;
    void setFlowControl(uint16_t usFlowControl, uint8_t uXonChar, uint8_t uXoffChar);
    void setLatencyTimer(uint8_t latency);
    virtual void setParity(Parity parity) override;
    void setTimeouts(uint32_t readTimeout, uint32_t writeTimeout);
    virtual void setDtr(bool on);
    virtual void setRts(bool on);
private:
    virtual void setBreak(bool on) override;
    virtual void emptyRXBuffer() override;
    virtual void emptyTXBuffer() override;
    std::string _serialno;
    int _baudRate;
    FT_HANDLE _handle;

};
