#include <Wire.h>              // Include the Wire library for I2C communication (MPU-6050 sensor and I2C LCD)
#include <LiquidCrystal_I2C.h> // Include the LiquidCrystal_I2C library to control the I2C LCD display

const int BUZZER_PIN = 8;    // Define digital pin 8 for the alarm buzzer
const int GREEN_LED_PIN = 9; // Define digital pin 9 for the green LED (safe status)
const int RED_LED_PIN = 10;  // Define digital pin 10 for the red LED (warning/earthquake status)

LiquidCrystal_I2C lcd(0x27, 16, 2); // Create an LCD object at I2C address 0x27 with 16 columns and 2 rows

void setup()            // Setup function that runs once when the Arduino powers on or resets
{                       // Start of setup()
    Serial.begin(9600); // Start serial communication at 9600 baud for debugging
    Wire.begin();       // Initialize the I2C bus as a master device

    pinMode(GREEN_LED_PIN, OUTPUT); // Set the green LED pin as an output
    pinMode(RED_LED_PIN, OUTPUT);   // Set the red LED pin as an output
    pinMode(BUZZER_PIN, OUTPUT);    // Set the buzzer pin as an output

    lcd.init();                // Initialize the LCD hardware
    lcd.backlight();           // Turn on the LCD backlight
    lcd.setCursor(0, 0);       // Move the LCD cursor to column 0, row 0 (top-left)
    lcd.print("System Ready"); // Display "System Ready" on the LCD
    delay(1000);               // Wait 1000 ms (1 second) so the startup message is visible
    lcd.clear();               // Clear the LCD screen before entering the main loop
} // End of setup()

void loop()                                                     // Main loop function that runs repeatedly forever
{                                                               // Start of loop()
    Wire.beginTransmission(0x68);                               // Start I2C transmission to the MPU-6050 accelerometer at address 0x68
    Wire.write(0x3B);                                           // Select register 0x3B (ACCEL_XOUT_H), the first accelerometer data register
    Wire.endTransmission(false);                                // Send the register address and keep the I2C connection active (repeated start)
    Wire.requestFrom((uint8_t)0x68, (uint8_t)6, (uint8_t)true); // Request 6 bytes (X, Y, Z high/low bytes) and release the I2C bus

    if (Wire.available() >= 6)                           // Check that at least 6 bytes of accelerometer data were received
    {                                                    // Start of data-processing block
        int16_t rawX = (Wire.read() << 8) | Wire.read(); // Combine high and low bytes into a 16-bit signed raw X-axis value
        int16_t rawY = (Wire.read() << 8) | Wire.read(); // Combine high and low bytes into a 16-bit signed raw Y-axis value
        int16_t rawZ = (Wire.read() << 8) | Wire.read(); // Combine high and low bytes into a 16-bit signed raw Z-axis value

        float ax = rawX / 16384.0; // Convert raw X reading to g-force (16384 LSB/g for +/-2g sensitivity)
        float ay = rawY / 16384.0; // Convert raw Y reading to g-force (16384 LSB/g for +/-2g sensitivity)
        float az = rawZ / 16384.0; // Convert raw Z reading to g-force (16384 LSB/g for +/-2g sensitivity)

        float vibration = sqrt(ax * ax + ay * ay + az * az) - 1.0; // Compute total 3D acceleration magnitude and subtract 1.0 g (gravity)
        vibration = abs(vibration);                                // Take the absolute value so vibration intensity is always positive

        lcd.setCursor(0, 0);     // Move the LCD cursor to column 0, row 0 (first line)
        lcd.print("Vib: ");      // Print the vibration label on the first line
        lcd.print(vibration, 3); // Print the vibration value rounded to 3 decimal places
        lcd.print(" g   ");      // Print the unit "g" with trailing spaces to clear old characters

        lcd.setCursor(0, 1);                  // Move the LCD cursor to column 0, row 1 (second line)
        if (vibration > 0.28)                 // Check if vibration exceeds 0.28 g (earthquake threshold)
        {                                     // Start of earthquake alert block
            lcd.print("!! EARTHQUAKE !!");    // Display the earthquake alert message on the second line
            digitalWrite(GREEN_LED_PIN, LOW); // Turn off the green LED
            digitalWrite(RED_LED_PIN, HIGH);  // Turn on the red LED
            digitalWrite(BUZZER_PIN, HIGH);   // Turn on the buzzer alarm
            delay(500);                       // Hold the alarm state for 500 ms (0.5 seconds)
        } // End of earthquake alert block
        else if (vibration > 0.10)            // Otherwise, check if vibration exceeds 0.10 g (tremor threshold)
        {                                     // Start of tremor warning block
            lcd.print("   TREMOR...    ");    // Display the tremor warning message on the second line
            digitalWrite(GREEN_LED_PIN, LOW); // Turn off the green LED
            digitalWrite(RED_LED_PIN, HIGH);  // Turn on the red LED
            digitalWrite(BUZZER_PIN, HIGH);   // Turn on the buzzer for a warning beep
            delay(500);                       // Keep the buzzer sounding for 500 ms (0.5 seconds)
            digitalWrite(BUZZER_PIN, LOW);    // Turn off the buzzer after the beep
        } // End of tremor warning block
        else                                   // Otherwise, vibration is 0.10 g or less (safe level)
        {                                      // Start of safe status block
            lcd.print("     SAFE       ");     // Display "SAFE" on the second line
            digitalWrite(GREEN_LED_PIN, HIGH); // Turn on the green LED to indicate safe status
            digitalWrite(RED_LED_PIN, LOW);    // Turn off the red LED
            digitalWrite(BUZZER_PIN, LOW);     // Ensure the buzzer is off
        } // End of safe status block
    } // End of data-processing block
    delay(100); // Wait 100 ms before taking the next accelerometer reading
} // End of loop()