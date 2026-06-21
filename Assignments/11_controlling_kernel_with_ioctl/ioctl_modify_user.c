#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <sys/ioctl.h>

#define DEVICE "/dev/ioctl_driver"

#define IOCTL_MAGIC 'k'

#define IOCTL_GET_COUNT    _IOR(IOCTL_MAGIC,1,int)
#define IOCTL_RESET_BUFFER _IO(IOCTL_MAGIC,2)
#define IOCTL_SET_DEBUG    _IOW(IOCTL_MAGIC,3,int)

int main()
{
    int fd;
    int count;
    int debug = 1;

    char msg[] = "Hello Driver";

    fd = open(DEVICE, O_RDWR);

    if(fd < 0){
        perror("open");
        return 1;
    }

    printf("Enabling Debug Mode...\n");
    ioctl(fd, IOCTL_SET_DEBUG, &debug);

    write(fd, msg, strlen(msg));

    ioctl(fd, IOCTL_GET_COUNT, &count);
    printf("Write Count = %d\n", count);

    ioctl(fd, IOCTL_RESET_BUFFER);

    debug = 0;

    printf("Disabling Debug Mode...\n");
    ioctl(fd, IOCTL_SET_DEBUG, &debug);

    close(fd);

    return 0;
}
