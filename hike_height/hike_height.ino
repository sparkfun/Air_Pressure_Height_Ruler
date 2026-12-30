// Hike height for the SparkFun Qwiic Micro (SAMD21) and BMP581 pressure sensor.
//
// Saves the air pressure and temperature at the bottom and again at the top,
// then shows how far you climbed. Sleeps in between. Needs no extra libraries.
//
//   Hold 3 seconds at the bottom: saves the bottom.
//   Hold 3 seconds at the top:    shows the climb. Repeat it for a higher spot.
//   Hold 10 seconds, let go, then hold 3 seconds: starts a new hike.
//
// The screen goes dark after 20 seconds. Press the button for a second to wake
// it. Both readings are kept if the battery is unplugged.

#include <Wire.h>
#include <math.h>
#include "board_power.h"

// The climb depends on the air temperature, and being 10 degrees off changes
// the answer by about 2%. The sensor measures it at both ends. To use your own
// number instead, set USE_SENSOR_TEMP to false and AIR_F to the average air
// temperature on the hike, in Fahrenheit.
const bool USE_SENSOR_TEMP = true;
const float AIR_F = 50;

const unsigned long AWAKE_MS = 20000;   // how long the screen stays on

const uint8_t SENSOR = 0x47;            // BMP581
const uint8_t OLED = 0x3D;              // Micro OLED
const uint8_t BUTTON = 0x6F;            // Qwiic Button

// ---------- screen, 64 x 48 dots ----------
// 5x7 letters from space to Z, five columns each.
const uint8_t FONT[] = {
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x08, 0x08, 0x08, 0x08, 0x08,  // -
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x3E, 0x51, 0x49, 0x45, 0x3E,  // 0
  0x00, 0x42, 0x7F, 0x40, 0x00,  // 1
  0x42, 0x61, 0x51, 0x49, 0x46,  // 2
  0x21, 0x41, 0x45, 0x4B, 0x31,  // 3
  0x18, 0x14, 0x12, 0x7F, 0x10,  // 4
  0x27, 0x45, 0x45, 0x45, 0x39,  // 5
  0x3C, 0x4A, 0x49, 0x49, 0x30,  // 6
  0x01, 0x71, 0x09, 0x05, 0x03,  // 7
  0x36, 0x49, 0x49, 0x49, 0x36,  // 8
  0x06, 0x49, 0x49, 0x29, 0x1E,  // 9
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x7E, 0x09, 0x09, 0x09, 0x7E,  // A
  0x7F, 0x49, 0x49, 0x49, 0x36,  // B
  0x3E, 0x41, 0x41, 0x41, 0x22,  // C
  0x7F, 0x41, 0x41, 0x41, 0x3E,  // D
  0x7F, 0x49, 0x49, 0x49, 0x41,  // E
  0x7F, 0x09, 0x09, 0x09, 0x01,  // F
  0x3E, 0x41, 0x49, 0x49, 0x7A,  // G
  0x7F, 0x08, 0x08, 0x08, 0x7F,  // H
  0x00, 0x41, 0x7F, 0x41, 0x00,  // I
  0x20, 0x40, 0x41, 0x3F, 0x01,  // J
  0x7F, 0x08, 0x14, 0x22, 0x41,  // K
  0x7F, 0x40, 0x40, 0x40, 0x40,  // L
  0x7F, 0x02, 0x0C, 0x02, 0x7F,  // M
  0x7F, 0x02, 0x04, 0x08, 0x7F,  // N
  0x3E, 0x41, 0x41, 0x41, 0x3E,  // O
  0x7F, 0x09, 0x09, 0x09, 0x06,  // P
  0x3E, 0x41, 0x51, 0x21, 0x5E,  // Q
  0x7F, 0x09, 0x19, 0x29, 0x46,  // R
  0x46, 0x49, 0x49, 0x49, 0x31,  // S
  0x01, 0x01, 0x7F, 0x01, 0x01,  // T
  0x3F, 0x40, 0x40, 0x40, 0x3F,  // U
  0x1F, 0x20, 0x40, 0x20, 0x1F,  // V
  0x7F, 0x20, 0x18, 0x20, 0x7F,  // W
  0x63, 0x14, 0x08, 0x14, 0x63,  // X
  0x03, 0x04, 0x78, 0x04, 0x03,  // Y
  0x61, 0x51, 0x49, 0x45, 0x43,  // Z
};

uint8_t dots[6][64];

void oledCommand(uint8_t command) {
  Wire.beginTransmission(OLED);
  Wire.write((uint8_t)0x00);
  Wire.write(command);
  Wire.endTransmission();
}

