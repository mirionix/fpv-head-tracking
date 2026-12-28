# FPV Head Tracking

The camera on the aircraft turns when the pilot turns their head.

![Head tracking test with the pan and tilt camera and the goggles unit](head-tracking.jpg)

## How it works

1. An MPU6050 motion sensor on the FPV goggles measures the head movement.
2. An Arduino Nano turns it into pan and tilt angles.
3. The angles go over a 2.4 GHz radio link 50 times per second.
4. A second Arduino Nano moves two servos under the camera.

If the signal is lost for one second, the camera returns to the center.

## Code

| Sketch | Runs on |
|---|---|
| [`head_unit`](head_unit/head_unit.ino) | The goggles |
| [`camera_unit`](camera_unit/camera_unit.ino) | The aircraft |

Install the **RF24** and **Servo** libraries in the Arduino IDE, then upload each sketch to its own Nano.

> The sketches were written for this repository. They compile for the Arduino Nano, but they have not been tested on the hardware in the photos yet. Check the pins against your own wiring first.

## Wiring

| Part | Arduino Nano pins |
|---|---|
| nRF24L01 (both units) | CE D9, CSN D10, SCK D13, MOSI D11, MISO D12 |
| MPU6050 (goggles) | SDA A4, SCL A5 |
| Recenter button (goggles) | D2 to GND |
| Pan servo, tilt servo (aircraft) | D5, D6 |

The nRF24L01 runs on **3.3 V**. Use an adapter board with its own regulator if you power it from 5 V. Give the servos a separate 5 V supply and connect all grounds.

## First start

1. Mount the MPU6050 flat, with X pointing forward and Z pointing up.
2. Keep the goggles still for two seconds after power on. The gyro calibrates itself.
3. Look straight ahead and press the button to set the center.
4. If an axis moves the wrong way, change `PAN_DIR` or `TILT_DIR` to `-1`.

The MPU6050 has no compass, so the pan angle drifts slowly. Press the button to center it again.

## Video

[Head tracking system on YouTube](https://www.youtube.com/shorts/hPlvvmi2QcA)

## Azərbaycanca

Pilot başını çevirəndə təyyarədəki kamera da çevrilir. Eynəkdəki MPU6050 sensoru hərəkəti ölçür, radio ilə göndərir, təyyarədəki Arduino isə iki servo ilə kameranı döndərir.
