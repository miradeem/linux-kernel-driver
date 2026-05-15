#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "mydriver.h"

int main()
{
    int fd, len, mode;

    /* Open the device */
    fd = open("/dev/mydriver", O_RDWR);
    if (fd < 0) {
        perror("Failed to open /dev/mydriver");
        return 1;
    }
    printf("Device opened successfully\n");

    /* Write something so buffer has content */
    write(fd, "hello ioctl", 11);
    printf("Wrote 'hello ioctl' to device\n");

    /* Test MYDRIVER_GET_LEN */
    ioctl(fd, MYDRIVER_GET_LEN, &len);
    printf("Buffer length reported by driver: %d\n", len);

    /* Test MYDRIVER_SET_MODE */
    mode = 42;
    ioctl(fd, MYDRIVER_SET_MODE, &mode);
    printf("Set device mode to: %d\n", mode);

    /* Test MYDRIVER_CLEAR */
    ioctl(fd, MYDRIVER_CLEAR);
    printf("Buffer cleared\n");

    /* Verify buffer is empty after clear */
    ioctl(fd, MYDRIVER_GET_LEN, &len);
    printf("Buffer length after clear: %d\n", len);

    close(fd);
    printf("Device closed\n");
    return 0;
}