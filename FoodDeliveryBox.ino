/*
Team:         25 - Robot
Date:         April 7th, 2026
Description:  The arduino is connected to two TMP36 temperature sensors, an LCD, a servo motor, and a keypad.
              The user enters a 4-digit pin onto the keypad, which shows up on the LCD, and when the correct pin is entered,
              the servo motor will turn 90º which serves as an unlocking mechanism and the LCD will display the two
              temperatures from the temperature sensors.
*/

#include <Wire.h>               // Wire library
#include <LiquidCrystal_I2C.h>  // LiquidCrystal LCD library
#include <Keypad.h>             // Keypad library
#include <Servo.h>              // Servo motor library

Servo lock;                     // Initialize the servo motor
int pos = 0;                    // Set initial position to 0

LiquidCrystal_I2C lcd(0x3F, 16, 2); // Initialize the LCD

const byte ROWS = 4;            // Initialize keypad rows
const byte COLS = 4;            // Initialize keypad columns

char keys[ROWS][COLS] = {       // Initialize 2D array for
  {'1','2','3','A'},            // keypad characters
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

byte rowPins[ROWS] = {9, 8, 7, 6};  // Initialize which Arduino pins the rows are connected to
byte colPins[COLS] = {5, 4, 3, 2};  // Initialize which Arduino pins the columns are connected to

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS); // Initialize the keypad with mapped keys

const int hotTempPin = A0;    // Initialize pin for hot side temp sensor
const int coldTempPin = A1;   // Initialize pin for cold side temp sensor
String enteredCode = "";      // Initilize string for entered code from keypad
String correctCode = "1234";  // Initialize correct code
bool authenticated = false;   // Initialize boolean to check for correct code

float readHotTemperatureC() {                   // Reads the temperature from the hot side temp sensor
  int sensorValue = analogRead(hotTempPin);     // Take in value from pin
  float voltage = sensorValue * (5.0 / 1023.0); // Map values
  float temperatureC = (voltage - 0.5) * 100.0; // Convert to temperature in Celsius
  return temperatureC;                          // Return temperature value
}

float readColdTemperatureC() {                  // Reads the temperature from the cold side temp sensor
  int sensorValue = analogRead(coldTempPin);    // Take in value from pin
  float voltage = sensorValue * (5.0 / 1023.0); // Map values
  float temperatureC = (voltage - 0.5) * 100.0; // Convert to temperature in Celsius
  return temperatureC;                          // Return temperature value
}

void showHelloScreen() {          // Display starting screen on LCD
  lcd.clear();                    // Clear LCD
  lcd.setCursor(0, 0);            // Set cursor to top line
  lcd.print("Hello! Clear: *");   // Display top line
  lcd.setCursor(7, 1);            // Move cursor to bottom line
  lcd.print("Enter: #");          // Display bottom line
  delay(5000);                    // Give reader time to read message
}

void showEnterCodeScreen() {      // Display screen for reader to enter code
  lcd.clear();                    // Clear LCD
  lcd.setCursor(0, 0);            // Set cursor to top line
  lcd.print("Enter code:");       // Display enter code
  lcd.setCursor(0, 1);            // Display entered code on second line
  enteredCode = "";               // String for entered code
}

void showAccessGranted() {        // Display access granted screen on LCD
  lcd.clear();                    // Clear LCD
  lcd.setCursor(0, 0);            // Set cursor to top line
  lcd.print("Access granted.");   // Display access granted message
  open();                         // Unlock box via Servo
  delay(1500);                    // Delay
}

void showAccessDenied() {         // Display access denied screen on LCD
  lcd.clear();                    // Clear LCD
  lcd.setCursor(0, 0);            // Set cursor to top line
  lcd.print("Wrong code.");       // Display access denied message
  delay(1500);                    // Delay
  showEnterCodeScreen();          // Display enter code screen
}

void showTemperature() {                    // Display temperature on LCD
  float hotTempC = readHotTemperatureC();   // Acquire temperature from hot temp sensor
  float coldTempC = readColdTemperatureC(); // Acquire temperature from cold temp sensor
  
  lcd.setCursor(0, 0);            // Set cursor to top line
  lcd.print("Hot Temp: ");        // Display hot temp label
  
  lcd.setCursor(0, 1);            // Set cursor to bottom line
  lcd.print("Cold Temp: ");       // Display cold temp label
  
  lcd.setCursor(10, 0);           // Set cursor to top line after hot temp label
  lcd.print(hotTempC, 1);         // Display temperature value rounded to 1 decimal
  lcd.print("C");                 // Add Celsius sign
  
  lcd.setCursor(11, 1);           // Set cursor to bottom line after cold temp label
  lcd.print(coldTempC, 1);        // Display temperature value rounded to 1 decimal
  lcd.print("C");                 // Add Celsius sign
  
  delay(1000);                    // Delay
}

void open() {                     // Open locking mechanism
  lock.write(0);                  // Turn Servo to 0º
}

void close() {                    // Close locking mechanism
  lock.write(90);                 // Turn Servo to 90º
}

void setup() {                    // Initial setup
  lock.attach(10);                // Attach Servo to pin 10
  lcd.init();                     // Initialize LCD
  lcd.backlight();                // Turn on LCD backlight
  showHelloScreen();              // Display hello screen on LCD
  showEnterCodeScreen();          // Display enter code screen on LCD
}

void loop() {                                             // Loop program
  if (!authenticated) {                                   // Before correct code is entered,
    char key = keypad.getKey();                           // Get key from keypad

    if (key) {
      if (key >= '0' && key <= '9') {                     // If entered key is between 0 and 9
        if (enteredCode.length() < 4) {                   // and less than 4 numbers,
          enteredCode += key;                             // add entered key into code string
          lcd.setCursor(enteredCode.length() - 1, 1);     // Move cursor forward on bottom row
          lcd.print(key);                                 // Display entered key on LCD
        }
      }

      if (key == '*') {                                   // Clear numbers from display key
        enteredCode = "";                                 // Reset code string
        lcd.setCursor(0, 1);                              // Set cursor to beginning of bottom row
        lcd.print("                ");                    // Clear bottom row
        lcd.setCursor(0, 1);                              // Set cursor to beginning of bottom row again
      }

      if (key == '#') {                                   // Enter key
        if (enteredCode == correctCode) {                 // If entered code is correct,
          authenticated = true;                           // change boolean authenticated to true
          showAccessGranted();                            // Display access granted screen
        } else {                                          // If entered code is incorrect,
          showAccessDenied();                             // Display access denied screen
        }
      }
    }
  }
  
  else {                                                  // After entered code is correct,
    showTemperature();                                    // Display temperatures from both temp sensors
    if (keypad.getKey() == 'A') {                         // If A is pressed on keypad, reset
      enteredCode == "";                                  // Reset code string
      authenticated = false;                              // Change authenticated boolean to false
      close();                                            // Close servo lock
      showHelloScreen();                                  // Display hello screen on LCD
      showEnterCodeScreen();                              // Display enter code screen on LCD
    }
  }
}