#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#define NEOPIXEL_PIN 38
#define BUTTON_PIN 0

QueueHandle_t colorQueue;
QueueHandle_t buttonQueue;

void serialTask(void *parameter);
void ledTask(void *parameter);
void buttonTask(void *parameter);

void setNeoPixel(uint8_t r, uint8_t g, uint8_t b)
{
  neopixelWrite(NEOPIXEL_PIN, r, g, b);
}

void setup()
{
  Serial.begin(115200);
  Serial.println("FreeRTOS ESP32 app is starting...");

  pinMode(NEOPIXEL_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  setNeoPixel(40, 0, 0);

  colorQueue = xQueueCreate(5, sizeof(char));
  buttonQueue = xQueueCreate(10, sizeof(int));

  if (colorQueue == NULL || buttonQueue == NULL)
  {
    Serial.println("ERROR: Failed to create queues!");
    return;
  }

  Serial.println("Hardware initialization Done!");
  Serial.println("Queues creation Done!");

  xTaskCreatePinnedToCore(buttonTask, "ButtonTask", 2048, NULL, 3, NULL, 0);
  xTaskCreatePinnedToCore(serialTask, "SerialTask", 4096, NULL, 2, NULL, 1);
  xTaskCreatePinnedToCore(ledTask, "LEDTask", 2048, NULL, 1, NULL, 1);

  Serial.println("All FreeRTOS tasks created successfully!");
  Serial.println("System ready - type commands or press boot button!");
}

void loop()
{
  delay(1000);
}

void buttonTask(void *parameter)
{
  int buttonCount = 0;
  bool lastButtonState = HIGH;
  bool currentButtonState;

  Serial.println("Task 3 (Button Monitor) started");

  while (true)
  {
    currentButtonState = digitalRead(BUTTON_PIN);

    if (lastButtonState == HIGH && currentButtonState == LOW)
    {
      buttonCount++;

      Serial.print("Button pressed! Count: ");
      Serial.println(buttonCount);

      if (xQueueSend(buttonQueue, &buttonCount, portMAX_DELAY) != pdTRUE)
      {
        Serial.println("ERROR: Failed to send button count to queue");
      }

      while (digitalRead(BUTTON_PIN) == LOW)
      {
        vTaskDelay(pdMS_TO_TICKS(10));
      }

      vTaskDelay(pdMS_TO_TICKS(50));
    }

    lastButtonState = currentButtonState;
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void ledTask(void *parameter)
{
  char receivedColor;

  Serial.println("Task 2 (LED Controller) started");
  Serial.println("LED initialized to RED");

  while (true)
  {
    if (xQueueReceive(colorQueue, &receivedColor, portMAX_DELAY) == pdTRUE)
    {
      Serial.print("LED Task received color command: ");
      Serial.println(receivedColor);

      switch (receivedColor)
      {
      case 'r':
        setNeoPixel(40, 0, 0);
        Serial.println("NeoPixel set to RED");
        break;

      case 'g':
        setNeoPixel(0, 40, 0);
        Serial.println("NeoPixel set to GREEN");
        break;

      case 'b':
        setNeoPixel(0, 0, 40);
        Serial.println("NeoPixel set to BLUE");
        break;

      default:
        Serial.print("Unknown color command: ");
        Serial.println(receivedColor);
        setNeoPixel(0, 0, 0);
        break;
      }
    }

    vTaskDelay(pdMS_TO_TICKS(1));
  }
}

void serialTask(void *parameter)
{
  String inputString = "";
  int buttonCount = 0;

  Serial.println("Task 1 (Serial Communication Hub) started");
  Serial.println("Ready for commands! Type 'r', 'g', or 'b' to control LED");
  Serial.println("Press the boot button to see button counter");

  while (true)
  {
    while (Serial.available() > 0)
    {
      char incomingChar = Serial.read();
      Serial.print(incomingChar);

      if (incomingChar == '\n' || incomingChar == '\r')
      {
        Serial.println();

        if (inputString.length() > 0)
        {
          Serial.print("Received command: ");
          Serial.println(inputString);

          for (int i = 0; i < inputString.length(); i++)
          {
            char cmd = inputString.charAt(i);

            if (cmd == 'r' || cmd == 'g' || cmd == 'b')
            {
              Serial.print("Sending color command '");
              Serial.print(cmd);
              Serial.println("' to LED Task");

              if (xQueueSend(colorQueue, &cmd, pdMS_TO_TICKS(100)) != pdTRUE)
              {
                Serial.println("ERROR: Failed to send color command to LED task");
              }
            }
          }

          inputString = "";
        }
      }
      else
      {
        inputString += incomingChar;
      }
    }

    if (xQueueReceive(buttonQueue, &buttonCount, 0) == pdTRUE)
    {
      Serial.print("Hello, the button was clicked ");
      Serial.print(buttonCount);
      Serial.println(" times");
    }

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}