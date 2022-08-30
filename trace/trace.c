#include <fcntl.h>
#include <poll.h>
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

int
get_trace_fd(int mali_fd)
{
        uint32_t flags = 0;
        int ret = ioctl(mali_fd, _IOW(0x80, 18, uint32_t), &flags);
        if (ret == -1) {
                fprintf(stderr, "ioctl(TLSTREAM_ACQUIRE): %m\n");
                abort();
        }
        return ret;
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
}
