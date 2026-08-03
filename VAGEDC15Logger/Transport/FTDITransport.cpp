#include "FTDITransport.h"
#include "../Logger.h"

#include <format>
#include <WinBase.h>
#include <string>
#include <vector>
#include <array>

FTDITransport::FTDITransport(std::string serialno) : _serialno(std::move(serialno))
{



}

void FTDITransport::printDevices()
{

	DWORD nbConnectedDevices;

	FT_STATUS status = FT_ListDevices(
		&nbConnectedDevices,
		NULL,
		FT_LIST_NUMBER_ONLY
	);

	if (status != FT_OK) {
		throw std::runtime_error("FT_ListDevices failed");
		return;
	}

	Logger::log(std::format("Number of connected devices: {}", nbConnectedDevices));

	std::vector<std::array<char, 64>> devices(nbConnectedDevices);
	std::vector<char*> ptrs(nbConnectedDevices);


	for (int i = 0; i < nbConnectedDevices; i++)
	{
		ptrs[i] = (devices[i]).data();
	}

	status = FT_ListDevices(
		ptrs.data(),
		&nbConnectedDevices,
		FT_LIST_ALL | FT_OPEN_BY_SERIAL_NUMBER
	);

	if (status != FT_OK) {
		throw std::runtime_error("FT_ListDevices failed");
		return;
	}

	
	for (DWORD i = 0; i < nbConnectedDevices; i++)
	{
		Logger::log(std::format("{}: {}", i, ptrs[i]));
	}
	

}

bool FTDITransport::open() {

	FT_HANDLE handle;

	FT_STATUS status = FT_OpenEx(
		(PVOID)_serialno.c_str(),
		FT_OPEN_BY_SERIAL_NUMBER,
		&handle
	);

	if (status == FT_OK) {
		return true;
	}

	return false;
}

void FTDITransport::read(uint8_t* data, size_t len)
{}

void FTDITransport::write(const uint8_t * data, size_t len)
{}
