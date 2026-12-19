# **Keypad Calculator with 4-Digit 7-Segment Display**

*This was a course(Microprocessor and Interfacing Theory) project, so I have to used HAL library(teaches in the course) rather than my usual repositories with "Bare-Metal/Register Level" code.*

## Below are some Images and Screenshots of the Hardware Prototype, CubeMX Configuration and Terminal Logs via UART.

### The Keypad and Display Module (Active)
![Output Look](Screenshots/Keypad_and_Display0.jpeg)

### The Multiplication Operator on Display(H-Shaped X)
![The Multiplication Operator on Display](Screenshots/Multiplication_Symbol.jpeg)

### Showing Display Limit Crossed(dLC), if result is more than 4 Digit
![Showing DLC = Display Limit Crossed, if the result is more than 4 Digit](Screenshots/DLC.jpeg)

### Initial all button input test
![Checking if I am getting all button response](Screenshots/All_Button_Position.png)

### Position Log, while doing calculation
![It logs the current pressed button via UART](Screenshots/Position_Logging_While_Calculation.png)

### Pin Configuration for Keypad and Display Module (CubeMX)
![It shows the pin configuration for the Keypad and the Display Module](Screenshots/Pin_Configurations.png)


## Components Used
- STM32F103C8T6 (Bluepill - Microcontroller)
- Keypad (HX-543)
- 4-Digit 7-Segment Multiplexed Module 
   *Digit ON = VCC & Segment ON = VCC*
- ST-Link v2 Programmer
- USB-to-TTL CP2102
- Resistors (To limit current for LED Segments)
- Connecting wires (Male/Female)

## To generate HEX codes for 7-Segment Display, checkout this website
[Website Link](https://medsan0.github.io/7-segment-generator/)

*Thank you for checking out the repository.*
