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

File tuneFile;

/* ------------ I2C WRITE ------------ */
void writeTo(byte reg, byte val) {
  Wire.beginTransmission(ADXL345_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

/* ------------ READ X AXIS ------------ */
int readAxis(byte reg) {
  Wire.beginTransmission(ADXL345_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);

  Wire.requestFrom(ADXL345_ADDR, 2);
  int val = Wire.read() | (Wire.read() << 8);
  return val;
}

/* ------------ PLAY NOTE ------------ */
void playNote(int freq) {
  // Active buzzer → use delay to simulate pitch
  int delayTime = 1000000 / freq / 2;  // microseconds
  for (int i = 0; i < freq / 2; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delayMicroseconds(delayTime);
    digitalWrite(BUZZER_PIN, LOW);
    delayMicroseconds(delayTime);
  }
}

/* ------------ PLAY TUNE FROM SD ------------ */
void playTune() {
  tuneFile = SD.open("guitar.txt");
  if (!tuneFile) return;

  while (tuneFile.available()) {
    int freq = tuneFile.readStringUntil('\n').toInt();
    if (freq > 0) playNote(freq);
    delay(50);  // short pause between notes
  }

  tuneFile.close();
}

/* ------------ SETUP ------------ */
void setup() {
  Serial.begin(9600);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(SD_CS_PIN, OUTPUT);
  digitalWrite(SD_CS_PIN, HIGH);  // release CS

  Wire.begin();

  // ADXL345 init
  writeTo(POWER_CTL, 0x08);   // measurement mode
  writeTo(DATA_FORMAT, 0x08); // full resolution

  // SD init
  if (!SD.begin(SD_CS_PIN)) {
    Serial.println("SD Card FAILED ");
    while (1);
  }

  Serial.println("Air Guitar Ready ");
}

/* ------------ LOOP ------------ */
void loop() {
  int x = readAxis(DATAX0);
  int y = readAxis(DATAY0);

  // Tilt LEFT → play tune
  if (x < -150) {
    Serial.println("Left Tilt → Playing Tune");
    playTune();
    delay(1000); // prevent retrigger
  }
  // Tilt RIGHT → play tune
  else if (x > 150) {
    Serial.println("Right Tilt → Playing Tune");
    playTune();
    delay(1000);
  }
  else {
    digitalWrite(BUZZER_PIN, LOW);  // flat → no sound
  }

  delay(200);
}