/** LED Longboard Project
    Aaron Brimmer.10
    4/19/2022
    Version V1.0
*/
#define Version "V1.0"

//// LIBRARIES
#include <FastLED.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Fonts/FreeMonoBold24pt7b.h>

//// PINS
#define UNUSED D0
#define OLED_SCL D1
#define OLED_SDA D2
#define BUTTON_PIN D3
#define UNUSED_TWO D4
#define ENCODER_F D5
#define ENCODER_B D6
#define LED_PIN D7
#define LED_PIN_TWO D8
#define POT_PIN A0

//// LEDS
#define NUM_LEDS    100
#define LED_TYPE    WS2812B
#define COLOR_ORDER GRB
CRGB leds[NUM_LEDS];
CRGBPalette16 currentPalette;
TBlendType    currentBlending;
extern CRGBPalette16 myRedWhiteBluePalette;
extern const TProgmemPalette16 myRedWhiteBluePalette_p PROGMEM;
int BRIGHTNESS = 64;
int LEDMode = 1;
int lastBrightness;
String LEDModeTitle;

//// ENCODER
#define diameter 82.5 // mm
#define mmtoin 1/25.4 // in/mm 
#define num_magnets 8
#define mps_to_mph 2.23694 // mph/mps
#define dist_between_LEDS 0.0069 // m
float groundSpeed; // Speed in m/s
float previousGroundSpeed;

//// OLED
#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels
#define OLED_RESET     -1 // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C ///< See datasheet for Address; 0x3D for 128x64, 0x3C for 128x32
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
boolean brightnessChanged = false;
boolean modeChanged = false;
boolean screenUpdateRequired = true;
#define BRIGHTNESS_SCREEN_DELAY 1000
#define MODE_SCREEN_DELAY 2000
#define SPEED_SCREEN_DELAY 250

//// TIME KEEPING
long lastLEDUpdate;
long lastBrightnessUpdate;
long lastModeUpdate;
long lastTachFTime = 0;
long lastBrightnessRead;
long lastSpeedUpdate;


void setup() {
  //// SERIAL
  Serial.begin(115200);

  //// PIN MODES
  pinMode(BUTTON_PIN, INPUT);
  pinMode(ENCODER_F, INPUT);
  //pinMode(ENCODER_B, INPUT);
  pinMode(POT_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(ENCODER_F), TachF, RISING);
  //attachInterrupt(digitalPinToInterrupt(ENCODER_B), TachB, RISING);
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), Mode_Switch, RISING);

  //// LEDS
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS).setCorrection( TypicalLEDStrip );
  FastLED.setBrightness(BRIGHTNESS);
  currentPalette = RainbowColors_p;
  currentBlending = LINEARBLEND;

  //// OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;); // Don't proceed, loop forever
  }
  display.display();
  display.clearDisplay();
  display.drawPixel(10, 10, SSD1306_WHITE);
  display.display();
  OLED_Bootscreen();


}

void loop() {
  //Serial.println(groundSpeed);

  // Update Brightness
  UpdateBrightness();

  // Low Speed Adjustment
  if (millis() - lastTachFTime > 500) {
    groundSpeed = 0;
    screenUpdateRequired = true;
  }

  // Update LED Scrolling Animation
  if (millis() - lastLEDUpdate > dist_between_LEDS / groundSpeed * 1000 / 1) {
    static uint8_t startIndex = 0;
    startIndex = startIndex + 4; /* motion speed */
    FillLEDsFromPaletteColors( startIndex);
    FastLED.show();
    lastLEDUpdate = millis();
  }


  // Update Screen
  if (screenUpdateRequired) {
    if (modeChanged) {
      if ( millis() - lastModeUpdate < MODE_SCREEN_DELAY ) {
        displayMode();
      }
      else {
        modeChanged = false;
      }
    }
    else if (brightnessChanged) {
      if ( millis() - lastBrightnessUpdate < BRIGHTNESS_SCREEN_DELAY ) {
        displayBrightness();
      }
      else {
        brightnessChanged = false;
      }
    }
    else {
        displaySpeed();
        lastSpeedUpdate = millis();
    }
    screenUpdateRequired = false;
  }

}


