// FPV head tracking: unit on the goggles
// Arduino Nano + MPU6050 + nRF24L01
#include <SPI.h>
#include <Wire.h>
#include <RF24.h>

const uint8_t PIN_CE = 9, PIN_CSN = 10;
const uint8_t PIN_RECENTER = 2;             // button to GND: look straight ahead
const uint8_t MPU = 0x68;
const uint8_t RADIO_CHANNEL = 90;           // must match the camera unit
const byte ADDRESS[6] = "HEAD1";            // must match the camera unit
const float GYRO_LSB = 65.5;                // +-500 deg/s range
const float YAW_DEADBAND = 0.6;             // deg/s, slows the yaw drift

struct Packet {
  int16_t pan;      // tenths of a degree
  int16_t tilt;     // tenths of a degree
};

RF24 radio(PIN_CE, PIN_CSN);
float biasY = 0, biasZ = 0, pan = 0, pitch = 0, pitchZero = 0;
uint32_t lastMicros = 0;

void writeReg(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(MPU);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

int16_t readWord() {
  uint8_t hi = Wire.read();
  uint8_t lo = Wire.read();
  return (int16_t)((hi << 8) | lo);
}

bool readImu(float &ax, float &ay, float &az, float &gy, float &gz) {
  Wire.beginTransmission(MPU);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU, (uint8_t)14) != 14) return false;
  ax = readWord(); ay = readWord(); az = readWord();
  readWord();                               // temperature
  readWord();                               // gyro X
  gy = readWord() / GYRO_LSB;
  gz = readWord() / GYRO_LSB;
  return true;
}

float accelPitch(float ax, float ay, float az) {
  return atan2(-ax, sqrt(ay * ay + az * az)) * RAD_TO_DEG;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_RECENTER, INPUT_PULLUP);
  Wire.begin();
  Wire.setClock(400000);
  writeReg(0x6B, 0x00);                     // wake up
  writeReg(0x1B, 0x08);                     // gyro +-500 deg/s
  writeReg(0x1A, 0x03);                     // low-pass filter, 42 Hz
  delay(100);

  // Keep the goggles still for about 2 seconds here.
  float ax, ay, az, gy, gz;
  int good = 0;
  for (int i = 0; i < 500; i++) {
    if (readImu(ax, ay, az, gy, gz)) {
      biasY += gy; biasZ += gz; pitch += accelPitch(ax, ay, az); good++;
    }
    delay(4);
  }
  if (good < 400) {
    Serial.println(F("MPU6050 not found, check the wiring"));
    while (true) {}
  }
  biasY /= good; biasZ /= good; pitch /= good;
  pitchZero = pitch;

  if (!radio.begin()) {
    Serial.println(F("nRF24L01 not found, check the wiring"));
    while (true) {}
  }
  radio.setChannel(RADIO_CHANNEL);
  radio.setDataRate(RF24_250KBPS);
  radio.setPALevel(RF24_PA_LOW);
  radio.setAutoAck(false);
  radio.openWritingPipe(ADDRESS);
  radio.stopListening();
  lastMicros = micros();
}

void loop() {
  static uint32_t lastSend = 0;
  float ax, ay, az, gy, gz;
  if (!readImu(ax, ay, az, gy, gz)) return;

  uint32_t now = micros();
  float dt = (now - lastMicros) * 1e-6;
  lastMicros = now;

  gy -= biasY;
  gz -= biasZ;
  if (fabs(gz) < YAW_DEADBAND) gz = 0;

  // The gyro is fast, the accelerometer removes the slow drift of the pitch.
  float k = 0.5 / (0.5 + dt);
  pitch = k * (pitch + gy * dt) + (1 - k) * accelPitch(ax, ay, az);
  pan = constrain(pan + gz * dt, -90.0, 90.0);

  if (digitalRead(PIN_RECENTER) == LOW) { pan = 0; pitchZero = pitch; }

  if (millis() - lastSend >= 20) {          // 50 packets per second
    lastSend = millis();
    Packet p;
    p.pan = pan * 10;
    p.tilt = constrain(pitch - pitchZero, -90.0, 90.0) * 10;
    radio.write(&p, sizeof(p));
  }
}
