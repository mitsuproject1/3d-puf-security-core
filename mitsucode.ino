#include <SPI.h>
#include <SD.h>
#include <avr/pgmspace.h>

const uint8_t SD_CS    = 10;
const uint8_t OLED_CS  = 9;
const uint8_t OLED_DC  = 8;
const uint8_t OLED_RES = 7;
const uint8_t PUF_PWR  = 6;
const uint8_t BTN_PIN  = 2;

const float R_REF = 45000.0;          
const float TOLERANCE_OHM = 4000.0; 

enum SystemState {
  STATE_BOOT,
  STATE_READING,
  STATE_ACTIVE,
  STATE_ERROR
};

SystemState currentState = STATE_BOOT;

uint8_t* pageBuf;        
char* textBuf;           
uint8_t textLen = 0;

float refR0 = 0, refR1 = 0, refR2 = 0, refR3 = 0;
float curR0 = 0, curR1 = 0, curR2 = 0, curR3 = 0;
uint8_t helperMask = 0;
uint8_t refKeySeed = 0;
uint8_t errorStreak = 0;

int16_t marqueeX = 128;
uint32_t lastSenseMs = 0;
uint32_t lastAnimMs = 0;
File activeVideo;
bool videoHoldLastFrame = false;
const uint8_t font5x7[] PROGMEM = {
  0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x5F,0x00,0x00, 0x00,0x07,0x00,0x07,0x00, 0x14,0x7F,0x14,0x7F,0x14,
  0x24,0x2A,0x7F,0x2A,0x12, 0x23,0x13,0x08,0x64,0x62, 0x36,0x49,0x55,0x22,0x50, 0x00,0x05,0x03,0x00,0x00,
  0x00,0x1C,0x22,0x41,0x00, 0x00,0x41,0x22,0x1C,0x00, 0x08,0x2A,0x1C,0x2A,0x08, 0x08,0x08,0x3E,0x08,0x08,
  0x00,0x50,0x30,0x00,0x00, 0x08,0x08,0x08,0x08,0x08, 0x00,0x60,0x60,0x00,0x00, 0x20,0x10,0x08,0x04,0x02,
  0x3E,0x51,0x49,0x45,0x3E, 0x00,0x42,0x7F,0x40,0x00, 0x42,0x61,0x51,0x49,0x46, 0x21,0x41,0x45,0x4B,0x31,
  0x18,0x14,0x12,0x7F,0x10, 0x27,0x45,0x45,0x45,0x39, 0x3C,0x4A,0x49,0x49,0x30, 0x01,0x71,0x09,0x05,0x03,
  0x36,0x49,0x49,0x49,0x36, 0x06,0x49,0x49,0x29,0x1E, 0x00,0x36,0x36,0x00,0x00, 0x00,0x56,0x36,0x00,0x00,
  0x00,0x08,0x14,0x22,0x41, 0x14,0x14,0x14,0x14,0x14, 0x41,0x22,0x14,0x08,0x00, 0x02,0x01,0x51,0x09,0x06,
  0x32,0x49,0x79,0x41,0x3E, 0x7E,0x11,0x11,0x11,0x7E, 0x7F,0x49,0x49,0x49,0x36, 0x3E,0x41,0x41,0x41,0x22,
  0x7F,0x41,0x41,0x22,0x1C, 0x7F,0x49,0x49,0x49,0x41, 0x7F,0x09,0x09,0x01,0x01, 0x3E,0x41,0x41,0x51,0x32,
  0x7F,0x08,0x08,0x08,0x7F, 0x00,0x41,0x7F,0x41,0x00, 0x20,0x40,0x41,0x3F,0x01, 0x7F,0x08,0x14,0x22,0x41,
  0x7F,0x40,0x40,0x40,0x40, 0x7F,0x02,0x04,0x02,0x7F, 0x7F,0x04,0x08,0x10,0x7F, 0x3E,0x41,0x41,0x41,0x3E,
  0x7F,0x09,0x09,0x09,0x06, 0x3E,0x41,0x51,0x21,0x5E, 0x7F,0x09,0x19,0x29,0x46, 0x46,0x49,0x49,0x49,0x31,
  0x01,0x01,0x7F,0x01,0x01, 0x3F,0x40,0x40,0x40,0x3F, 0x1F,0x20,0x40,0x20,0x1F, 0x7F,0x20,0x18,0x20,0x7F,
  0x63,0x14,0x08,0x14,0x63, 0x03,0x04,0x78,0x04,0x03, 0x61,0x51,0x49,0x45,0x43, 0x00,0x00,0x7F,0x41,0x41,
  0x02,0x04,0x08,0x10,0x20, 0x41,0x41,0x7F,0x00,0x00, 0x04,0x02,0x01,0x02,0x04, 0x40,0x40,0x40,0x40,0x40,
  0x00,0x01,0x02,0x04,0x00, 0x20,0x54,0x54,0x54,0x78, 0x7F,0x48,0x44,0x44,0x38, 0x38,0x44,0x44,0x44,0x20,
  0x38,0x44,0x44,0x48,0x7F, 0x38,0x54,0x54,0x54,0x18, 0x08,0x7E,0x09,0x01,0x02, 0x08,0x14,0x54,0x54,0x3C,
  0x7F,0x08,0x04,0x04,0x78, 0x00,0x44,0x7D,0x40,0x00, 0x20,0x40,0x44,0x3D,0x00, 0x00,0x7F,0x10,0x28,0x44,
  0x00,0x41,0x7F,0x40,0x00, 0x7C,0x04,0x18,0x04,0x78, 0x7C,0x08,0x04,0x04,0x78, 0x38,0x44,0x44,0x44,0x38,
  0x7C,0x14,0x14,0x14,0x08, 0x08,0x14,0x14,0x18,0x7C, 0x7C,0x08,0x04,0x04,0x08, 0x48,0x54,0x54,0x54,0x20,
  0x04,0x3F,0x44,0x40,0x20, 0x3C,0x40,0x40,0x20,0x7C, 0x1C,0x20,0x40,0x20,0x1C, 0x3C,0x40,0x30,0x40,0x3C,
  0x44,0x28,0x10,0x28,0x44, 0x0C,0x50,0x50,0x50,0x3C, 0x44,0x64,0x54,0x4C,0x44, 0x00,0x08,0x36,0x41,0x00,
  0x00,0x00,0x7F,0x00,0x00, 0x00,0x41,0x36,0x08,0x00, 0x08,0x08,0x2A,0x1C,0x08
};

