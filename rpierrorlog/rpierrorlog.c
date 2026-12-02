#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <errno.h>
#include "rpierrorlog.h"

#define DEVICE_FILE_NAME    "/dev/vcio"
#define MAJOR_NUM           100
#define IOCTL_MBOX_PROPERTY _IOWR(MAJOR_NUM, 0, char *)

#if 0
#define LOG_DEBUG(...) do { \
    fprintf(stderr, __VA_ARGS__); \
} while (0)
#else
#define LOG_DEBUG(...) do { } while (0)
#endif

/* VideoCore mailbox error flag, by convention set on status 0 of property */
#define VC_MAILBOX_ERROR 0x80000000u

/* VideoCore sets most significant bit to indicate that the code/len has been set by the firmware */
#define VC_MAILBOX_COMPLETE 0x80000000u

/* Error log mailbox tags */
#define TAG_GET_EEPROM_ERROR_LOGS  0x0003009au  /* Read error log entries from EEPROM */
#define TAG_SET_EEPROM_ERROR_LOGS  0x0003809au  /* Clear error log in EEPROM */

/* Firmware status codes returned with VC_MAILBOX_ERROR by the error log tags */
#define EEPROM_AB_ERROR_SPI_GPIO          12u
#define EEPROM_AB_ERROR_NO_PARTITIONING   13u
#define EEPROM_AB_ERROR_WRITE_PROTECTED   14u

/* Big endian header at the start of the error log sector */
#define RPI_ERROR_LOG_MAGIC        0x55aaf66fu
#define RPI_ERROR_LOG_VERSION      1
#define RPI_ERROR_LOG_HEADER_SIZE  16

/* Common header for all firmware mailbox messages */
struct firmware_msg_header {
    uint32_t buf_size;
    uint32_t code;
    uint32_t tag;
    uint32_t tag_buf_size;
    uint32_t tag_req_resp_size;
};

/* Mailbox message for TAG_GET_EEPROM_ERROR_LOGS.
 *
 * Request:  reserved (ignored, 0)
 * Response: status (VC_MAILBOX_ERROR on failure) + raw error log sector
 */
struct firmware_error_log_msg {
    struct firmware_msg_header hdr;
    union {
        struct {
            uint32_t reserved;
        } req;
        struct {
            uint32_t status;
            uint8_t  data[RPI_ERROR_LOG_MAX_SIZE];
        } resp;
    };
    uint32_t end_tag;
};

/* Mailbox message for TAG_SET_EEPROM_ERROR_LOGS.
 *
 * Request:  reserved (ignored, 0)
 * Response: status (VC_MAILBOX_ERROR on failure)
 */
struct firmware_error_log_clear_msg {
    struct firmware_msg_header hdr;
    union {
        struct {
            uint32_t reserved;
        } req;
        struct {
            uint32_t status;
        } resp;
    };
    uint32_t end_tag;
};

static int mbox_open(void)
{
    int fd = open(DEVICE_FILE_NAME, O_RDWR);
    if (fd < 0)
        fprintf(stderr, "Failed to open %s: %s\n", DEVICE_FILE_NAME, strerror(errno));
    return fd;
}

static void mbox_close(int fd)
{
    close(fd);
}

static int mbox_property(int fd, void *msg)
{
    struct firmware_msg_header *hdr = (struct firmware_msg_header *)msg;
    int rc = ioctl(fd, IOCTL_MBOX_PROPERTY, msg);
    if (rc < 0) {
        fprintf(stderr, "ioctl_mbox_property failed: %d\n", rc);
        return -1;
    }

    LOG_DEBUG("hdr.code=0x%08x tag=0x%08x tag_buf_size=%u tag_req_resp_size=0x%08x\n",
              hdr->code, hdr->tag, hdr->tag_buf_size, hdr->tag_req_resp_size);

    /* The firmware sets bit 0 of the code when it rejects the request */
    if (hdr->code != VC_MAILBOX_COMPLETE ||
        !(hdr->tag_req_resp_size & VC_MAILBOX_COMPLETE))
        return -1;

    return 0;
}

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static const char *firmware_strerror(uint32_t status)
{
    switch (status & ~VC_MAILBOX_ERROR) {
    case EEPROM_AB_ERROR_SPI_GPIO:        return "SPI pins are claimed by the OS";
    case EEPROM_AB_ERROR_NO_PARTITIONING: return "this EEPROM image has no error log";
    case EEPROM_AB_ERROR_WRITE_PROTECTED: return "EEPROM is write protected";
    default:                              return "firmware error";
    }
}

