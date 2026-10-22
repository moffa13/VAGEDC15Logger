#include "FTDITransport.h"
#include "Logging/Logger.h"
#include "ftdi/ftd2xx.h"
#include "Transport/TransportException.h"
#include <format>
#include <string>
#include <vector>
#include <array>
#include <limits>
#include <stdexcept>

#ifdef __linux__
#include <libusb-1.0/libusb.h>
#include "Transport/linux/usb.h"
#endif

FTDITransport::FTDITransport(std::string serialno, int baudRate) : _serialno(std::move(serialno)), _baudRate(baudRate), _handle(nullptr)
{

}

FTDITransport::~FTDITransport()
{
	if (_handle)
		FT_Close(_handle);
}

void FTDITransport::check(FT_STATUS status, std::string_view operation)
{
	if (status != FT_OK)
	{
		throw TransportException(
			std::format("{} failed (status={})", operation, status)
		);
	}
}

void FTDITransport::ensureOpen() const
{
	if (_handle == nullptr)
		throw TransportException("Serial port is not open");
}

void FTDITransport::printDevices()
{
	auto devices = FTDITransport::devices();

	Logger::print(std::format("Number of connected devices: {}", devices.size()));

	size_t i{ 0 };
	for (const auto& device : devices) {
		Logger::print(std::format("{}: {}", i++, device));
	}
	
}

std::vector<std::string> FTDITransport::devices()
{

	std::vector<std::string> result{};


	DWORD nbConnectedDevices;

	FT_STATUS status = FT_ListDevices(
		&nbConnectedDevices,
		NULL,
		FT_LIST_NUMBER_ONLY
	);

	check(status, "FT_ListDevices");

	if (nbConnectedDevices == 0)
		return result;

	result.reserve(nbConnectedDevices);

	std::vector<std::array<char, 64>> devices(nbConnectedDevices);
	std::vector<char*> ptrs(nbConnectedDevices);


	for (DWORD i = 0; i < nbConnectedDevices; i++)
	{
		ptrs[i] = (devices[i]).data();
	}

	status = FT_ListDevices(
		ptrs.data(),
		&nbConnectedDevices,
		FT_LIST_ALL | FT_OPEN_BY_SERIAL_NUMBER
	);

#ifdef __linux__
    // FT_INVALID_HANDLE if not sudo
    if(status == 2){
        throw TransportException{"FT_INVALID_HANDLE: On Linux, be sure to run as sudo"};
    }
#endif

	check(status, "FT_ListDevices");

	
	for (DWORD i = 0; i < nbConnectedDevices; i++)
	{
		result.push_back(ptrs[i]);
	}
	
	return result;

}

bool FTDITransport::open() {

    int retry{2};
    FT_STATUS status;

    while(retry>0){

    	status = FT_OpenEx(
		    (PVOID)_serialno.c_str(),
		    FT_OPEN_BY_SERIAL_NUMBER,
		    &_handle
	    );

#ifdef __linux__
        if(status == FT_OK){
            retry = 0;
        }
        else if(status == FT_DEVICE_NOT_OPENED){
            // if usbserial & ftdio_sio enabled
            Logger::info("The device is probably being used by a kernel driver (ftdi_sio)", _serialno);
            Logger::info("Trying to detach usb with serial {} from default kernel driver...", _serialno);
            detach_device_from_ftdi_sio_kernel(_serialno);
            Logger::info("Success!");
        }
        retry--;
#else
        retry = 0;
#endif

    }



	check(status, "FT_OpenEx");

	setBaudRate(_baudRate);
	setParity(Parity::None);
	setFlowControl(FT_FLOW_NONE, 0, 0);
	setLatencyTimer(1);
	setRts(false);
	setDtr(true);

	setTimeouts(500, 500);

	return true;
}

