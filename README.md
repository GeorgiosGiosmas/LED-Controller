# LED Controller — Linux Kernel Module

A Linux kernel module implementing a virtual LED controller with dual userspace interfaces: **ioctl** via a character device and **sysfs attributes** for shell-level control. Built and tested on a custom ARM Buildroot image running in QEMU.

---

## Project Structure

```
led_controller/
├── led_ctrl.c       — kernel module source
├── led_ctrl.h       — shared header (ioctl commands, LED state definitions)
├── test_led.c       — userspace test application
└── Makefile         — out-of-tree kernel module build
```

---

## What It Does

The module registers a character device at `/dev/led_ctrl` and manages **4 virtual LEDs**, each of which can be in one of three states: `OFF`, `ON`, or `BLINK`.

Userspace can control the LEDs through two independent interfaces:

**1. ioctl via `/dev/led_ctrl`** — for structured, programmatic control:

| Command | Direction | Description |
|---|---|---|
| `LED_ON` | write | Turn a specific LED on (by index) |
| `LED_OFF` | write | Turn a specific LED off (by index) |
| `LED_BLINK` | write | Set a specific LED to blink mode |
| `LED_STATUS_ALL` | read | Get a bitmask of all LEDs currently ON |

**2. sysfs attributes** — for direct shell control with `echo` and `cat`:

| File | Access | Description |
|---|---|---|
| `/sys/class/led_ctrl/led_ctrl/status` | read | Prints human-readable state of all 4 LEDs |
| `/sys/class/led_ctrl/led_ctrl/control` | write | Controls LEDs with `"<id> <state>"` syntax |

---

## Build

Cross-compiled for ARM using the Buildroot toolchain targeting `qemu_arm_versatile_defconfig`.

```bash
make ARCH=arm \
     CROSS_COMPILE=$(HOME)/buildroot/output/host/bin/arm-buildroot-linux-gnueabi- \
     KDIR=$(HOME)/buildroot/output/build/linux-6.18.7
```

---

## Usage

### Load the module

```bash
insmod led_ctrl.ko
dmesg | tail        # confirms: "led_ctrl: loaded. Major=251"
```

### sysfs interface (no app needed)

```bash
# Check all LED states
cat /sys/class/led_ctrl/led_ctrl/status
# LED0: OFF
# LED1: OFF
# LED2: OFF
# LED3: OFF

# Control LEDs
echo "1 blink" > /sys/class/led_ctrl/led_ctrl/control
echo "2 on"    > /sys/class/led_ctrl/led_ctrl/control
echo "3 on"    > /sys/class/led_ctrl/led_ctrl/control

# Verify
cat /sys/class/led_ctrl/led_ctrl/status
# LED0: OFF
# LED1: BLINK
# LED2: ON
# LED3: ON
```

### ioctl interface (test application)

```bash
./test_led_app
# ON bitmask: 0xd (LEDs on: 0 2 3 )
```

### Unload

```bash
rmmod led_ctrl
dmesg | tail        # confirms: "led_ctrl: unloaded"
```

---

## Demo Output

```
# insmod led_ctrl.ko
led_ctrl: loading out-of-tree module taints kernel.
# led_ctrl: loaded. Major=251
# echo "1 blink" > /sys/class/led_ctrl/led_ctrl/control
# led_ctrl: sysfs → LED 1 = blink
# echo "2 on" > /sys/class/led_ctrl/led_ctrl/control
# led_ctrl: sysfs → LED 2 = on
# echo "4 on" > /sys/class/led_ctrl/led_ctrl/control
sh: write error: Invalid argument        ← bounds check working correctly
# echo "3 on" > /sys/class/led_ctrl/led_ctrl/control
# led_ctrl: sysfs → LED 3 = on
# cat /sys/class/led_ctrl/led_ctrl/status
LED0: OFF
LED1: BLINK
LED2: ON
LED3: ON
# ./test_led_app
ON bitmask: 0xd (LEDs on: 0 2 3 )
# led_ctrl: LED 0 ON
led_ctrl: LED 2 ON
led_ctrl: LED 1 BLINK
```

---

## Key Kernel Concepts Demonstrated

- **Character device registration** — `alloc_chrdev_region`, `cdev_init`, `cdev_add`
- **Device class and node creation** — `class_create`, `device_create` → automatic `/dev` entry
- **ioctl interface** — `_IOW` / `_IOR` macro encoding, `unlocked_ioctl` handler
- **sysfs attributes** — `DEVICE_ATTR_RO`, `DEVICE_ATTR_WO`, `show` / `store` callbacks
- **Userspace memory safety** — `copy_from_user`, `copy_to_user`
- **Goto-based error cleanup** — reverse-order teardown in `module_init`
- **Kernel API compatibility** — `class_create` single-argument signature (kernel ≥ 6.4)

---

## Environment

| | |
|---|---|
| Target architecture | ARM (versatile-pb) |
| Build system | Buildroot |
| Kernel version | 6.18.7 |
| Emulator | QEMU `qemu_arm_versatile_defconfig` |
| Cross-compiler | `arm-buildroot-linux-gnueabi-gcc` |

---

## Part of

This module is **Project 1** in a series of embedded Linux kernel module projects designed to progressively build familiarity with Linux kernel internals and driver development patterns.

| Project | Concept |
|---|---|
| **1 — LED Controller** (this) | ioctl + sysfs |
| 2 — Message Queue | blocking I/O, wait queues |
| 3 — Watchdog Timer | miscdevice, kernel timers |
| 4 — Proc Filesystem Monitor | seq_file, kernel iterators |
| 5 — Network Packet Counter | Netfilter hooks |
