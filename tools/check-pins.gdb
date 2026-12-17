# Run with arm-none-eabi-gdb -nx -batch -x tools/check-pins.gdb
# Start OpenOCD first. The target will pause briefly, then resume.
set pagination off
set confirm off
target remote localhost:3333
monitor halt
printf "GPIOA MODER / AFRL / IDR  (PA2 MDIO, PA15 DE)\n"
x/xw 0x40020000
x/xw 0x40020020
x/xw 0x40020010
printf "GPIOD MODER / AFRL / IDR  (PD5 TX, PD6 RX)\n"
x/xw 0x40020C00
x/xw 0x40020C20
x/xw 0x40020C10
printf "ETH MACMIIAR / MACMIIDR\n"
x/2xw 0x40028010
monitor resume
detach
quit