void oledStart() {
  const uint8_t setup[] = {0xAE, 0xD5, 0x80, 0xA8, 0x2F, 0xD3, 0x00, 0x40, 0x8D,
                           0x14, 0x20, 0x02, 0xA6, 0xA4, 0xA1, 0xC8, 0xDA, 0x12,
                           0x81, 0x8F, 0xD9, 0xF1, 0xDB, 0x40, 0x2E};
  for (uint8_t command : setup) oledCommand(command);
}

void oledPower(bool on) {
  if (!on) oledCommand(0xAE);
  oledCommand(0x8D);                    // the screen's own power supply
  oledCommand(on ? 0x14 : 0x10);
  if (on) oledCommand(0xAF);
}

// Draws one letter with its top left corner at x, y.
void drawLetter(int x, int y, char letter, int size) {
  if (letter < ' ' || letter > 'Z') return;
  for (int col = 0; col < 5 * size; col++) {
    uint8_t bits = FONT[(letter - ' ') * 5 + col / size];
    for (int row = 0; row < 7 * size; row++) {
      int px = x + col, py = y + row;
      if ((bits >> (row / size) & 1) && px >= 0 && px < 64 && py < 48) {
        dots[py / 8][px] |= 1 << (py % 8);
      }
    }
  }
}

// Draws text centered across the screen, with an optional small unit after it.
void drawText(int y, const char *text, int size = 1, const char *unit = "") {
  int step = size == 1 ? 6 : 5 * size + 2;
  int width = strlen(text) * step + strlen(unit) * 6;
  int x = max(0, (65 - width) / 2);
  for (; *text; text++, x += step) drawLetter(x, y, *text, size);
  for (; *unit; unit++, x += 6) drawLetter(x, y + 7 * (size - 1), *unit, 1);
}

void showDots() {
  for (int page = 0; page < 6; page++) {
    oledCommand(0xB0 | page);
    oledCommand(0x00);                  // the Micro OLED starts at column 32
    oledCommand(0x12);
    Wire.beginTransmission(OLED);
    Wire.write((uint8_t)0x40);
    Wire.write(dots[page], 64);
    Wire.endTransmission();
  }
}

void screen(const char *top, const char *middle, const char *bottom) {
  memset(dots, 0, sizeof dots);
  drawText(0, top);
  drawText(18, middle);
  drawText(40, bottom);
  showDots();
}

// ---------- button ----------
// Bit 2 is "held down now", bit 1 is "was pressed since we last cleared it".
uint8_t buttonBits() {
  Wire.beginTransmission(BUTTON);
  Wire.write((uint8_t)0x03);
  Wire.endTransmission();
  if (Wire.requestFrom(BUTTON, (uint8_t)1) != 1) return 0;
  return Wire.read();
}

bool buttonDown() { return buttonBits() & 4; }

void clearButton() {
  Wire.beginTransmission(BUTTON);
  Wire.write((uint8_t)0x03);
  Wire.write((uint8_t)0x00);
  Wire.endTransmission();
}

bool pressedWithin(unsigned long ms) {
  unsigned long began = millis();
  while (millis() - began < ms) {
    if (buttonDown()) return true;
    delay(50);
  }
  return false;
}

// How many seconds the button is held, up to 10.
int holdSeconds() {
  if (!buttonDown()) return 0;
  unsigned long began = millis();
  int held = 0, shown = -1;
  while (held < 10 && buttonDown()) {
    held = (millis() - began) / 1000;
    if (held != shown) {
      shown = held;
      char number[4];
      itoa(held, number, 10);
      memset(dots, 0, sizeof dots);
      drawText(0, "HOLDING");
      drawText(16, number, 3);
      showDots();
    }
    delay(50);
  }
  if (held >= 10) {
    screen("LET GO", "", "");
    while (buttonDown()) delay(50);
  }
  return held;
}

// ---------- pressure ----------
bool sensorWrite(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(SENSOR);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool sensorRead(uint8_t reg, uint8_t *data, uint8_t count) {
  Wire.beginTransmission(SENSOR);
  Wire.write(reg);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(SENSOR, count) != count) return false;
  for (uint8_t i = 0; i < count; i++) data[i] = Wire.read();
  return true;
}

// Resets the sensor and sets it up. It then idles at almost no power until
// it's asked for a reading.
bool sensorStart() {
  uint8_t id, status;
  if (!sensorWrite(0x7E, 0xB6)) return false;       // reset
  delay(5);
  if (!sensorRead(0x01, &id, 1) || id != 0x50) return false;
  if (!sensorRead(0x28, &status, 1) || (status & 0x06) != 0x02) return false;
  return sensorWrite(0x15, 0x01) &&     // flag each new reading
         sensorWrite(0x36, 0x69);       // average 32 pressure, 2 temperature
}