const uint8_t jpInsertSD[] PROGMEM = {
  0x46,0x49,0x49,0x31,0x00,0x7F,0x41,0x3E,
  0x12,0x2A,0x7F,0x2A,0x24,0x3A,0x4A,0x48,
  0x08,0x7F,0x08,0x14,0x2A,0x7F,0x2A,0x14,
  0x40,0x20,0x18,0x07,0x08,0x10,0x20,0x40
};

const uint8_t jpPressBtn[] PROGMEM = {
  0x10,0x48,0x3F,0x08,0x10,0x48,0x03,0x03,
  0x0C,0x12,0x29,0x49,0x2A,0x1E,0x00,0x00,
  0x02,0x04,0x40,0x40,0x20,0x10,0x0C,0x00,
  0x12,0x2A,0x7F,0x2A,0x24,0x3A,0x4A,0x48,
  0x08,0x7F,0x08,0x3E,0x2A,0x7F,0x2A,0x3E,
  0x04,0x24,0x5F,0x24,0x1C,0x04,0x00,0x00
};

const uint8_t jpKeyActive[] PROGMEM = {
  0x12,0x12,0x7F,0x12,0x12,0x00,0x00,0x00,
  0x10,0x10,0x10,0x10,0x10,0x10,0x00,0x00,
  0x04,0x02,0x7F,0x2A,0x2A,0x7F,0x02,0x00,
  0x2A,0x1C,0x2A,0x08,0x14,0x22,0x51,0x00
};

