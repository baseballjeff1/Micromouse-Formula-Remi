# Micromouse Formula Remi

## Overview
This was a year-long embedded systems and robotics project I completed with IEEE @ UCI in a small team. The goal was to design, develop, program, and test a mouse-shaped robot that can autonomously solve a 16x16 maze. Throughout the project, I gained hands-on experience in PCB design, soldering, STM32 microcontrollers, and hardware/software debugging.

## Formula Remi Software
This folder contains all of the embedded C firmware. Using the STM32CubeIDE, we used HAL to configure microcontroller pins for various functions such as I/O, ADC, and clocks. Each file in Core > Src represents a different function of the mouse, including motor movement, IR wall scanning, floodfill algorithm, and PID control systems. With a large codebase, I had to understand how functions interact on a systems level to maintain coherence. I also learned good coding practices such as initializing global variables and keeping functions concise.

## Bare Mouse
This folder contains our PCB design of the mouse, which our team designed on KiCAD. It includs the schematic and layout files. The PCB contains a 2-layer ground plane to elimate the need for ground traces across all subcircuits. Our team laid out THT and SMD components such as resistors, LEDs, motor/encoder pairs, IR emitter/receiver pairs, capacitors, buck converters, etc. This portion taught me how to place components wisely, keep large voltage traces short, and solder.

## Simulation Software (mms-cpp)
The mms-cpp folder is the software for the simulation. I simulated the mouse's floodfill algorithm, a modified DFS, for navigating the center of the maze. The entire maze is represented as a 16x16 array along with structs representing position, direction, and walls. On a high-level, the floodfill algorithms works in 3 steps:

1. **Scan walls**
As the mouse enters a new cell, an API call returns if a wall is blocked in front, left, or right. Using that information, the algorithm marks that on the 16x16 array corresponding to that given cell.

2. **Floodfill**
This calculates the minimum distance to get to the maze for all 256 cells from the mouse's current knowledge of walls. All cells start at MAX_COST, and by iterating through a queue, the costs are changed from each neighbor cell, accounting for wall blocks.

3. **Get Best Neighbor**
After the minimum distances to the center are computed for every cell, the mouse compares the cell costs from the north, south, east, and west. The mouse moves in the direction of the lowest cost neighbor cell.

This process is repeated for every move the mouse makes, learning more of the maze's walls and direction until it finds the center.