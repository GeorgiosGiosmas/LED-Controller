#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "led_ctrl.h"

int main(void)
{
    int fd = open("/dev/led_ctrl", O_RDWR);
    if (fd < 0) 
    { 
        perror("open"); 
        return 1; 
    }

    /* Turn on LEDs 0 and 2 */
    int id = 0; 
    ioctl(fd, LED_ON, &id);

    id = 2; 
    ioctl(fd, LED_ON, &id);

    /* Blink LED 1 */
    id = 1; ioctl(fd, LED_BLINK, &id);

     /* Get status bitmask */
    int mask = 0;
    ioctl(fd, LED_STATUS_ALL, &mask);
    printf("ON bitmask: 0x%x (LEDs on: ", mask);
    for (int i = 0; i < LED_COUNT; i++)
        if (mask & (1 << i)) printf("%d ", i);
    printf(")\n");

    close(fd);

    return 0;
}