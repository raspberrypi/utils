#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "rpierrorlog.h"

#define MAX_ENTRIES (RPI_ERROR_LOG_MAX_SIZE / RPI_ERROR_LOG_ENTRY_SIZE)

static void usage(FILE *out, const char *progname)
{
    fprintf(out,
        "Usage: %s <command>\n"
        "\n"
        "Show or clear the fatal boot errors that the bootloader logs in the EEPROM\n"
        "of Raspberry Pi 5 family devices.\n"
        "\n"
        "Commands:\n"
        "  get    Show the logged errors, oldest first\n"
        "  clear  Clear the logged errors\n"
        "  help   Show this help\n"
        "\n"
        "Run get and clear with sudo.\n",
        progname);
}

static void print_error(const char *what, RPI_ERROR_LOG_STATUS rc)
{
    fprintf(stderr, "%s: %s%s\n", what, rpi_error_log_strerror(rc),
            rc == RPI_ERROR_LOG_PERMISSION_DENIED && geteuid() != 0 ? " (run with sudo)" : "");
}

static int cmd_get(void)
{
    RPI_ERROR_LOG_ENTRY entries[MAX_ENTRIES];
    size_t count;
    RPI_ERROR_LOG_STATUS rc;

    rc = rpi_error_log_get(entries, MAX_ENTRIES, &count);
    if (rc != RPI_ERROR_LOG_SUCCESS) {
        print_error("Failed to read the error log", rc);
        return 1;
    }

    if (count == 0) {
        printf("No boot errors logged\n");
        return 0;
    }

    printf("Boot errors, oldest first:\n");
    for (size_t i = 0; i < count; i++)
        printf("0x%02x %s\n", entries[i].error_code,
               rpi_error_log_boot_error_name(entries[i].error_code));

    return 0;
}

static int cmd_clear(void)
{
    RPI_ERROR_LOG_ENTRY entries[MAX_ENTRIES];
    size_t count;
    RPI_ERROR_LOG_STATUS rc;

    rc = rpi_error_log_clear();
    if (rc != RPI_ERROR_LOG_SUCCESS) {
        print_error("Failed to clear the error log", rc);
        return 1;
    }

    rc = rpi_error_log_get(entries, MAX_ENTRIES, &count);
    if (rc != RPI_ERROR_LOG_SUCCESS) {
        print_error("Failed to check the cleared error log", rc);
        return 1;
    }
    if (count != 0) {
        fprintf(stderr, "Failed to clear the error log: Errors are still logged\n");
        return 1;
    }

    printf("Error log cleared\n");
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        usage(stderr, argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "get") == 0)
        return cmd_get();

    if (strcmp(argv[1], "clear") == 0)
        return cmd_clear();

    if (strcmp(argv[1], "help") == 0 || strcmp(argv[1], "-h") == 0 ||
        strcmp(argv[1], "--help") == 0) {
        usage(stdout, argv[0]);
        return 0;
    }

    fprintf(stderr, "Unknown command: %s\n\n", argv[1]);
    usage(stderr, argv[0]);
    return 1;
}