const uint8_t jpKeyCorrupt[] PROGMEM = {
  0x12,0x12,0x7F,0x12,0x12,0x00,0x00,0x00,
  0x10,0x10,0x10,0x10,0x10,0x10,0x00,0x00,
  0x02,0x7E,0x4A,0x7E,0x08,0x7E,0x2A,0x52,
  0x08,0x7F,0x08,0x5E,0x2A,0x2A,0x5E,0x00,
  0x02,0x01,0x51,0x09,0x06,0x00,0x00,0x00
};

// --- ПОСТРАНИЧНЫЙ ДРАЙВЕР OLED SH1106 (128 БАЙТ) ---
void oledCmd(uint8_t cmd) {
  digitalWrite(SD_CS, HIGH);
  digitalWrite(OLED_DC, LOW);
  digitalWrite(OLED_CS, LOW);
  SPI.transfer(cmd);
  digitalWrite(OLED_CS, HIGH);
}

void oledSendPage(uint8_t page) {
  digitalWrite(SD_CS, HIGH);
  SPI.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));
  oledCmd(0xB0 + page);
  oledCmd(0x02);
  oledCmd(0x10);
  digitalWrite(OLED_DC, HIGH);
  digitalWrite(OLED_CS, LOW);
  for (uint8_t col = 0; col < 128; col++) {
    SPI.transfer(*(pageBuf + col));
  }
  digitalWrite(OLED_CS, HIGH);
  SPI.endTransaction();
}

void drawTextPage(int16_t x, const char* str) {
  while (*str) {
    char c = *str;
    if (c < 32 || c > 126) c = '?';
    uint16_t fIdx = (c - 32) * 5;
    for (uint8_t col = 0; col < 5; col++) {
      int16_t px = x + col;
      if (px >= 0 && px < 128) {
        *(pageBuf + px) = pgm_read_byte(font5x7 + fIdx + col);
      }
    }
    if (x + 5 >= 0 && x + 5 < 128) *(pageBuf + x + 5) = 0;
    x += 6;
    str++;
  }
}

void drawJpPage(int16_t x, const uint8_t* bmp, uint8_t widthPx) {
  for (uint8_t col = 0; col < widthPx; col++) {
    int16_t px = x + col;
    if (px >= 0 && px < 128) {
      *(pageBuf + px) = pgm_read_byte(bmp + col);
    }
  }
}

float readChannelOhm(uint8_t analogPin) {
  analogRead(analogPin);
  delay(6);
  uint32_t sum = 0;
  for (uint8_t i = 0; i < 24; i++) {
    sum += analogRead(analogPin);
    delayMicroseconds(200);
  }
  float adc = sum / 24.0;
  if (adc < 5.0) return 999000.0;
  if (adc > 1018.0) return 10.0;
  return R_REF * (1023.0 - adc) / adc;
}

void measureSubstrate() {
  pinMode(PUF_PWR, OUTPUT);
  digitalWrite(PUF_PWR, HIGH);
  delay(20);

  curR0 = readChannelOhm(A0);
  curR1 = readChannelOhm(A1);
  curR2 = readChannelOhm(A2);
  curR3 = readChannelOhm(A3);

  digitalWrite(PUF_PWR, LOW);
  pinMode(PUF_PWR, INPUT);
}

// --- FUZZY EXTRACTOR 
uint8_t computeQuantizedCode(float r0, float r1, float r2, float r3) {
  uint8_t q0 = (uint8_t)(r0 / 4000.0) & 0x03;
  uint8_t q1 = (uint8_t)(r1 / 4000.0) & 0x03;
  uint8_t q2 = (uint8_t)(r2 / 4000.0) & 0x03;
  uint8_t q3 = (uint8_t)(r3 / 4000.0) & 0x03;
  return (q0 << 6) | (q1 << 4) | (q2 << 2) | q3;
}

