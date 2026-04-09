
# rpierrorlog

The Raspberry Pi EEPROM error log service is a mailbox based API that
allows the fatal boot errors recorded by the bootloader to be read and
cleared.

When a boot fails with a fatal error the bootloader writes the error code
to the SPI EEPROM, then flashes it on the activity LED and restarts. The
code can still be read once the device has booted again.

This service currently only exists on the Raspberry Pi 5 family of
devices running AB-capable firmware.

Although this service can be used via raw vcmailbox commands the
recommended API is either the command line rpi-error-log application
or the librpierrorlog.so shared library.

## Build Instructions

Install prerequisites with `sudo apt install cmake` - you need at least version 3.10.

```
mkdir build
cd build
cmake ..
make
sudo make install
```

If overwriting the system (APT) installed `rpi-error-log` set the CMake
install prefix to `/usr`. Otherwise, there will be a library mismatch because
the default install prefix is `/usr/local`:

```
cmake -DCMAKE_INSTALL_PREFIX=/usr ..
```

## Usage

Run `get` and `clear` with `sudo`.

Display usage instructions:

```
rpi-error-log help
```

Show the logged errors, oldest first:

```
sudo rpi-error-log get
```

Each error is shown with its code and its name, for example:

```
Boot errors, oldest first:
0x21 Partition is not FAT
```

Clear the logged errors:

```
sudo rpi-error-log clear
```

## Error handling and debug

If an operation fails then `rpi-error-log` prints the reason
e.g. `Failed to read the error log: Not supported by this firmware` and
returns exit code 1. The library returns the reason as an
`RPI_ERROR_LOG_STATUS` value (`rpierrorlog.h`) and `rpi_error_log_strerror()`
returns its message.

The firmware logs can be viewed with `sudo vclog -m` for additional debug.

| Status | Message | Description |
|--------|---------|-------------|
| `RPI_ERROR_LOG_SUCCESS` | Success | |
| `RPI_ERROR_LOG_INVALID_ARG` | Invalid argument | A NULL pointer or a zero size was passed to the library |
| `RPI_ERROR_LOG_PERMISSION_DENIED` | Permission denied | `/dev/vcio` could not be opened; run with `sudo` |
| `RPI_ERROR_LOG_NO_DEVICE` | /dev/vcio not found | The OS has no `/dev/vcio` |
| `RPI_ERROR_LOG_MAILBOX_FAILED` | Firmware request failed | The mailbox request failed e.g. it timed out |
| `RPI_ERROR_LOG_NOT_SUPPORTED` | Not supported by this firmware | The firmware does not have this service e.g. Raspberry Pi 4 or an older bootloader |
| `RPI_ERROR_LOG_SPI_IN_USE` | EEPROM SPI pins are claimed by the OS | The OS has set up the EEPROM's SPI pins |
| `RPI_ERROR_LOG_NO_PARTITIONING` | EEPROM is not A/B partitioned | The EEPROM image has no error log (`clear` only) |
| `RPI_ERROR_LOG_WRITE_PROTECTED` | EEPROM is write protected | The log cannot be erased (`clear` only) |
| `RPI_ERROR_LOG_EEPROM_FAILED` | EEPROM access failed | The firmware could not read or erase the log |
| `RPI_ERROR_LOG_BAD_FORMAT` | Unsupported error log format | The log uses a format that this version does not know |

## Notes

Committing a bootloader update clears the log, because its errors came from
the previous bootloader.

Errors are not logged when booting via USB (rpiboot), for SPI EEPROM errors
or while the EEPROM is write protected. The same error is logged at most
twice in a row, and when the log is full the bootloader starts a new one.
