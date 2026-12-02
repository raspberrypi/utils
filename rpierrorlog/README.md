
# rpierrorlog

Tool to read and clear the fatal boot errors that the bootloader logs in the
SPI EEPROM on Raspberry Pi 5 family devices.

The log keeps the error code of each fatal boot error, so the reason for a
failed boot can still be read after the device restarts. Installing a
bootloader update clears the log, because the errors in it came from the
previous bootloader version. The log only exists on AB-capable firmware.

**Build Instructions**

Install prerequisites with "sudo apt install cmake" - you need at least version 3.10.

 - *mkdir build*
 - *cd build*
 - *cmake ..*
 - *make*
 - *sudo make install*

**Usage**

* rpi-error-log        (Shows usage information)
* rpi-error-log get    (Read and print all EEPROM error log entries - Pi 5 family boards only)
* rpi-error-log clear  (Clear the EEPROM error log and verify it is empty - Pi 5 family boards only)
