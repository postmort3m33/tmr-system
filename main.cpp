// BME Stuff
//
// Soft Reset
// write8(BME280_REGISTER_SOFTRESET, 0xB6);

// Includes
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

/////////////
// Defines //
/////////////

// BME Stuff
#define SEALEVELPRESSURE_HPA (1017.60)

// ST7735 Stuff
#define SCR_W 160
#define SCR_H 128

// Init Objects
TFT_eSPI    tft;
TFT_eSprite canvas(&tft);
Adafruit_BME280 bme1; // I2C
Adafruit_BME280 bme2; // I2C
Adafruit_BME280 bme3; // I2C

// Variables
unsigned long delayTime; // Sensor Reading Delay Time
float tempF;

// Setup Function
void setup() {
    // Baud Rate of Sensor and Screen Refresh
    // Must match same rate in platformio.ini
    Serial.begin(9600);

    // Init ST7335 Screen
    tft.init();
    tft.setRotation(1);
    tft.fillScreen(TFT_BLACK);

    // Create Background Screen Sprite
    canvas.createSprite(SCR_W, SCR_H);
    canvas.setSwapBytes(true);
    canvas.fillSprite(TFT_BLACK);
    canvas.setTextColor(TFT_GREEN, TFT_BLACK);
    canvas.setTextSize(1);

    //////////////
    // BME Init //
    //////////////

    // Wait for Serial Connection to start..
    while(!Serial);
    
    // Begin reading from bme on Wire
    unsigned statusS1;
    unsigned statusS2;
    unsigned statusS3;
    statusS1 = bme1.begin(0x76);
    statusS2 = bme2.begin(0x77);

    // Setup Wire 2 (Using a second I2C without a multiplexer)
    Wire1.begin(32, 33);
    statusS3 = bme3.begin(0x76, &Wire1);
    
    // Set Delay Time
    delayTime = 1000;

    // Space After Setup
    Serial.println();
}

///////////////
// Main Loop //
///////////////
//
//////////////////////
// Sensor Variables //
//////////////////////

// Sensor Tolerance
boolean s1InTolerance = false;
boolean s2InTolerance = false;
boolean s3InTolerance = false;

// Temperature
float tempTolerance = 3.00;
float tempF1;
float tempF2;
float tempF3;
float finalTempF;

// State Variables - Unsigned Long would last 136 years at once per second
unsigned long totalReadings = 0;
unsigned long totalS1Readings = 0;
unsigned long totalS2Readings = 0;
unsigned long totalS3Readings = 0;
unsigned long s1StateCounter = 0;
unsigned long s2StateCounter = 0;
unsigned long s3StateCounter = 0;
unsigned long s1DropoutCount = 0;
unsigned long s2DropoutCount = 0;
unsigned long s3DropoutCount = 0;
float dropoutDecayRate = 0.9;

// Status Codes
uint8_t statusCode1;
uint8_t prevStatusCode1;
uint8_t statusCode2;
uint8_t prevStatusCode2;
uint8_t statusCode3;
uint8_t prevStatusCode3;

