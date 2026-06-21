#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <string.h>

#define DEVICE "/dev/waitqdev"

void *reader_thread(void *arg)
{
    int fd;
    char buf[256];

    fd = open(DEVICE, O_RDONLY);

    printf("Reader: Waiting for data...\n");

    read(fd, buf, sizeof(buf));

    printf("Reader received: %s\n", buf);

    close(fd);

    return NULL;
}

void *writer_thread(void *arg)
{
    int fd;

    sleep(3);

    fd = open(DEVICE, O_WRONLY);

    char msg[] = "Hello from Writer";

    printf("Writer: Writing after 3 seconds...\n");

    write(fd, msg, strlen(msg));

    close(fd);

    return NULL;
}

int main()
{
    pthread_t t1, t2;

    pthread_create(&t1, NULL, reader_thread, NULL);
    pthread_create(&t2, NULL, writer_thread, NULL);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    return 0;
}
