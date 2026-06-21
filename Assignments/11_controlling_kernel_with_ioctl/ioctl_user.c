#include <stdio.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <string.h>

#define DEVICE "/dev/ioctldev"
#define MAJOR_NUM 510
#define IOCTL_MAGIC 'k'


#define IOCTL_GET_COUNT _IOR(IOCTL_MAGIC, 1, int)
#define IOCTL_RESET_BUFFER     _IO(IOCTL_MAGIC, 2)

int main() {
	int fd = open(DEVICE, O_RDWR);
	if (fd < 0) {
		perror("open");
		return 1;
	}
	char msg[] = "Hello ioctl!";
	write(fd, msg, strlen(msg));
	int count;
	ioctl(fd, IOCTL_GET_COUNT, &count);
	printf("Write count = %d\n", count);
	ioctl(fd, IOCTL_RESET_BUFFER);
	printf("Buffer reset.\n");
	close(fd);
	return 0;
}