const char *rpi_error_log_strerror(uint32_t error_code)
{
    switch (error_code) {
    case 0x03: return "Generic boot failure";
    case 0x04: return "Firmware (start*.elf) not found";
    case 0x05: return "Memory test failed";
    case 0x07: return "Kernel or device-tree not found or is not compatible";
    case 0x08: return "SDRAM failure";
    case 0x09: return "SDRAM mismatch";
    case 0x0a: return "Halting";
    case 0x11: return "Operation requires USB high current limit";
    case 0x12: return "SD card overcurrent";
    case 0x21: return "Partition is not FAT";
    case 0x22: return "Failed to read from partition";
    case 0x23: return "Extended partition not FAT";
    case 0x24: return "File signature or hash mismatch";
    case 0x25: return "Anti-rollback check failed";
    case 0x31: return "SPI EEPROM error";
    case 0x32: return "EEPROM is write protected";
    case 0x33: return "I2C error";
    case 0x34: return "Configuration error";
    case 0x43: return "RP1 not found";
    case 0x44: return "Unsupported board type";
    case 0x45: return "Fatal firmware error";
    case 0x46: return "Power failure type A";
    case 0x47: return "Power failure type B";
    default:   return "Unknown";
    }
}

int rpi_error_log_get(rpi_error_log_t *entries, size_t max_entries, size_t *out_count)
{
    struct firmware_error_log_msg msg = {0};
    size_t count = 0;
    size_t offset;
    uint32_t resp_len;
    int mb, rc;

    if (!entries || !out_count || max_entries == 0)
        return -1;

    mb = mbox_open();
    if (mb < 0)
        return -1;

    msg.hdr.buf_size      = sizeof(msg);
    msg.hdr.tag           = TAG_GET_EEPROM_ERROR_LOGS;
    msg.hdr.tag_buf_size  = sizeof(msg.resp);
    msg.req.reserved      = 0;

    rc = mbox_property(mb, &msg);
    mbox_close(mb);

    if (rc < 0)
        return -1;

    resp_len = msg.hdr.tag_req_resp_size & ~VC_MAILBOX_COMPLETE;
    if (resp_len != sizeof(msg.resp)) {
        fprintf(stderr, "Unexpected response length %u\n", resp_len);
        return -1;
    }

    if (msg.resp.status & VC_MAILBOX_ERROR) {
        fprintf(stderr, "Firmware returned error 0x%08x (%s) for GET_EEPROM_ERROR_LOGS\n",
                msg.resp.status, firmware_strerror(msg.resp.status));
        return -1;
    }

    if (be32(msg.resp.data) != RPI_ERROR_LOG_MAGIC) {
        /* No error has been logged on this EEPROM image yet, or it has no log sector */
        *out_count = 0;
        return 0;
    }

    if (be32(msg.resp.data + 4) != RPI_ERROR_LOG_MAX_SIZE - 8 ||
        be32(msg.resp.data + 8) != RPI_ERROR_LOG_VERSION) {
        fprintf(stderr, "Unsupported error log format\n");
        return -1;
    }

    for (offset = RPI_ERROR_LOG_HEADER_SIZE;
         offset < RPI_ERROR_LOG_MAX_SIZE && count < max_entries;
         offset += RPI_ERROR_LOG_ENTRY_SIZE) {
        uint32_t ec, ec_inv;

        memcpy(&ec,     msg.resp.data + offset,     sizeof(ec));
        memcpy(&ec_inv, msg.resp.data + offset + 4, sizeof(ec_inv));

        LOG_DEBUG("offset %zu ec=0x%08x ec_inv=0x%08x\n", offset, ec, ec_inv);

        /* Entries are only appended, so the first free entry ends the log */
        if (ec == 0xffffffffu && ec_inv == 0xffffffffu)
            break;

        if (ec_inv != (~ec & 0xffffffffu)) {
            /* Power was lost while this entry was being written */
            fprintf(stderr, "Skipping damaged entry at offset %zu\n", offset);
            continue;
        }

        entries[count++].error_code = ec;
    }

    *out_count = count;
    return 0;
}

int rpi_error_log_clear(void)
{
    struct firmware_error_log_clear_msg msg = {0};
    int mb, rc;

    mb = mbox_open();
    if (mb < 0)
        return -1;

    msg.hdr.buf_size     = sizeof(msg);
    msg.hdr.tag          = TAG_SET_EEPROM_ERROR_LOGS;
    msg.hdr.tag_buf_size = sizeof(msg.resp);

    rc = mbox_property(mb, &msg);
    mbox_close(mb);

    if (rc < 0)
        return -1;

    if (msg.resp.status & VC_MAILBOX_ERROR) {
        fprintf(stderr, "Firmware returned error 0x%08x (%s) for SET_EEPROM_ERROR_LOGS\n",
                msg.resp.status, firmware_strerror(msg.resp.status));
        return -1;
    }

    return 0;
}
