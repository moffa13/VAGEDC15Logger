#include "usb.h"
#include <libusb-1.0/libusb.h>

static bool isRightDeviceFromSerial(libusb_device* device, libusb_device_handle* device_handle, const std::string& serial){
    libusb_device_descriptor descriptor;
    if(libusb_get_device_descriptor(device, &descriptor) != 0) return false;
    uint8_t serialNumberIndex = descriptor.iSerialNumber;
    unsigned char serialRaw[64];
    int serialLength = libusb_get_string_descriptor_ascii(device_handle, serialNumberIndex, &serialRaw[0], sizeof(serial));

    if(serialLength < 0 || serialLength != static_cast<int>(serial.size()))
        return false;
    
    return serial == std::string(reinterpret_cast<const char*>(serial.data()), serialLength);
}

void detach_device_from_ftdi_sio_kernel(const std::string& serial){

    libusb_device **list;
    size_t n = libusb_get_device_list(nullptr, &list);


    for(size_t i{0}; i < n; ++i){
        libusb_device *device = list[i];
        libusb_device_handle *device_handle;
        bool found{false};
        if(libusb_open(device, &device_handle) != 0) continue;
        if(isRightDeviceFromSerial(device, device_handle, serial)){
            if(libusb_kernel_driver_active(device_handle, 0) == 1)
                libusb_detach_kernel_driver(device_handle, 0);
            found = true;
        }
        libusb_close(device_handle);
        if(found)
            break;
    }   
    
    libusb_free_device_list(list, 1);

}



