// Room and building height for the SparkFun Qwiic Micro (SAMD21) and BMP581
// pressure sensor. Needs no extra libraries.
//
//   1. At the floor, press the button and hold still.
//   2. Go to the top, press, and hold still.
//   3. Go back to the floor, press, and hold still. The height appears.
//   Repeat steps 2 and 3 to make it more accurate. Hold 3 seconds to start over.
//
// The room's own air pressure drifts all the time. Coming back to the floor
// shows how far it drifted, so the drift can be taken out.

#include <Wire.h>
#include <math.h>

const int READ_SECONDS = 5;             // how long each reading takes

// If your answers are always off by the same percentage, fix that here: divide
// the height from a tape measure by the height on the screen.
const float SCALE = 1.000;

// The answer depends on the air temperature, which the sensor measures. To use
// your own number instead, set USE_SENSOR_TEMP to false and AIR_F to the
// temperature in Fahrenheit. 5 degrees off changes the answer by about 1%.
const bool USE_SENSOR_TEMP = true;
const float AIR_F = 70;
const float HUMIDITY = 40;              // percent; matters very little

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
  0x08, 0x08, 0x3E, 0x08, 0x08,  // +
  0x00, 0x00, 0x00, 0x00, 0x00,
  0x08, 0x08, 0x08, 0x08, 0x08,  // -
  0x00, 0x60, 0x60, 0x00, 0x00,  // .
  0x40, 0x30, 0x08, 0x06, 0x01,  // /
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