bool fuzzyVerifyAndReconstruct(uint8_t* recoveredKey) {
  bool ok0 = fabs(curR0 - refR0) <= TOLERANCE_OHM;
  bool ok1 = fabs(curR1 - refR1) <= TOLERANCE_OHM;
  bool ok2 = fabs(curR2 - refR2) <= TOLERANCE_OHM;
  bool ok3 = fabs(curR3 - refR3) <= TOLERANCE_OHM;

  if (ok0 && ok1 && ok2 && ok3) {
    *recoveredKey = refKeySeed ^ helperMask;
    return true;
  } else {
    uint8_t noisyVec = computeQuantizedCode(curR0, curR1, curR2, curR3);
    *recoveredKey = noisyVec ^ helperMask ^ 0xA5;
    return false;
  }
}

void processEnrollmentAndEncrypt() {
  if (activeVideo) activeVideo.close();

  for (uint8_t w = 0; w < 3; w++) measureSubstrate();
  refR0 = curR0; refR1 = curR1; refR2 = curR2; refR3 = curR3;

  randomSeed(analogRead(A5) ^ micros());
  uint8_t secretKey = (uint8_t)random(1, 255);
  uint8_t rawVec = computeQuantizedCode(refR0, refR1, refR2, refR3);
  helperMask = rawVec ^ secretKey;
  refKeySeed = rawVec;

  if (!SD.exists("vault")) SD.mkdir("vault");

  if (SD.exists("vault/help.dat")) SD.remove("vault/help.dat");
  File hf = SD.open("vault/help.dat", FILE_WRITE);
  if (hf) {
    hf.write((uint8_t*)&refR0, 4);
    hf.write((uint8_t*)&refR1, 4);
    hf.write((uint8_t*)&refR2, 4);
    hf.write((uint8_t*)&refR3, 4);
    hf.write(helperMask);
    hf.close();
  }

  // read vault/seed.txt in textBuf (We’re not deleting it—it’s there for demonstration purposes!)
  textLen = 0;
  File sf = SD.open("vault/seed.txt");
  if (sf) {
    while (sf.available() && textLen < 90) {
      char c = (char)sf.read();
      if (c != '\r' && c != '\n') {
        *(textBuf + textLen) = c;
        textLen++;
      }
    }
    sf.close();
  }
  if (textLen == 0) {
    const char* fallback = "Hello Mitsu 1";
    strcpy(textBuf, fallback);
    textLen = strlen(fallback);
  }
  *(textBuf + textLen) = '\0';

  // Шифруем потоково в vault/crypt.bin на SD-карте
  if (SD.exists("vault/crypt.bin")) SD.remove("vault/crypt.bin");
  File cf = SD.open("vault/crypt.bin", FILE_WRITE);
  if (cf) {
    uint8_t state = secretKey;
    for (uint8_t i = 0; i < textLen; i++) {
      state = (state * 73 + 41 + i) ^ 0x5A;
      uint8_t encByte = ((uint8_t)*(textBuf + i)) ^ state;
      cf.write(encByte);
    }
    cf.close();
  }
}
void decryptVaultToBuf(uint8_t key, bool isValid) {
  if (activeVideo) activeVideo.close();
  File cf = SD.open("vault/crypt.bin");
  if (!cf) return;

  uint8_t idx = 0;
  uint8_t state = key;
  while (cf.available() && idx < 90) {
    uint8_t encByte = (uint8_t)cf.read();
    state = (state * 73 + 41 + idx) ^ 0x5A;
    char dec = (char)(encByte ^ state);
    if (!isValid) {
      dec = (char)(33 + (((uint8_t)dec + idx * 17) % 90));
    }
    *(textBuf + idx) = dec;
    idx++;
  }
  *(textBuf + idx) = '\0';
  textLen = idx;
  cf.close();
}

void openSceneVideo(const char* path, bool holdLast) {
  digitalWrite(OLED_CS, HIGH);
  if (activeVideo) activeVideo.close();
  activeVideo = SD.open(path);
  videoHoldLastFrame = holdLast;
}

void formatKOhm(float ohm, char* outBuf) {
  long val = (long)(ohm / 1000.0 + 0.5);
  if (val < 0) val = 0;
  if (val > 999) val = 999;
  ltoa(val, outBuf, 10);
  strcat(outBuf, "k");
}

