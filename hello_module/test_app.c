#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

int main()
{
    int fd0, fd1, fd2, i, n;
    int a[10];

    fd0 = open("/dev/ext_device0", O_RDONLY);
    fd1 = open("/dev/ext_device1", O_RDONLY);
    if (fd0 < 0 || fd1 < 0) {
        perror("open");
        return 1;
    }

    printf("1: Blocking read\n");
    for (i = 0; i < 4; i++) {
        read(fd0, a, sizeof(int));
        printf("dev0: %d\n", a[0]);
    }

    printf("2: Second open of the same device\n");
    if (open("/dev/ext_device0", O_RDONLY) < 0 && errno == EBUSY)
        printf("Success! open returned EBUSY\n");

    printf("3: Non-blocking read\n");
    fd2 = open("/dev/ext_device2", O_RDONLY | O_NONBLOCK);
    n = read(fd2, a, sizeof(int));
    if (n == -1 && errno == EAGAIN)
        printf("Success! read returned EAGAIN\n");

    printf("4: Slow reader, thread is killed\n");
    sleep(5);
    n = read(fd1, a, sizeof(a));
    printf("dev1: read %d numbers:", n / (int)sizeof(int));
    for (i = 0; i < n / (int)sizeof(int); i++)
        printf(" %d", a[i]);
    printf("\n");
    n = read(fd1, a, sizeof(a));
    if (n == 0)
        printf("Success! No more data, thread was killed\n");

    close(fd0);
    close(fd1);
    close(fd2);
    return 0;
}