ICACHE_RAM_ATTR void TachF() {
  groundSpeed = (PI / 6 * diameter) / (millis() - lastTachFTime);
  //Serial.println(millis() - lastTachFTime);
  lastTachFTime = millis();
  if (previousGroundSpeed != groundSpeed && millis() - lastSpeedUpdate > SPEED_SCREEN_DELAY) {
    screenUpdateRequired = true;
    previousGroundSpeed = groundSpeed;
    
  }
}

ICACHE_RAM_ATTR void TachB() {
  //
}

ICACHE_RAM_ATTR void Mode_Switch() {
  //Serial.println("Mode Switch");
  if (millis() - lastModeUpdate < 200) {
    return;
  }

  switch (LEDMode) {
    case 1:
      //Serial.println(LEDMode);
      currentPalette = RainbowColors_p;
      currentBlending = LINEARBLEND;
      LEDModeTitle = "RainbowColors";
      LEDMode++;
      break;
//    case 2:
//      //Serial.println(LEDMode);
//      currentPalette = RainbowStripeColors_p;
//      currentBlending = NOBLEND;
//      LEDModeTitle = "RainbowStripe";
//      LEDMode++;
//      break;
    case 2:
      //Serial.println(LEDMode);
      SetupPurpleAndGreenPalette();
      currentBlending = LINEARBLEND;
      LEDModeTitle = "Purple and Green";
      LEDMode++;
      break;
    case 3:
      //Serial.println(LEDMode);
      currentPalette = CloudColors_p;
      currentBlending = LINEARBLEND;
      LEDModeTitle = "Cloud";
      LEDMode++;
      break;
    case 4:
      //Serial.println(LEDMode);
      currentPalette = PartyColors_p;
      currentBlending = LINEARBLEND;
      LEDModeTitle = "PartyColors";
      LEDMode++;
      break;
    case 5:
      //Serial.println(LEDMode);
      currentPalette = myRedWhiteBluePalette_p;
      currentBlending = NOBLEND;
      LEDModeTitle = "MERICA'";
      LEDMode = 1;
    default:
      break;
  }
  modeChanged = true;
  lastModeUpdate = millis();
  screenUpdateRequired = true;
}

void UpdateBrightness() {
  if (millis() - lastBrightnessRead > 50) {
    BRIGHTNESS = map(constrain(analogRead(POT_PIN), 0, 1024), 10, 1024, 10, 255);
  }

  if (abs(BRIGHTNESS - lastBrightness) > 3) {
    lastBrightness = BRIGHTNESS;
    brightnessChanged = true;
    lastBrightnessUpdate = millis();
    screenUpdateRequired = true;
  }
  FastLED.setBrightness(BRIGHTNESS);

}

void OLED_Bootscreen() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("LED LONGBOARD"));
  display.println(F("AARON BRIMMER"));
  display.print(F("VERSION: "));
  display.println(Version);
  display.display();
  delay(2000);

}
//
//void displayBrightness() {
//  display.clearDisplay();
//  display.setTextSize(2);
//  display.setTextColor(SSD1306_WHITE);
//  display.setCursor(0, 0);
//  display.print(BRIGHTNESS / 255.0 * 100);
//  display.println("%");
//  display.display();
//  
//}

void displayBrightness() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("BRIGHTNESS"));
  display.setTextSize(1);
  display.setFont(&FreeMonoBold24pt7b);
  display.setCursor(10,60);
  display.println(BRIGHTNESS / 255.0 * 100);
  //display.println("%");
  display.display();
  display.setFont();
}

void displayMode() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("MODE:"));
  display.println(LEDModeTitle);
  display.display();
}