// The Loop
void loop() { 

    // Display Delay
    delay(delayTime);

    ////////////////////////////
    // Are the sensors alive? //
    ////////////////////////////
    // Status Code 0 = Alive
    // Status Code 2 = Unplugged/No Signal/Dropout

    // Sensor 1
    Wire.beginTransmission(0x76);
    statusCode1 = Wire.endTransmission();

    // Sensor 2
    Wire.beginTransmission(0x77);
    statusCode2 = Wire.endTransmission();

    // Sensor 3
    Wire1.beginTransmission(0x76);
    statusCode3 = Wire1.endTransmission();

    // Reset Screen
    canvas.fillSprite(TFT_BLACK);
    
    /////////////////////
    // Sensor 1 (bme1) //
    /////////////////////

    // Divider
    canvas.setTextColor(TFT_GREEN);
    canvas.setCursor(0,0);
    canvas.println("---- Sensor Readings -----");
    canvas.setTextColor(TFT_WHITE);

    // If sensor is not alive..
    if (statusCode1 == 2) {

        // Did this just drop out?
        if (statusCode1 != prevStatusCode1) {

            // Add to Dropout Count
            s1DropoutCount += 1;
        }

        // Set Previus Code Now
        prevStatusCode1 = statusCode1;

        // Print Info
        canvas.setCursor(0,10);
        canvas.setTextColor(TFT_RED);
        canvas.println("No Response from Sensor 1!");
        canvas.setTextColor(TFT_WHITE);

        // Reset total Readings
        totalS1Readings = 1;
        s1StateCounter = 1;

    } else {

        // Set Previus Code Now
        prevStatusCode1 = statusCode1;

        // Print Temperature
        canvas.setCursor(0, 10);
        canvas.print("S1: Temperature = ");
        tempF1 = (bme1.readTemperature() * 9/5) + 32;
        canvas.print(tempF1);
        canvas.println("F");

        // Add to Total State Readings
        totalS1Readings += 1;

    }

    /////////////////////
    // Sensor 2 (bme2) //
    /////////////////////

    // Is sensor 2 alive??
    if (statusCode2 == 2) {

        // Did this just drop out?
        if (statusCode2 != prevStatusCode2) {

            // Add to Dropout Count
            s2DropoutCount += 1;
        }

        // Set Previus Code Now
        prevStatusCode2 = statusCode2;

        // Print Info
        canvas.setCursor(0,20);
        canvas.setTextColor(TFT_RED);
        canvas.println("No Response from Sensor!");
        canvas.setTextColor(TFT_WHITE);


        // Reset total Readings
        totalS2Readings = 1;
        s2StateCounter = 1;


    } else {

        // Set Previus Code Now
        prevStatusCode2 = statusCode2;

        // Print Temperature
        canvas.setCursor(0,20);
        canvas.print("S2: Temperature = ");
        tempF2 = (bme2.readTemperature() * 9/5) + 32;
        canvas.print(tempF2);
        canvas.println("F");

        // Add to Total State Readings
        totalS2Readings += 1;

    }

    /////////////////////
    // Sensor 3 (bme3) //
    /////////////////////

    // Is the sensor alive?
    if (statusCode3 == 2) {

        // Did this just drop out?
        if (statusCode3 != prevStatusCode3) {

            // Add to Dropout Count
            s3DropoutCount += 1;
        }
        
        // Set Previus Code Now
        prevStatusCode3 = statusCode3;

        // Print Info
        canvas.setCursor(0,30);
        canvas.setTextColor(TFT_RED);
        canvas.println("No Response from Sensor!");
        canvas.setTextColor(TFT_WHITE);

        // Reset total Readings
        totalS3Readings = 1;
        s3StateCounter = 1;

    } else {

        // Set Previus Code Now
        prevStatusCode3 = statusCode3;

        // Print Temperature
        canvas.setCursor(0,30);
        canvas.print("S3: Temperature = ");
        tempF3 = (bme3.readTemperature() * 9/5) + 32;
        canvas.print(tempF3);
        canvas.println("F");

        // Add to Total State Readings
        totalS3Readings += 1;
    }

    /////////////////////////////
    // Do Majority Polling Now //
    /////////////////////////////

    // Divider
    canvas.setTextColor(TFT_GREEN);
    canvas.setCursor(0,40);
    canvas.println("----- Sensor Health ------");
    canvas.setTextColor(TFT_WHITE);

    // Reset Variables every loop
    s1InTolerance = false;
    s2InTolerance = false;
    s3InTolerance = false; 
    finalTempF = 0.0;

    // Difference Variables
    float s1s2TempDiff = 1000;
    float s2s3TempDiff = 1000;
    float s1s3TempDiff = 1000;

    // Temperature Differences
    //
    if (statusCode1 == 0 && statusCode2 == 0) {
        s1s2TempDiff = fabs(tempF1 - tempF2); // Ex: 200F
    }
    if (statusCode2 == 0 && statusCode3 == 0) {
        s2s3TempDiff = fabs(tempF2 - tempF3); // Ex: 0F
    }
    if (statusCode1 == 0 && statusCode3 == 0) {
        s1s3TempDiff = fabs(tempF1 - tempF3); // Ex: 200F 
    }
    
    // Set Booleans for which sensors are in tolerance..
    if (s1s2TempDiff < tempTolerance) {
        s1InTolerance = true;
        s2InTolerance = true;
    }
    if (s2s3TempDiff < tempTolerance) {
        s2InTolerance = true;
        s3InTolerance = true;
    }
    if (s1s3TempDiff < tempTolerance) {
        s1InTolerance = true;
        s3InTolerance = true;
    }

    // Temp Counter
    int counter = 0;

    // Now Add up the Tempratures
    if (s1InTolerance == true) { finalTempF += tempF1; counter += 1; s1StateCounter += 1; }
    if (s2InTolerance == true) { finalTempF += tempF2; counter += 1; s2StateCounter += 1; }
    if (s3InTolerance == true) { finalTempF += tempF3; counter += 1; s3StateCounter += 1; }

    // Did all disagree
    if (counter == 0) {

        // No temprature
        //

    } else {

        // Now divide for final average
        finalTempF = finalTempF / counter;
    }

    /////////////////////////
    // Sensor State Status //
    /////////////////////////

    // Add totla Reading Everytime
    totalReadings += 1;

    // Show Sensor Healths
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(0, 50);
    canvas.print("S1: ");
    canvas.print((((float)s1StateCounter / (float)totalS1Readings) * 100.0) * (pow(dropoutDecayRate, s1DropoutCount)));
    canvas.print("%");
    canvas.print("  Drops: ");
    canvas.println(s1DropoutCount);
    canvas.setCursor(0, 60);
    canvas.print("S2: ");
    canvas.print((((float)s2StateCounter / (float)totalS2Readings) * 100.0) * (pow(dropoutDecayRate, s2DropoutCount)));
    canvas.print("%");
    canvas.print("  Drops: ");
    canvas.println(s2DropoutCount);
    canvas.setCursor(0, 70);
    canvas.print("S3: ");
    canvas.print((((float)s3StateCounter / (float)totalS3Readings) * 100.0) * (pow(dropoutDecayRate, s3DropoutCount)));
    canvas.print("%");
    canvas.print("  Drops: ");
    canvas.println(s3DropoutCount);

    // Show Majority Polling
    canvas.setTextColor(TFT_GREEN);
    canvas.setCursor(0,80);
    canvas.println("---- Majority Polling ----");
    canvas.setTextColor(TFT_WHITE);

    // Sensor 1
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(0, 90);
    canvas.print("S1 Reading: ");
    if (s1InTolerance == true) {
        canvas.setTextColor(TFT_GREEN);
        canvas.println("True");
        canvas.setTextColor(TFT_WHITE);
    } else {
        canvas.setTextColor(TFT_RED);
        canvas.println("False");
        canvas.setTextColor(TFT_WHITE);
    }

    // Sensor 2
    canvas.setCursor(0, 100);
    canvas.print("S2 Reading: ");
    if (s2InTolerance == true) {
        canvas.setTextColor(TFT_GREEN);
        canvas.println("True");
        canvas.setTextColor(TFT_WHITE);
    } else {
        canvas.setTextColor(TFT_RED);
        canvas.println("False");
        canvas.setTextColor(TFT_WHITE);
    }

    // Sensor 3
    canvas.setCursor(0, 110);
    canvas.print("S3 Reading: ");
    if (s3InTolerance == true) {
        canvas.setTextColor(TFT_GREEN);
        canvas.println("True");
        canvas.setTextColor(TFT_WHITE);
    } else {
        canvas.setTextColor(TFT_RED);
        canvas.println("False");
        canvas.setTextColor(TFT_WHITE);
    }

    // Show final Temperature
    canvas.setTextColor(TFT_ORANGE);
    canvas.setCursor(10,120);
    canvas.print("  Temperature: ");
    canvas.print(finalTempF);
    canvas.print("F");

    // Push the Sprite to the ST7735
    canvas.pushSprite(0, 0);
}


