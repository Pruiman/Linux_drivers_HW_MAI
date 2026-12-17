#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

#define SIZE 100
#define MAC_LEN 6

int main(void)
{
    const unsigned char mac[MAC_LEN] = {0x38, 0xd5, 0x7a, 0xde, 0xe6, 0x77};
    unsigned int words[SIZE / sizeof(unsigned int)];
    const unsigned char *bytes = (const unsigned char *)words;
    const volatile unsigned int *regs;
    int i, j, found = 0;

    int fd = open("/dev/nic", O_RDONLY);
    if (fd < 0) {
        perror("open /dev/nic");
        return 1;
    }

    void *addr = mmap(NULL, SIZE, PROT_READ, MAP_SHARED, fd, 0);
    if (addr == MAP_FAILED) {
        perror("mmap");
        close(fd);
        return 1;
    }

    regs = addr;
    for (i = 0; i < (int)(SIZE / sizeof(unsigned int)); i++)
        words[i] = regs[i];

    if (munmap(addr, SIZE) < 0) {
        perror("munmap");
        close(fd);
        return 1;
    }
    close(fd);

    printf("BAR0, первые 100 байтов (смещения в hex):\n");
    for (i = 0; i < SIZE; i++) {
        if (i % 10 == 0)
            printf("%02X: ", (unsigned)i);
        printf("%02X%c", (unsigned)bytes[i], i % 10 == 9 ? '\n' : ' ');
    }

    for (i = 0; i <= SIZE - MAC_LEN; i++) {
        for (j = 0; j < MAC_LEN; j++)
            if (bytes[i + j] != mac[j])
                break;

        if (j == MAC_LEN) {
            printf("MAC найден на смещении %d (0x%02X): ", i, (unsigned)i);
            for (j = 0; j < MAC_LEN; j++)
                printf("%02x%c", (unsigned)bytes[i+j], j == MAC_LEN-1 ? '\n' : ':');
            found = 1;
        }
    }

    if (!found)
        printf("MAC не найден в первых 100 байтах BAR0.\n");
    return found ? 0 : 2;
}
