#include <string>
#include <libusb-1.0/libusb.h>

void detach_device_from_ftdi_sio_kernel(const std::string& serial);
bool isRightDeviceFromSerial(libusb_device* device, libusb_device_handle* device_handle, const std::string& serial);
