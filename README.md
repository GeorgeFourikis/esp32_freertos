# ESP32 FreeRTOS assignment
```
Homework
- Create an application using FreeRTOS
- Add three tasks with the following requirements
- Task 1:
    - If data is received on the serial port, it is echoed back.
    - If ‘r’, ‘g’ or ‘b’ is received, it is forwarded to Task 2 using a queue.
    - If a new value is received from Task 3, the message:
        `Hello, the button was clicked n times` is sent via the serial port, (n is the number received from Task 3)
- Task 2:
    - At Start, the LED1 is red.
    - If data is received from Task 1, the LED is turned the corresponding color (r…red, g…green, b…blue).
- Task 3:
    - If the boot button is pressed, a local counting variable is increased (counting button presses).
    - The new value of the variable is forwarded to Task 1 via a queue.
- Use the following serial port settings: 115200 8N1
```

## Tasks Overview
| Task | Priority | Core | Function |
|------|----------|------|----------|
| Task 3 (Button) | 3 (Highest) | 0 | Monitor boot button, count presses |
| Task 1 (Serial) | 2 (Medium) | 1 | Handle serial I/O, parse commands |
| Task 2 (LED) | 1 (Lowest) | 1 | Control NeoPixel colors |

## Inter-Task Communication
```cpp
QueueHandle_t colorQueue;   // Task 1 → Task 2 (char: 'r','g','b')
QueueHandle_t buttonQueue;  // Task 3 → Task 1 (int: button count)
```

## Commands
- **Type 'r'**: NeoPixel → Red
- **Type 'g'**: NeoPixel → Green  
- **Type 'b'**: NeoPixel → Blue
- **Press Boot Button**: Increment counter, display message

## Key Functions
```cpp
setNeoPixel(r, g, b)                   // Control RGB LED (0-255 each)
xQueueSend(queue, data, timeout)       // Send data between tasks
xQueueReceive(queue, data, timeout)    // Receive data between tasks
vTaskDelay(pdMS_TO_TICKS(ms))          // FreeRTOS delay (non-blocking)
```

## Expected Behavior
1. **Serial Echo**: All typed characters echo back immediately
2. **LED Control**: Commands 'r','g','b' change NeoPixel color
3. **Button Counter**: Boot button press shows "Hello, the button was clicked N times"
4. **Real-time**: Button presses never missed, LED changes immediate

## Code Structure
```
main.cpp
├── setup()           // Initialize hardware, create queues & tasks
├── buttonTask()      // Priority 3: Button monitoring with debouncing
├── serialTask()      // Priority 2: Serial I/O and command parsing  
└── ledTask()         // Priority 1: NeoPixel color control
```

## Hardware Setup
- **Board**: ESP32-S3-DevKitC-1
- **NeoPixel**: Pin 38
- **Boot Button**: Pin 0 (INPUT_PULLUP)
- **Serial**: 115200 baud, 8N1  
