#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 128
#define OLED_ADDR 0x3C
#define OLED_RESET -1

Adafruit_SH1107 display = Adafruit_SH1107(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET, 1000000, 100000);

#define PUMP_BAUD 9600
#define LED_READY D8
#define LED_SPINDOWN D5
#define BTN_START D7
#define BTN_STOP D6

volatile bool startRequested = false;
volatile bool stopRequested = false;
unsigned long lastDebounceStart = 0;
unsigned long lastDebounceStop = 0;
const unsigned long debounceDelay = 200;

unsigned long lastBlink = 0;
bool ledState = false;

// Serial polling state machine
enum QueryState { QUERY_SPEED, QUERY_POWER };
QueryState currentQuery = QUERY_SPEED;
unsigned long lastQueryTime = 0;
const unsigned long queryInterval = 250;
String responseBuffer = "";

int speedHz = 0;
float volts = 0, amps = 0, watts = 0;

// ---------- Interrupts ----------
bool spinUp = false;
bool spinDown = false;

void IRAM_ATTR onStartPressed() {
  if ((millis() - lastDebounceStart) > debounceDelay) {
    startRequested = true;
    lastDebounceStart = millis();
  }
}

void IRAM_ATTR onStopPressed() {
  if ((millis() - lastDebounceStop) > debounceDelay) {
    stopRequested = true;
    lastDebounceStop = millis();
  }
}

// ---------- Display ----------
const char* statusMsg = "IDLE";

void updateScreen(int percent, float volts, float watts, const char* msg) {
  display.clearDisplay();
  int barX = 5, barY = 5, barWidth = SCREEN_WIDTH - 10, barHeight = 12;
  display.drawRect(barX, barY, barWidth, barHeight, SH110X_WHITE);
  int fillWidth = map(percent, 0, 100, 0, barWidth - 2);
  display.fillRect(barX + 1, barY + 1, fillWidth, barHeight - 2, SH110X_WHITE);
  display.setTextSize(2);
  display.setCursor(10, 22);
  display.printf("%3d%%", percent);
  display.setCursor(0, 45);
  display.printf("%.0f W", watts);
  display.setCursor(70, 45);
  display.printf("%.0f V", volts);
  
  display.setCursor(0,100);
  display.setTextSize(2);
  display.printf(msg);

  display.display();
}

void showCommandMessage(const char* msg) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(10, 60);
  display.print(msg);
  display.display();
}

// ---------- Serial Helpers ----------
void sendQuery(String cmd) {
  Serial.flush();
  while (Serial.available()) Serial.read();
  Serial.print(cmd + "\r");
  responseBuffer = "";
}

bool collectResponse(unsigned long timeout = 250) {
  static unsigned long startTime = millis();
  while (Serial.available()) {
    char c = Serial.read();
    responseBuffer += c;
  }
  return (millis() - startTime > timeout);
}

int parseSpeed(String res) {
  int idx = res.indexOf("V852");
  if (idx >= 0) {
    int space = res.indexOf(' ', idx);
    int semi = res.indexOf(';', space);
    if (space > 0 && semi > space) {
      return res.substring(space + 1, semi).toInt();
    }
  }
  return -1;
}

void parseLinkVoltage(String res, float &volts, float &amps, float &watts) {
  int idx = res.indexOf("V860");
  if (idx >= 0) {
    int space = res.indexOf(' ', idx);
    if (space > 0) {
      String data = res.substring(space + 1);
      int p1 = data.indexOf(';');
      int p2 = data.indexOf(';', p1 + 1);
      if (p1 > 0 && p2 > p1) {
        volts = data.substring(0, p1).toInt() / 10.0;
        amps  = data.substring(p1 + 1, p2).toInt() / 10.0;
        watts = data.substring(p2 + 1).toInt() / 10.0;
      }
    }
  }
}

// ---------- Setup ---------------------------------------------------------------------------------------------------------------------------------
void setup() {
  Serial.begin(PUMP_BAUD);
  delay(1000);

  pinMode(LED_READY, OUTPUT);
  pinMode(LED_SPINDOWN, OUTPUT);
  pinMode(BTN_START, INPUT_PULLUP);
  pinMode(BTN_STOP, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BTN_START), onStartPressed, FALLING);
  attachInterrupt(digitalPinToInterrupt(BTN_STOP), onStopPressed, FALLING);

  if (!display.begin(OLED_ADDR, true)) while (true);
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 0);
  display.println("Edwards \nnEXT400");
  display.println("Controller");
  display.println("Brimmer");
  display.display();
  delay(1000);

}

// ---------- Main Loop -----------------------------------------------------------------------------------------------------------------------------------
void loop() {
  unsigned long now = millis();

  // Handle serial query state machine
  if (now - lastQueryTime >= queryInterval) {
    lastQueryTime = now;

    if (currentQuery == QUERY_SPEED) {
      sendQuery("?V852");
      currentQuery = QUERY_POWER;
    } else if (currentQuery == QUERY_POWER) {
      sendQuery("?V860");
      currentQuery = QUERY_SPEED;
    }
  }

  // Process serial responses
  if (collectResponse()) {
    if (responseBuffer.indexOf("V852") != -1) {
      speedHz = parseSpeed(responseBuffer);
    } else if (responseBuffer.indexOf("V860") != -1) {
      parseLinkVoltage(responseBuffer, volts, amps, watts);
    }
    responseBuffer = "";
  }

  // Display and LED logic
  int percentSpeed = (int)(speedHz * 100.0 / 1000.0);
  updateScreen(percentSpeed, volts, watts, statusMsg);

  if (percentSpeed == 0 && !spinUp) {
    if (now - lastBlink >= 500) {
      ledState = !ledState;
      digitalWrite(LED_READY, ledState);
      lastBlink = now;
      statusMsg = "IDLE";
    }
    digitalWrite(LED_SPINDOWN, LOW);
  } 
  else if (percentSpeed == 0 && spinUp) {
    if (now - lastBlink >= 250) {
      ledState = !ledState;
      digitalWrite(LED_READY, ledState);
      digitalWrite(LED_SPINDOWN, LOW);
      lastBlink = now;
    }
    statusMsg = "SPIN UP";
  } 
  else if (percentSpeed < 95 && spinUp) {
    if (now - lastBlink >= 250) {
      ledState = !ledState;
      digitalWrite(LED_READY, ledState);
      digitalWrite(LED_SPINDOWN, LOW);
      lastBlink = now;
    }
    statusMsg = "SPIN UP";
  } 
  else if (percentSpeed < 95 && spinDown) {
    if (now - lastBlink >= 250) {
      ledState = !ledState;
      digitalWrite(LED_SPINDOWN, ledState);
      digitalWrite(LED_READY, LOW);
      lastBlink = now;
    }
    statusMsg = "SPIN DOWN";
  } 
  else if (percentSpeed >= 95 && !spinDown) {
    digitalWrite(LED_READY, HIGH);
    digitalWrite(LED_SPINDOWN, LOW);
    statusMsg = "PUMPING";
  }
  else if (percentSpeed >= 95 && spinDown) {
    digitalWrite(LED_READY, HIGH);
    digitalWrite(LED_SPINDOWN, LOW);
    statusMsg = "SPIN DOWN";
  }

  // Handle button commands
  if (startRequested) {
    sendQuery("!C852 1");
    showCommandMessage("Spin-Up Command Sent");
    startRequested = false;
    spinUp = true;
    spinDown = false;
  }

  if (stopRequested) {
    sendQuery("!C852 0");
    showCommandMessage("Spin-Down Command Sent");
    stopRequested = false;
    spinUp = false;
    spinDown = true;
  }
}