void displaySpeed() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("SPEED(MPH)"));
  display.setTextSize(1);
  display.setFont(&FreeMonoBold24pt7b);
  display.setCursor(10,60);
  display.println(groundSpeed * mps_to_mph);
  display.display();
  display.setFont();
}

void FillLEDsFromPaletteColors( uint8_t colorIndex)
{
  uint8_t brightness = 255;

  for ( int i = 0; i < NUM_LEDS; ++i) {
    leds[i] = ColorFromPalette( currentPalette, colorIndex, brightness, currentBlending);
    colorIndex += 3;
  }
}


// There are several different palettes of colors demonstrated here.
//
// FastLED provides several 'preset' palettes: RainbowColors_p, RainbowStripeColors_p,
// OceanColors_p, CloudColors_p, LavaColors_p, ForestColors_p, and PartyColors_p.
//
// Additionally, you can manually define your own color palettes, or you can write
// code that creates color palettes on the fly.  All are shown here.

// This function fills the palette with totally random colors.
void SetupTotallyRandomPalette()
{
  for ( int i = 0; i < 16; ++i) {
    currentPalette[i] = CHSV( random8(), 255, random8());
  }
}

// This function sets up a palette of black and white stripes,
// using code.  Since the palette is effectively an array of
// sixteen CRGB colors, the various fill_* functions can be used
// to set them up.
void SetupBlackAndWhiteStripedPalette()
{
  // 'black out' all 16 palette entries...
  fill_solid( currentPalette, 16, CRGB::Black);
  // and set every fourth one to white.
  currentPalette[0] = CRGB::White;
  currentPalette[4] = CRGB::White;
  currentPalette[8] = CRGB::White;
  currentPalette[12] = CRGB::White;

}

// This function sets up a palette of purple and green stripes.
void SetupPurpleAndGreenPalette()
{
  CRGB purple = CHSV( HUE_PURPLE, 255, 255);
  CRGB green  = CHSV( HUE_GREEN, 255, 255);
  CRGB black  = CRGB::Black;

  currentPalette = CRGBPalette16(
                     green,  green,  black,  black,
                     purple, purple, black,  black,
                     green,  green,  black,  black,
                     purple, purple, black,  black );
}


// This example shows how to set up a static color palette
// which is stored in PROGMEM (flash), which is almost always more
// plentiful than RAM.  A static PROGMEM palette like this
// takes up 64 bytes of flash.
const TProgmemPalette16 myRedWhiteBluePalette_p PROGMEM =
{
  CRGB::Red,
  CRGB::Gray, // 'white' is too bright compared to red and blue
  CRGB::Blue,
  CRGB::Black,

  CRGB::Red,
  CRGB::Gray,
  CRGB::Blue,
  CRGB::Black,

  CRGB::Red,
  CRGB::Red,
  CRGB::Gray,
  CRGB::Gray,
  CRGB::Blue,
  CRGB::Blue,
  CRGB::Black,
  CRGB::Black
};



// Additional notes on FastLED compact palettes:
//
// Normally, in computer graphics, the palette (or "color lookup table")
// has 256 entries, each containing a specific 24-bit RGB color.  You can then
// index into the color palette using a simple 8-bit (one byte) value.
// A 256-entry color palette takes up 768 bytes of RAM, which on Arduino
// is quite possibly "too many" bytes.
//
// FastLED does offer traditional 256-element palettes, for setups that
// can afford the 768-byte cost in RAM.
//
// However, FastLED also offers a compact alternative.  FastLED offers
// palettes that store 16 distinct entries, but can be accessed AS IF
// they actually have 256 entries; this is accomplished by interpolating
// between the 16 explicit entries to create fifteen intermediate palette
// entries between each pair.
//
// So for example, if you set the first two explicit entries of a compact
// palette to Green (0,255,0) and Blue (0,0,255), and then retrieved
// the first sixteen entries from the virtual palette (of 256), you'd get
// Green, followed by a smooth gradient from green-to-blue, and then Blue.
