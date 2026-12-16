# Bitflip demo

This is a simple demo of what a bitflip hazard can do.
App1 is the monitor.
It starts and yields to App2 which read a region of memory and prints it.
App1 also starts App3 on another hart, which will mimic a bitflip : it will randomly change bits in the region of memory read by app2. This way the bitflip should be visible when the value printed by app2 changes.
The goal is to develop a monitor that will prevent these bitflips, so that app2 always prints the same message.
It is important to take note that the monitor will not make a difference between the regions of memory and assure its complete integrity. In this demo, bitflips will only happen in a specific region of memory for the sake of visibility, but in a real life situation, bitflips can happen in various regions of memory:
- in the region reserved for the program code, leading to (most likely) crashes, but also instruction skip and other undefined behavior
- in the region reserved for the program stack, which can change the return pointer, local variables and pointers, leading to data corruption, unauthorized reads, crashes or alter the instructions taken
- in other regions of memory, where data lies