uint32_t FTDITransport::read(uint8_t* data, size_t len)
{
	ensureOpen();

	if (len > (std::numeric_limits<DWORD>::max)()) {
		throw std::invalid_argument{ "read: length exceeds DWORD range" };
	}

	DWORD bytesRead{ 0 };
	FT_STATUS status = FT_Read(_handle, data, static_cast<DWORD>(len), &bytesRead);

	check(status, "FT_Read");

	return bytesRead;
}
uint32_t FTDITransport::write(const uint8_t * data, size_t len)
{

	ensureOpen();

	if (len > (std::numeric_limits<DWORD>::max)()) {
		throw std::invalid_argument{ "read: length exceeds DWORD range" };
	}

	DWORD bytesWritten;
	FT_STATUS status = FT_Write(_handle, const_cast<void*>(static_cast<const void*>(data)), static_cast<DWORD>(len), &bytesWritten);

	check(status, "FT_Write");

	return bytesWritten;
}

void FTDITransport::setBaudRate(int baudRate)
{

	ensureOpen();

	FT_STATUS status = FT_SetBaudRate(
		_handle,
		baudRate
	);

	check(status, "FT_SetBaudRate");

	_baudRate = baudRate;

}

void FTDITransport::setFlowControl(uint16_t usFlowControl, uint8_t uXonChar, uint8_t uXoffChar) {

	ensureOpen();

	if (usFlowControl != FT_FLOW_NONE && usFlowControl != FT_FLOW_RTS_CTS && usFlowControl != FT_FLOW_DTR_DSR && usFlowControl != FT_FLOW_XON_XOFF) {
		throw std::invalid_argument(
			"Undefined parity"
		);
	}
	FT_STATUS status = FT_SetFlowControl(
		_handle,
		usFlowControl,
		uXonChar,
		uXoffChar
	);

	check(status, "FT_SetFlowControl");
}

void FTDITransport::setLatencyTimer(uint8_t latency)
{

	ensureOpen();


	FT_STATUS status = FT_SetLatencyTimer(_handle, latency);

	check(status, "FT_SetLatencyTimer");

}

void FTDITransport::setParity(Parity parity)
{

	ensureOpen();

	FT_STATUS status = FT_SetDataCharacteristics(
		_handle,
		FT_BITS_8,
		FT_STOP_BITS_1,
		toFTDI(parity)
	);

	check(status, "FT_SetDataCharacteristics");

}

void FTDITransport::setDtr(bool on)
{

	ensureOpen();

	FT_STATUS status;

	if (on) {
		status = FT_SetDtr(
			_handle
		);
	}
	else {
		status = FT_ClrDtr(
			_handle
		);
	}

	check(status, "FT_Set/ClrDtr");

}

void FTDITransport::setRts(bool on)
{
	ensureOpen();

	FT_STATUS status;

	if (on) {
		status = FT_SetRts(
			_handle
		);
	}
	else {
		status = FT_ClrRts(
			_handle
		);
	}

	check(status, "FT_Set/ClrRts");


}

void FTDITransport::setBreak(bool on)
{

	ensureOpen();

	FT_STATUS status;

	if (on) {
		status = FT_SetBreakOn(
			_handle
		);
	}
	else {
		status = FT_SetBreakOff(
			_handle
		);
	}

	check(status, "FT_SetBreakOn/Off");

}

void FTDITransport::setTimeouts(uint32_t readTimeout, uint32_t writeTimeout) {
	ensureOpen();
	FT_STATUS status = FT_SetTimeouts(_handle, readTimeout, writeTimeout);
	check(status, "FT_SetTimeouts");
}

void FTDITransport::emptyRXBuffer()
{
	ensureOpen();
	FT_STATUS status = FT_Purge(_handle, FT_PURGE_RX);
	check(status, "FT_Purge");
}

void FTDITransport::emptyTXBuffer()
{
	ensureOpen();
	FT_STATUS status = FT_Purge(_handle, FT_PURGE_TX);
	check(status, "FT_Purge");
}
