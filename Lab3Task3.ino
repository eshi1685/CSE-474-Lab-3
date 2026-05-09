// Filename: Lab3Task3.ino
// Author: Eric Shi
// Date: 5/4/2026
// Description: This file implements 3 interrupt sources (button, BLE, timer)

// ========================== INCLUDES ==========================
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h> 

// ========================== MACROS ==========================
#define BUTTON_PIN  4 
#define LCD_ADDR  0x27
#define LCD_COLS  16
#define LCD_ROWS   2
LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);

// Generated from https://www.uuidgenerator.net
#define SERVICE_UUID        "1ce933f3-5c5d-4d4e-aac0-fefa983ce6b5"
#define CHARACTERISTIC_UUID "d0e32f28-865c-4bf4-a80a-da114235316e"

volatile bool buttonPressed = false;  // Set by button ISR
volatile bool timerTicked = false;  // Set by timer ISR every 1 second
volatile bool bleMessage = false;  // Set by BLE onWrite callback

unsigned int counter = 0; // Seconds elapsed
unsigned long pauseUntilMs = 0; // millis() deadline for message display
bool counterPaused = false; // True while a message is on screen

hw_timer_t *secTimer = NULL;

// ISR 3: BLE Callback Class
// Claude - 0 0 0
class MyCallbacks : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
        // Signal the main loop that a BLE message arrived.
        bleMessage = true;
    }
};

// ISR 2: Timer Interrupt Service Routine
// The hardware timer fires every 1 second (configured in setup).
// Claude - 4 0 0
void IRAM_ATTR timerISR() {
    timerTicked = true;   // Tell loop() to increment and display the counter
}

// ISR 1: Button Interrupt Service Routine
// Triggered on FALLING edge: INPUT_PULLUP means idle = HIGH, pressed = LOW.
// Claude - 0 0 0
void IRAM_ATTR buttonISR() {
    buttonPressed = true; // Tell loop() to show "Button Pressed" on the LCD
}

// Helper function that shows a temporary message and pause the counter display
// Claude - 1 0 0
void showMessage(const char* line1, const char* line2 = "") {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(line1);
    if (line2[0] != '\0') {
        lcd.setCursor(0, 1);
        lcd.print(line2);
    }
    pauseUntilMs  = millis() + 2000; // Pause counter display for 2 seconds
    counterPaused = true;
}

// Helper function that refreshes the counter on the LCD 
// Claude - 0 0 0
void displayCounter() {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Counter:");
    lcd.setCursor(0, 1);
    lcd.print(counter);
    lcd.print(" sec");
}

//Claude - 3 1 0
void setup() {
    Serial.begin(115200);

    //BLE Initialization 
    BLEDevice::init("EricShiESP32"); // Advertised device name
    BLEServer *pServer = BLEDevice::createServer();
    BLEService *pService = pServer->createService(SERVICE_UUID);
    BLECharacteristic *pCharacteristic = pService->createCharacteristic(
        CHARACTERISTIC_UUID,
        BLECharacteristic::PROPERTY_READ |
        BLECharacteristic::PROPERTY_WRITE
    );
    pCharacteristic->setCallbacks(new MyCallbacks());    // Attach BLE callback (ISR 3)
    pService->start();
    BLEAdvertising *pAdvertising = pServer->getAdvertising();
    pAdvertising->start();                               // Begin broadcasting

    // LCD Initialization 
    lcd.init();
    lcd.backlight();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Initializing...");

    // Timer Initialization (ISR 2)
    // timerBegin(freq): sets the timer tick frequency; 1,000,000 Hz = 1 MHz tick rate (1 µs per tick).
    secTimer = timerBegin(1000000); // 1 MHz tick rate
    timerAttachInterrupt(secTimer, &timerISR); // Attach ISR 2
    // Alarm fires every 1,000,000 ticks = 1 second; true sets auto-reload (repeating)
    timerAlarm(secTimer, 1000000, true, 0);

    // Button Initialization (ISR 1) 
    // INPUT_PULLUP: pin idles HIGH; pressing the button pulls it LOW (FALLING edge)
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), buttonISR, FALLING);

    delay(500);
    displayCounter();
    Serial.println("Setup complete. BLE advertising as 'MyESP32'.");
}

// Checks the three volatile flags set by the interrupt sources and updates the LCD accordingly
// Claude - 0 0 1
void loop() {
    // Check if the 2-second message pause has expired
    if (counterPaused && millis() >= pauseUntilMs) {
        counterPaused = false;
        displayCounter(); // Restore counter display after pause ends
    }

    // ISR 1 flag: button was pressed
    if (buttonPressed) {
        buttonPressed = false; // Clear flag immediately to avoid re-triggering
        Serial.println("Button Pressed");
        showMessage("Button Pressed"); // LCD write safe here (we are in loop)
    }

    // ISR 2 flag: one second has elapsed
    if (timerTicked) {
        timerTicked = false; // Clear flag immediately
        counter++; // Increment the running seconds counter
        if (!counterPaused) {
            displayCounter(); // Only refresh LCD if no message is showing
        }
        Serial.print("Counter: ");
        Serial.println(counter);
    }

    // BLE callback flag: a signal was received over BLE
    if (bleMessage) {
        bleMessage = false; // Clear flag immediately
        Serial.println("BLE: New Message received");
        showMessage("New Message!"); // LCD write safe here (we are in loop)
    }

    delay(10);
}
