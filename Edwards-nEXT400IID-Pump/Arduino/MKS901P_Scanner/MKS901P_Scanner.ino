#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// OLED display dimensions and I2C address
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 128
#define OLED_ADDR 0x3C  // Typical address for SSD1306
#define OLED_RESET -1

// Create display instance
Adafruit_SH1107 display = Adafruit_SH1107(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET, 1000000, 100000);

const unsigned long TRANS_BAUD = 9600;  // MKS901P default baud rate

void setup() {
  // Initialize hardware serial for communication with the MKS901P.
  // Note: On the Wemos D1 Mini, these are the TX/RX pins.
  Serial.begin(TRANS_BAUD);
  delay(1000); // Allow time for serial port to settle

  // Initialize the OLED display.
  if (!display.begin(OLED_ADDR, true)) {
    // If display initialization fails, hang here.
    while (true);
  }
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setRotation(0);
  display.setCursor(0, 0);
  display.println("MKS901P\nArduino\nPressure\nMonitor\nBrimmer");
  display.display();
  delay(2000);
  display.clearDisplay();
}

void loop() {
  // Send the pressure query command to the transducer.
  // According to the manual, the command is: @253PR1?;FF
  String cmd = "@253PR4?;FF\n";
  Serial.print(cmd);

  // Wait for a response (timeout after 1 second)
  String response = "";
  unsigned long startTime = millis();
  while (Serial.available() == 0 && millis() - startTime < 1000) {
    // waiting for response
  }
  while (Serial.available()) {
    char c = Serial.read();
    response += c;
  }
  
   //For debugging (optional): Uncomment the next two lines to print the response
   //Serial.print("Response: ");
   //Serial.println(response);
  
  // Parse the response.
  // Expected format: "@253ACK1.23E-4;FF"
  float pressure = 0.0;
  int ackIndex = response.indexOf("ACK");
  int endIndex = response.indexOf(";FF");
  if (ackIndex != -1 && endIndex != -1 && endIndex > ackIndex) {
    String valueStr = response.substring(ackIndex + 3, endIndex);
    pressure = valueStr.toFloat();
    // Format the pressure reading in scientific notation.
    char buffer[16];
    sprintf(buffer, "%1.5e", pressure);
  
    // Display the formatted pressure on the OLED.
    display.clearDisplay();
    display.setRotation(0);
    display.setTextSize(3);
    display.setCursor(0, 0);
    display.println(buffer);
    display.println("Torr");
    display.display();
  


  } else {
    
    // Display the formatted pressure on the OLED.
    display.clearDisplay();
    display.setTextSize(2);
    display.setCursor(0, 0);
    display.print(response);
    display.println(" Torr");
    display.display();
  }



// Wait before sending the next query.
delay(200);
  
}
