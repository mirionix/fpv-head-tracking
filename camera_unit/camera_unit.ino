// FPV head tracking: unit on the aircraft
// Arduino Nano + nRF24L01 + pan and tilt servos under the camera
#include <SPI.h>
#include <RF24.h>
#include <Servo.h>

const uint8_t PIN_CE = 9, PIN_CSN = 10;
const uint8_t PIN_PAN = 5, PIN_TILT = 6;
const uint8_t RADIO_CHANNEL = 90;           // must match the head unit
const byte ADDRESS[6] = "HEAD1";            // must match the head unit
const int8_t PAN_DIR = 1, TILT_DIR = 1;     // set to -1 if an axis is reversed
const int PAN_LIMIT = 80, TILT_LIMIT = 45;  // degrees from the center
const float SMOOTH = 0.35;                  // 1 = no smoothing
const uint32_t FAILSAFE_MS = 1000;

struct Packet {
  int16_t pan;
  int16_t tilt;
};

RF24 radio(PIN_CE, PIN_CSN);
Servo panServo, tiltServo;
float pan = 0, tilt = 0, panTarget = 0, tiltTarget = 0;
uint32_t lastPacket = 0;

int toMicros(float deg) { return 1500 + deg * 1000.0 / 90.0; }

void setup() {
  Serial.begin(115200);
  panServo.attach(PIN_PAN, 500, 2500);
  tiltServo.attach(PIN_TILT, 500, 2500);
  panServo.writeMicroseconds(1500);
  tiltServo.writeMicroseconds(1500);

  if (!radio.begin()) {
    Serial.println(F("nRF24L01 not found, check the wiring"));
    while (true) {}
  }
  radio.setChannel(RADIO_CHANNEL);
  radio.setDataRate(RF24_250KBPS);
  radio.setPALevel(RF24_PA_LOW);
  radio.setAutoAck(false);
  radio.openReadingPipe(1, ADDRESS);
  radio.startListening();
}

void loop() {
  static uint32_t lastMove = 0;
  if (radio.available()) {
    Packet p;
    radio.read(&p, sizeof(p));
    lastPacket = millis();
    panTarget = constrain(PAN_DIR * p.pan / 10.0, -PAN_LIMIT, PAN_LIMIT);
    tiltTarget = constrain(TILT_DIR * p.tilt / 10.0, -TILT_LIMIT, TILT_LIMIT);
  }
  // Signal lost: the camera looks straight ahead.
  if (millis() - lastPacket > FAILSAFE_MS) panTarget = tiltTarget = 0;

  if (millis() - lastMove >= 20) {
    lastMove = millis();
    pan += (panTarget - pan) * SMOOTH;
    tilt += (tiltTarget - tilt) * SMOOTH;
    panServo.writeMicroseconds(toMicros(pan));
    tiltServo.writeMicroseconds(toMicros(tilt));
  }
}
