#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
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
main(void)
{
        write_file("/sys/class/misc/mali0/device/firmware_config/Log verbosity/cur", "3");
        write_file("/sys/kernel/debug/mali0/fw_trace_enable_mask", "0xffffffffffffffff");
}