void oledSendRightHalf(uint8_t page) {
  digitalWrite(SD_CS, HIGH);
  SPI.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));
  oledCmd(0xB0 + page);
  oledCmd(0x04); // Старт с X = 66 (66 + 2 сдвиг SH1106)
  oledCmd(0x14);
  digitalWrite(OLED_DC, HIGH);
  digitalWrite(OLED_CS, LOW);
  for (uint8_t col = 66; col < 128; col++) {
    SPI.transfer(*(pageBuf + col));
  }
  digitalWrite(OLED_CS, HIGH);
  SPI.endTransaction();
}

void drawMarqueePage(int16_t x, const char* str) {
  while (*str) {
    char c = *str;
    if (c < 32 || c > 126) c = '?';
    uint16_t fIdx = (c - 32) * 5;
    for (uint8_t col = 0; col < 5; col++) {
      int16_t px = x + col;
      if (px >= 66 && px < 128) {
        *(pageBuf + px) = pgm_read_byte(font5x7 + fIdx + col);
      }
    }
    if (x + 5 >= 66 && x + 5 < 128) *(pageBuf + x + 5) = 0;
    x += 6;
    str++;
  }
}

void renderCurrentFrame() {
  bool hasNewFrame = false;
  digitalWrite(OLED_CS, HIGH);
  if (activeVideo) {
    if (activeVideo.available() >= 1024) {
      hasNewFrame = true;
    } else if (!videoHoldLastFrame) {
      activeVideo.seek(0);
      if (activeVideo.available() >= 1024) hasNewFrame = true;
    }
  }

  uint64_t rTmp;
  char* rStr = (char*)&rTmp;

  for (uint8_t page = 0; page < 8; page++) {
    if (hasNewFrame) {
      activeVideo.read(pageBuf, 128);
      for (uint8_t x = 0; x < 104; x++) *(pageBuf + x) = *(pageBuf + x + 24);
      for (uint8_t x = 104; x < 128; x++) *(pageBuf + x) = 0;
    } else {
      if (currentState == STATE_BOOT || currentState == STATE_READING) {
        memset(pageBuf, 0, 128);
      } else {
        memset(pageBuf + 66, 0, 62);
      }
    }

    if (currentState == STATE_BOOT) {
      if (page == 1) drawTextPage(68, "INSERT SD");
      if (page == 2) drawJpPage(72, jpInsertSD, 32);
      if (page == 4) drawTextPage(68, "PRESS BTN");
      if (page == 5) drawJpPage(68, jpPressBtn, 48);
      if (page == 6) drawTextPage(72, "[D2 BTN]");
    } else if (currentState == STATE_READING) {
      if (page == 2) drawTextPage(70, "READING");
      if (page == 3) drawTextPage(70, "PUF KEY..");
      if (page == 5) drawTextPage(70, "EXTRACT..");
    } else if (currentState == STATE_ACTIVE) {
      if (page == 0) drawTextPage(68, "KEY ACTIVE");
      if (page == 1) drawJpPage(68, jpKeyActive, 32);
      if (page == 3) drawMarqueePage(marqueeX, textBuf);
      if (page == 5) {
        formatKOhm(curR0, rStr); drawTextPage(68, rStr);
        formatKOhm(curR1, rStr); drawTextPage(98, rStr);
      }
      if (page == 7) {
        formatKOhm(curR2, rStr); drawTextPage(68, rStr);
        formatKOhm(curR3, rStr); drawTextPage(98, rStr);
      }
    } else if (currentState == STATE_ERROR) {
      if (page == 0) drawTextPage(68, "KEY ERROR!");
      if (page == 1) drawJpPage(68, jpKeyCorrupt, 40);
      if (page == 3) drawMarqueePage(marqueeX, textBuf);
      if (page == 5) {
        formatKOhm(curR0, rStr); drawTextPage(68, rStr);
        formatKOhm(curR1, rStr); drawTextPage(98, rStr);
      }
      if (page == 7) {
        formatKOhm(curR2, rStr); drawTextPage(68, rStr);
        formatKOhm(curR3, rStr); drawTextPage(98, rStr);
      }
    }

    if (hasNewFrame || currentState == STATE_BOOT || currentState == STATE_READING) {
      oledSendPage(page);
    } else {
      oledSendRightHalf(page); // Обновляем только правую часть, не трогая стоящую девочку!
    }
  }

  static uint8_t scrollTick = 0;
  scrollTick++;
  if (scrollTick >= 2) {
    scrollTick = 0;
    marqueeX -= 1;
    int16_t totalPx = (int16_t)textLen * 6;
    if (marqueeX < 66 - totalPx) marqueeX = 128;
  }

}