// One reading: pressure in 1/64 pascals, temperature in 1/65536 degrees C.
bool readSensor(long &pressure, long &temperature) {
  uint8_t d[6];
  if (!sensorWrite(0x37, 0xF2)) return false;       // measure once
  delay(30);
  for (int tries = 0; tries < 30; tries++) {
    delay(2);
    if (!sensorRead(0x27, d, 1)) return false;
    if (!(d[0] & 0x01)) continue;       // still measuring
    if (!sensorRead(0x1D, d, 6)) return false;
    temperature = (long)(int8_t)d[2] * 65536 + ((long)d[1] << 8) + d[0];
    pressure = ((long)d[5] << 16) | ((long)d[4] << 8) | d[3];
    return pressure > 30000L * 64 && pressure < 125000L * 64;
  }
  return false;
}

// Averages 60 readings, dropping the highest and lowest of each ten. The
// answer holds the pressure in its low 24 bits and the temperature, in whole
// degrees C, in its top 8. It's 0 if the sensor doesn't answer.
uint32_t capture() {
  screen("HOLD STILL", "", "");
  long pressure, temperature;
  if (!sensorStart() || !readSensor(pressure, temperature)) return 0;
  double pressures = 0, temperatures = 0;
  for (int group = 0; group < 6; group++) {
    long sum = 0, low = 0x7FFFFFFF, high = 0;
    for (int i = 0; i < 10; i++) {
      if (!readSensor(pressure, temperature)) return 0;
      sum += pressure;
      low = min(low, pressure);
      high = max(high, pressure);
      temperatures += temperature;
    }
    pressures += sum - low - high;
  }
  int8_t celsius = lround(temperatures / 60 / 65536);
  return ((uint32_t)(uint8_t)celsius << 24) | (uint32_t)lround(pressures / 48);
}

// ---------- what to show ----------
void showClimb(uint32_t bottom, uint32_t top) {
  double celsius = (AIR_F - 32) / 1.8;
  if (USE_SENSOR_TEMP) {
    celsius = ((int8_t)(bottom >> 24) + (int8_t)(top >> 24)) / 2.0;
  }
  // Air thins out as you climb, so this uses the full formula.
  double meters = 29.27 * (celsius + 273.15) *
                  log((double)(bottom & 0xFFFFFF) / (double)(top & 0xFFFFFF));
  char feet[8], air[12], small[12];
  itoa(lround(meters * 3.28084), feet, 10);
  strcpy(air, "AIR ");
  itoa(lround(celsius * 1.8 + 32), air + 4, 10);
  strcat(air, " F");
  itoa(lround(meters), small, 10);
  strcat(small, " M");
  memset(dots, 0, sizeof dots);
  drawText(0, "CLIMB");
  drawText(10, feet, strlen(feet) < 5 ? 2 : 1, "FT");
  drawText(28, small);
  drawText(40, air);
  showDots();
}

// Sleeps until the button is pressed. Stays awake while a computer is on the
// USB cable, so that uploading a new sketch keeps working.
void sleepUntilPressed() {
  clearButton();
  oledPower(false);
  while (computerConnected()) {
    if (buttonBits() & 6) {
      oledPower(true);
      return;
    }
    delay(100);
  }
  sleepBegin();
  do {
    sleepOneSecond();
  } while (!(buttonBits() & 6));
  sleepEnd();
  oledPower(true);
}

// ---------- main program ----------
void setup() {
  Wire.begin();
  delay(100);                           // let the Qwiic boards start up
  oledStart();
  screen("", "", "");
  oledPower(true);
  if (!sensorStart()) {
    screen("NO BMP581", "CHECK", "CABLES");
    delay(4000);
  }
}

void loop() {
  uint32_t bottom, top;
  if (!loadWords(bottom, top)) bottom = top = 0;    // nothing saved yet

  if (top) showClimb(bottom, top);
  else screen(bottom ? "AT TOP" : "AT BOTTOM", "HOLD 3 S", "TO SAVE");

  if (!pressedWithin(AWAKE_MS)) sleepUntilPressed();
  int held = holdSeconds();

  if (held >= 10 && bottom) {
    screen("NEW HIKE", "HOLD 3 S", "TO ERASE");
    if (pressedWithin(10000) && holdSeconds() >= 3) saveWords(0, 0);
  } else if (held >= 3) {
    uint32_t reading = capture();
    if (!reading) {
      screen("NO BMP581", "CHECK", "CABLES");
      delay(3000);
    } else if (bottom) {
      saveWords(bottom, reading);
    } else {
      saveWords(reading, 0);
    }
  }
}
