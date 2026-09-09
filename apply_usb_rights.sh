#!/bin/sh

sudo tee /etc/udev/rules.d/99-ftdi.rules << 'EOF'
SUBSYSTEM=="usb" ATTR{idVendor}=="0403", MODE="0666"
EOF

sudo udevadm control --reload-rules
sudo udevadm trigger

echo "Done. If it still requires root, please unlplug/replug the usb device"