void setup() {
  pageBuf = (uint8_t*)malloc(128);
  textBuf = (char*)malloc(96);

  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(PUF_PWR, INPUT);

  pinMode(SD_CS, OUTPUT);
  pinMode(OLED_CS, OUTPUT);
  pinMode(OLED_DC, OUTPUT);
  pinMode(OLED_RES, OUTPUT);
  digitalWrite(SD_CS, HIGH);
  digitalWrite(OLED_CS, HIGH);

  // starting SD card
  SD.begin(250000, SD_CS);

  digitalWrite(OLED_RES, HIGH); delay(10);
  digitalWrite(OLED_RES, LOW);  delay(10);
  digitalWrite(OLED_RES, HIGH); delay(10);

  SPI.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));
  oledCmd(0xAE);
  oledCmd(0xD5); oledCmd(0x80);
  oledCmd(0xA8); oledCmd(0x3F);
  oledCmd(0xD3); oledCmd(0x00);
  oledCmd(0x40);
  oledCmd(0xAD); oledCmd(0x8B);
  oledCmd(0xA1);
  oledCmd(0xC8);
  oledCmd(0xDA); oledCmd(0x12);
  oledCmd(0x81); oledCmd(0xCF);
  oledCmd(0xD9); oledCmd(0x1F);
  oledCmd(0xDB); oledCmd(0x40);
  oledCmd(0xA4);
  oledCmd(0xA6);
  oledCmd(0xAF);
  SPI.endTransaction();

  memset(pageBuf, 0, 128);
  for (uint8_t p = 0; p < 8; p++) oledSendPage(p);

  currentState = STATE_BOOT;
  openSceneVideo("anim/vid_4.bin", false);
}

void loop() {
  uint32_t now = millis();

  //button D2
  if (currentState == STATE_BOOT && digitalRead(BTN_PIN) == LOW) {
    currentState = STATE_READING;
    processEnrollmentAndEncrypt();
    openSceneVideo("anim/vid_2.bin", false);

    uint32_t readStart = millis();
    while (millis() - readStart < 2500) {
      renderCurrentFrame();
      delay(15);
    }

    currentState = STATE_ACTIVE;
    errorStreak = 0;
    marqueeX = 128;
    openSceneVideo("anim/vid_3.bin", true);
  }

  if ((currentState == STATE_ACTIVE || currentState == STATE_ERROR) && (now - lastSenseMs >= 450)) {
    lastSenseMs = now;
    measureSubstrate();

    uint8_t recKey = 0;
    bool valid = fuzzyVerifyAndReconstruct(&recKey);

    if (valid) {
      errorStreak = 0;
      if (currentState == STATE_ERROR) {
        currentState = STATE_ACTIVE;
        decryptVaultToBuf(recKey, true);
        openSceneVideo("anim/vid_3.bin", true);
      }
    } else {
      if (errorStreak < 3) errorStreak++;
      if (errorStreak >= 3) {
        if (currentState == STATE_ACTIVE) {
          currentState = STATE_ERROR;
          decryptVaultToBuf(recKey, false);
          openSceneVideo("anim/vid_1.bin", false);
        } else {
          decryptVaultToBuf(recKey, false);
        }
      }
    }
  }

  if (now - lastAnimMs >= 15) {
    lastAnimMs = now;
    renderCurrentFrame();
  }
}
