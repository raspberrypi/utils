#ifndef RPI_ERROR_LOG_H
#define RPI_ERROR_LOG_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

#define RPI_ERROR_LOG_ENTRY_SIZE  8     /* error_code (u32 LE) + ~error_code (u32 LE) */
#define RPI_ERROR_LOG_MAX_SIZE    4096

typedef struct {
    uint32_t error_code;
} RPI_ERROR_LOG_ENTRY;

typedef enum {
    RPI_ERROR_LOG_SUCCESS           = 0,
    RPI_ERROR_LOG_INVALID_ARG       = 1,
    RPI_ERROR_LOG_PERMISSION_DENIED = 2,
    RPI_ERROR_LOG_NO_DEVICE         = 3,
    RPI_ERROR_LOG_MAILBOX_FAILED    = 4,
    RPI_ERROR_LOG_NOT_SUPPORTED     = 5,
    RPI_ERROR_LOG_SPI_IN_USE        = 6,
    RPI_ERROR_LOG_NO_PARTITIONING   = 7,
    RPI_ERROR_LOG_WRITE_PROTECTED   = 8,
    RPI_ERROR_LOG_EEPROM_FAILED     = 9,
    RPI_ERROR_LOG_BAD_FORMAT        = 10,
} RPI_ERROR_LOG_STATUS;

/**
 * Read the error log sector from the EEPROM via the firmware mailbox and
 * return its entries, oldest first. Damaged entries are skipped.
 *
 * @param entries      Output buffer for parsed entries.
 * @param max_entries  Size of the entries buffer.
 * @param out_count    Output: number of entries stored in entries, 0 if
 *                     nothing has been logged since the log was cleared.
 * @return             RPI_ERROR_LOG_SUCCESS or the reason for the failure.
 */
RPI_ERROR_LOG_STATUS rpi_error_log_get(RPI_ERROR_LOG_ENTRY *entries, size_t max_entries, size_t *out_count);

/**
 * Clear the EEPROM error log via the firmware mailbox (SET_EEPROM_ERROR_LOGS).
 *
 * @return  RPI_ERROR_LOG_SUCCESS or the reason for the failure.
 */
RPI_ERROR_LOG_STATUS rpi_error_log_clear(void);

/**
 * Describe a status returned by rpi_error_log_get() or rpi_error_log_clear().
 *
 * @param status  The status.
 * @return        A constant string describing the status.
 */
const char *rpi_error_log_strerror(RPI_ERROR_LOG_STATUS status);

/**
 * Translate a bootloader error code to a human-readable string.
 *
 * @param error_code  The error_code field from RPI_ERROR_LOG_ENTRY.
 * @return            A constant string describing the error.
 */
const char *rpi_error_log_boot_error_name(uint32_t error_code);

#ifdef __cplusplus
}
#endif

#endif /* RPI_ERROR_LOG_H */
