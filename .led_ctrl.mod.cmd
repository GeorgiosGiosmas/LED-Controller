savedcmd_led_ctrl.mod := printf '%s\n'   led_ctrl.o | awk '!x[$$0]++ { print("./"$$0) }' > led_ctrl.mod
