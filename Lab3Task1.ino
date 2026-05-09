// Filename: Lab3Task1.ino
// Author: Eric Shi, Javed Mohideen
// Date: 5/4/2026
// Description: This displays user input in the serial monitor on an LCD screen

// ========================== INCLUDES ==========================
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ========================== MACROS ==========================
LiquidCrystal_I2C lcd(0x27, 16, 2); // Initialize the LCD
#define LCD_ADDR 0x27  // I2C address of the LCD
#define BACKLIGHT 0x08 // Bit 3: backlight ON
#define ENABLE 0x04  // Bit 2: enable pulse
#define RS_CMD 0x00 // Bit 0 = 0: sending a command
#define RS_DATA 0x01 // Bit 0 = 1: sending character data

// Sends the upper 4 bits of 'nibble' to the LCD along with control bits.
// The enable bit is toggled HIGH then LOW so the LCD latches the data.
// Claude - 1 0 0 
void sendNibble(uint8_t nibble, uint8_t controlBits) {
  // Combine the upper 4 bits of nibble with control bits so backlight always stays on
  uint8_t data = (nibble & 0xF0) | controlBits | BACKLIGHT;

  // Pulse enable HIGH: tell the LCD data is ready
  Wire.beginTransmission(LCD_ADDR);
  Wire.write(data | ENABLE);   // EN = 1
  Wire.endTransmission();

  delayMicroseconds(1);

  // Pulse enable LOW: tell the LCD to latch/process it
  Wire.beginTransmission(LCD_ADDR);
  Wire.write(data & ~ENABLE);  // EN = 0
  Wire.endTransmission();

  delayMicroseconds(50); 
}

// Sends a full 8-bit value (command or data) as TWO 4-bit nibbles.
// The HIGH nibble is sent first, then the LOW nibble (per HD44780 4-bit mode).
// controlBits = RS_CMD (0x00) for commands, RS_DATA (0x01) for characters.
// Claude - 0 0 0 
void sendByte(uint8_t value, uint8_t controlBits) {
  sendNibble(value & 0xF0, controlBits);  // High nibble first
  sendNibble((value << 4) & 0xF0, controlBits);  // Low nibble second
}

// Wrappers for code clarity
// Claude - 0 0 0
void lcdCommand(uint8_t cmd) {
  sendByte(cmd, RS_CMD);  
}

//Claude - 0 0 0
void lcdChar(char c) { 
  sendByte(c, RS_DATA); 
}

// 0x80 = first line start; 0x80|0x40 = second line start
// Claude 0 1 1
void lcdSetCursor(uint8_t row, uint8_t col) {
  uint8_t lineOffsets[] = {0x00, 0x40}; // Row 0 and row 1 base addresses
  lcdCommand(0x80 | (lineOffsets[row] + col)); //send command to LCD
}

// Claude 0 0 0
void clear(){
  lcdCommand(0x01); //clear the LCD screen
}

// Claude 0 0 0
void lcdprint(String text){
  for(int i = 0; i < (int)text.length(); i++){
    if(i == 16){
      lcdSetCursor(1, 0); //move to beginning of second line
    }
    if(i < 32){
      lcdChar(text[i]); //cap the amount of text to 32 characters
    }
  }
}

// Claude 0 0 0
void setup() {
  Serial.begin(115200);
  Wire.begin(8, 9); //SDA = 8, SCL = 9
  lcd.init();
  delay(2);
}

// Claude 0 1 0
void loop() {
  // Wait until the user sends something via Serial Monitor
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');  // Read until Enter key
    input.trim(); // Strip \r and whitespace

    // Clear the display before writing new content (command 0x01)
    clear();
    delay(2);          

    // Move cursor to start of line 1 (command 0x80)
    lcdSetCursor(0, 0);

    // Print the input
    lcdprint(input);

    Serial.print("Displayed: ");
    Serial.println(input);
  }
}