void clearButton() {
  Wire.beginTransmission(BUTTON);
  Wire.write((uint8_t)0x03);
  Wire.write((uint8_t)0x00);
  Wire.endTransmission();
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

// Resets the sensor and sets it up.
bool sensorStart() {
  uint8_t id, status;
  if (!sensorWrite(0x7E, 0xB6)) return false;       // reset
  delay(5);
  if (!sensorRead(0x01, &id, 1) || id != 0x50) return false;
  if (!sensorRead(0x28, &status, 1) || (status & 0x06) != 0x02) return false;
  return sensorWrite(0x15, 0x01) &&     // flag each new reading
         sensorWrite(0x36, 0x72);       // average 64 pressure, 4 temperature
}

// One reading: pressure in 1/64 pascals, temperature in 1/65536 degrees C.
bool readSensor(long &pressure, long &temperature) {
  uint8_t d[6];
  if (!sensorWrite(0x37, 0xF2)) return false;       // measure once
  delay(60);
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

// ---------- measuring ----------
const int MOST = 41;                    // most readings in one measurement
double pressures[MOST];                 // floor, top, floor, top, ... floor
double times[MOST];                     // when each was taken, in seconds
double celsiusTotal;                    // sum of the temperature readings
int count = 0;

// Meters of climb for each unit of log(pressure ratio). Depends on how warm
// and damp the air is.
double airScale() {
  double celsius = USE_SENSOR_TEMP ? celsiusTotal / count : (AIR_F - 32) / 1.8;
  double steam = HUMIDITY / 100 * 611.2 * exp(17.62 * celsius / (243.12 + celsius));
  double kelvin = (celsius + 273.15) * (1 + 0.378 * steam / (pressures[0] / 64));
  return 29.27 * kelvin * SCALE;
}

// Takes one reading over READ_SECONDS and adds it to the list.
bool takeReading() {
  screen("HOLD STILL", "", "");
  delay(1500);                          // let the air and your hand settle
  double total = 0, warmth = 0;
  int taken = 0;
  long pressure, temperature;
  unsigned long began = millis();
  while (millis() - began < READ_SECONDS * 1000UL) {
    if (!readSensor(pressure, temperature)) return false;
    total += pressure;
    warmth += temperature / 65536.0;
    taken++;
  }
  pressures[count] = total / taken;
  times[count] = (began + millis()) / 2000.0;
  celsiusTotal += warmth / taken;
  count++;
  return true;
}

// Compares reading i with the ones before and after it, which were taken at
// the other end. Judging the drift from those two gives the height.
double heightAt(int i) {
  double part = (times[i] - times[i - 1]) / (times[i + 1] - times[i - 1]);
  double other = pressures[i - 1] + (pressures[i + 1] - pressures[i - 1]) * part;
  double climb = airScale() * log(other / pressures[i]);
  return i % 2 ? climb : -climb;        // odd readings are the ones at the top
}

// ---------- what to show ----------
// Turns a number into text with some decimals.
void numberText(char *text, double value, int decimals) {
  long scale = 1;
  for (int i = 0; i < decimals; i++) scale *= 10;
  long whole = lround(fabs(value) * scale);
  if (value < 0 && whole > 0) *text++ = '-';
  itoa(whole / scale, text, 10);
  if (!decimals) return;
  text += strlen(text);
  *text++ = '.';
  for (long place = scale / 10; place > 0; place /= 10) {
    *text++ = '0' + whole / place % 10;
  }
  *text = 0;
}

void showHeight(const char *title, double meters, const char *bottom) {
  char feet[12], metric[16];
  double inFeet = meters * 3.28084;
  numberText(feet, inFeet, fabs(inFeet) < 99.95 ? 1 : 0);
  numberText(metric, meters, 2);
  strcat(metric, " M");
  memset(dots, 0, sizeof dots);
  drawText(0, title);
  drawText(10, feet, strlen(feet) < 5 ? 2 : 1, "FT");
  drawText(28, metric);
  drawText(40, bottom);
  showDots();
}

// The average of all the comparisons so far, and how far apart they are.
void showResult() {
  double total = 0, low = 1e9, high = -1e9;
  for (int i = 1; i < count - 1; i++) {
    double height = heightAt(i);
    total += height;
    low = min(low, height);
    high = max(high, height);
  }
  char spread[16] = "1 LAP";
  if (count > 3) {
    strcpy(spread, "+/-");
    itoa(max(1L, lround((high - low) / 2 / 0.0254)), spread + 3, 10);
    strcat(spread, " IN");
  }
  showHeight("HEIGHT", total / (count - 2), spread);
}

// What to do next, or the answer. An odd count means the last reading was at
// the floor.
void showProgress() {
  if (count == 0) {
    screen("AT FLOOR", "PRESS", "");
  } else if (count == 1) {
    showHeight("GO TO TOP", 0, "PRESS");
  } else if (count % 2) {
    showResult();
  } else {
    double climb = airScale() * log(pressures[count - 2] / pressures[count - 1]);
    showHeight("ABOUT", climb, "TO FLOOR");
  }
}

// ---------- main program ----------
void sensorTrouble() {
  screen("NO BMP581", "CHECK", "CABLES");
  delay(2000);
}

// Waits for a press. Returns true for a short one, or false if it was held for
// 3 seconds. Shows the rough height while you move, if asked to.
bool waitForPress(bool live) {
  clearButton();
  double level = 0;
  unsigned long downSince = 0, shown = 0;
  while (true) {
    uint8_t bits = buttonBits();
    if (bits & 4) {
      if (!downSince) downSince = millis();
      if (millis() - downSince >= 3000) {
        screen("START OVER", "LET GO", "");
        while (buttonBits() & 4) delay(50);
        return false;
      }
    } else if (bits & 2) {
      return true;
    } else {
      downSince = 0;
    }
    long pressure, temperature;
    if (!readSensor(pressure, temperature)) {
      if (!live) continue;              // without a live height, just wait
      sensorTrouble();
      sensorStart();
      continue;
    }
    level = level ? level + (pressure - level) * 0.3 : pressure;
    if (live && millis() - shown > 400) {
      shown = millis();
      showHeight("GO TO TOP", airScale() * log(pressures[0] / level), "PRESS");
    }
  }
}

void setup() {
  Wire.begin();
  delay(100);                           // let the Qwiic boards start up
  oledStart();
  screen("", "", "");
  oledCommand(0xAF);                    // screen on
}

void loop() {
  if (!sensorStart()) {
    sensorTrouble();
    return;
  }
  showProgress();
  bool toTheTop = count == 1;           // the first trip shows a live height
  if (!waitForPress(toTheTop)) {
    count = 0;
    celsiusTotal = 0;
  } else if (count < MOST && !takeReading()) {
    sensorTrouble();
  }
}
