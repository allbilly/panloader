#include <fcntl.h>
#include <poll.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

void
write_file(const char *filename, const char *text)
{
        int fd = open(filename, O_WRONLY | O_TRUNC);
        if (fd == -1) {
                fprintf(stderr, "open(\"%s\"): %m\n", filename);
                return;
        }

        size_t len = strlen(text);
        ssize_t ret = write(fd, text, len);
        if (ret == -1) {
                fprintf(stderr, "write(\"%s\"): %m\n", filename);
                return;
        }

        ret = close(fd);
        if (ret == -1) {
                fprintf(stderr, "close(\"%s\"): %m\n", filename);
                return;
        }
}

int
xopen(const char *filename, int flags)
{
        int ret = open(filename, flags);
        if (ret == -1) {
                fprintf(stderr, "open(\"%s\"): %m\n", filename);
                abort();
        }

        return ret;
}

void
setup_mali_fd(int mali_fd)
{
        int ret;

        uint32_t ver = 0;
        ret = ioctl(mali_fd, _IOWR(0x80, 52, uint32_t), &ver);
        if (ret == -1) {
                fprintf(stderr, "ioctl(VERSION_CHECK): %m\n");
                abort();
        }

        uint32_t create_flags = 0;
        ret = ioctl(mali_fd, _IOW(0x80, 1, uint32_t), &create_flags);
        if (ret == -1) {
                fprintf(stderr, "ioctl(SET_FLAGS): %m\n");
                abort();
        }
}

/* Enable additional tracepoints for latency measurements (TL_ATOM_READY,
 * TL_ATOM_DONE, TL_ATOM_PRIO_CHANGE, TL_ATOM_EVENT_POST)
 */
#define BASE_TLSTREAM_ENABLE_LATENCY_TRACEPOINTS (1 << 0)

/* Indicate that job dumping is enabled. This could affect certain timers
 * to account for the performance impact.
 */
#define BASE_TLSTREAM_JOB_DUMPING_ENABLED (1 << 1)

/* Enable KBase tracepoints for CSF builds */
#define BASE_TLSTREAM_ENABLE_CSF_TRACEPOINTS (1 << 2)

/* Enable additional CSF Firmware side tracepoints */
#define BASE_TLSTREAM_ENABLE_CSFFW_TRACEPOINTS (1 << 3)

int
get_trace_fd(int mali_fd)
{
        uint32_t flags = BASE_TLSTREAM_ENABLE_CSFFW_TRACEPOINTS;

        int ret = ioctl(mali_fd, _IOW(0x80, 18, uint32_t), &flags);
        if (ret == -1) {
                fprintf(stderr, "ioctl(TLSTREAM_ACQUIRE): %m\n");
                abort();
        }
        return ret;
}


struct reader {
        void *data;
        void *end;
};

static uint32_t
read_u32(struct reader *r)
{
        uint32_t result;
        memcpy(&result, r->data, 4);
        r->data += 4;
        return result;
}

static uint32_t
read_u8(struct reader *r)
{
        uint8_t result;
        memcpy(&result, r->data, 1);
        r->data += 1;
        return result;
}

static char *
read_str(struct reader *r, uint32_t len)
{
        char *ret = r->data;
        r->data += len;
        return ret;
}

static char *
read_sized_str(struct reader *r)
{
        uint32_t len = read_u32(r);
        return read_str(r, len);
}

static bool
read_eof(struct reader *r)
{
        if (r->data > r->end)
                fprintf(stderr, "reader overflow!\n");
        return r->data >= r->end;
}

static void
dump_timeline_tracepoints(struct reader *r)
{
        uint32_t mipe_w0 = read_u32(r);
        uint32_t mipe_w1 = read_u32(r);
        uint8_t protocol_version = read_u8(r);
        uint8_t pointer_size = read_u8(r);
        uint32_t tp_count = read_u32(r);

        printf("tracepoints w0 0x%x w1 0x%x, ver %i, pointers are %i bytes:\n",
               mipe_w0, mipe_w1, protocol_version, pointer_size);

        for (unsigned i = 0; i < tp_count; ++i) {
                uint32_t name = read_u32(r);
                char *string_name = read_sized_str(r);
                char *desc = read_sized_str(r);
                char *arg_types = read_sized_str(r);
                char *arg_names = read_sized_str(r);

                printf("  name %i s '%s' d '%s' a '%s' n '%s'\n",
                       name, string_name, desc, arg_types, arg_names);
        }
        /* Check for overflow */
        read_eof(r);
}

static void
dump_timeline_enums(struct reader *r)
{
        while (!read_eof(r)) {
                uint32_t msg_id = read_u32(r);
                char *arg_name = read_sized_str(r);
                uint32_t value = read_u32(r);
                char *value_str = read_sized_str(r);

                printf("  enum %i s '%s' v %i n '%s'\n",
                       msg_id, arg_name, value, value_str);
        }
}


#define DEVNAME "mali0"
#define DEVICE "/sys/class/misc/"DEVNAME"/device"
#define DEBUGFS "/sys/kernel/debug/"DEVNAME
#define DEVFILE "/dev/"DEVNAME

int
main(void)
{
        write_file(DEVICE"/firmware_config/Log verbosity/cur", "3");
        write_file(DEBUGFS"/fw_trace_enable_mask", "0xffffffffffffffff");

        int fw_traces = xopen(DEBUGFS"/fw_traces", O_RDONLY);
        int mali_trace = xopen(DEBUGFS"/mali_trace", O_RDONLY);
        int mali_fd = xopen(DEVFILE, O_RDWR);
        setup_mali_fd(mali_fd);
        int trace_fd = get_trace_fd(mali_fd);

        char buf[131072];
        int sz = read(trace_fd, buf, 131072);
        printf("read %i bytes\n", sz);

        struct reader r = {
                .data = buf,
                .end = buf + sz,
        };

        dump_timeline_tracepoints(&r);
        dump_timeline_tracepoints(&r);
        dump_timeline_tracepoints(&r);
        dump_timeline_enums(&r);
}
