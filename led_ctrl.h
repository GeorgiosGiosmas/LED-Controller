#ifndef LED_CTRL_H
#define LED_CTRL_H

#include <linux/ioctl.h>

#define LED_COUNT 4

/* ioctl magic number — pick something unique */
#define LED_MAGIC 'L'

/* ioctl commands */
#define LED_ON         _IOW(LED_MAGIC, 0, int)   /* turn LED n on  */
#define LED_OFF        _IOW(LED_MAGIC, 1, int)   /* turn LED n off */
#define LED_BLINK      _IOW(LED_MAGIC, 2, int)   /* blink LED n    */
#define LED_STATUS_ALL _IOR(LED_MAGIC, 3, int)   /* get all states as bitmask */

/* LED states */
#define LED_STATE_OFF   0
#define LED_STATE_ON    1
#define LED_STATE_BLINK 2

#endif