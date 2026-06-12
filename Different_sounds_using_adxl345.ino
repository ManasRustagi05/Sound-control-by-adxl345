#include <Wire.h>
#include <SPI.h>
#include <SD.h>

/* ------------ PINS ------------ */
#define SD_CS_PIN   10
#define BUZZER_PIN  9

/* ------------ ADXL345 ------------ */
#define ADXL345_ADDR 0x53
#define POWER_CTL    0x2D
#define DATA_FORMAT  0x31
#define DATAX0       0x32
#define DATAY0       0x34
#define DATAZ0       0x36

File guitarFile;

/* ------------ I2C FUNCTIONS ------------ */
void writeTo(byte reg, byte val) {
  Wire.beginTransmission(ADXL345_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

int readAxis(byte reg) {
  Wire.beginTransmission(ADXL345_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);

  Wire.requestFrom(ADXL345_ADDR, 2);
  int val = Wire.read() | (Wire.read() << 8);
  return val;
}

/* ------------ PLAY NOTE ON ACTIVE BUZZER ------------ */
void playNote(int freq) {
  int delayTime = 1000000 / freq / 2; // microseconds for frequency
  for (int i = 0; i < freq / 2; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delayMicroseconds(delayTime);
    digitalWrite(BUZZER_PIN, LOW);
    delayMicroseconds(delayTime);
  }
}

/* ------------ WRITE DEFAULT TONES TO SD ------------ */
void writeGuitarNotes() {
  guitarFile = SD.open("guitar.txt", FILE_WRITE);
  if (guitarFile) {
    int notes[] = {329, 349, 392, 440, 494}; // E, F, G, A, B
    int numNotes = sizeof(notes) / sizeof(notes[0]);
    for (int i = 0; i < numNotes; i++) {
      guitarFile.println(notes[i]);
    }
    guitarFile.close();
    Serial.println("Guitar notes written to SD ✅");
  } else {
    Serial.println("Failed to open guitar.txt ❌");
  }
}

/* ------------ SETUP ------------ */
void setup() {
  Serial.begin(9600);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(SD_CS_PIN, OUTPUT);
  digitalWrite(SD_CS_PIN, HIGH); // release CS

  Wire.begin();

  // ADXL345 init
  writeTo(POWER_CTL, 0x08);   // measurement mode
  writeTo(DATA_FORMAT, 0x08); // full resolution

  // SD card init
  if (!SD.begin(SD_CS_PIN)) {
    Serial.println("SD Card FAILED ❌");
    while (1);
  }
  Serial.println("SD Card OK ✅");

  // Write default guitar notes
  writeGuitarNotes();
}

/* ------------ LOOP ------------ */
void loop() {
  int x = readAxis(DATAX0);
  int y = readAxis(DATAY0);

  // Map X-axis tilt to note index
  int noteIndex = 0;
  if (x < -150) noteIndex = 0;      // string E
  else if (x < -50) noteIndex = 1;  // string F
  else if (x < 50) noteIndex = 2;   // string G
  else if (x < 150) noteIndex = 3;  // string A
  else noteIndex = 4;               // string B

  // Map Y-axis tilt to intensity or play multiple strings if needed
  // For simplicity, we just use X-axis for note selection

  // Open guitar.txt and read note
  guitarFile = SD.open("guitar.txt");
  if (guitarFile) {
    int line = 0;
    int freq = 0;
    while (guitarFile.available()) {
      int val = guitarFile.readStringUntil('\n').toInt();
      if (line == noteIndex) {
        freq = val;
        break;
      }
      line++;
    }
    guitarFile.close();

    if (freq > 0) {
      playNote(freq);
    }
  }

  delay(150); // small debounce
}