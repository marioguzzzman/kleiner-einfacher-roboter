/*
 * LEG MAP: which channel drives which leg, and which way is "+"
 * =============================================================
 * PCA9685 + 4 servos only. Moves ONE channel at a time, ONE direction only,
 * and holds it so you can see it.
 *
 * For each channel the Serial Monitor (115200) prints e.g.
 *     ch2 -> + (hold 3 s)
 * Watch the robot and write down:
 *     ch2 = which leg  (FL / FR / BL / BR, front = HC-SR04 side)
 *           which way  (leg swings FORWARD or BACK)
 *
 * Serial commands (optional, type and press Enter):
 *     0..3   repeat only that channel (good for double-checking)
 *     a      back to cycling all four
 *
 * Wiring (v4a board): PCA9685 SDA -> GPIO6, SCL -> GPIO7, address 0x40,
 * VCC 3.3 V, V+ 5 V, OE unconnected (onboard pulldown enables outputs).
 */

#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

#define PIN_SDA 6
#define PIN_SCL 7

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);
#define SERVO_FREQ 50

#define CENTER  307   // ~1.5 ms, same as motors_only
#define OFFSET   90   // "+" position = CENTER + OFFSET, clearly visible but not extreme
#define HOLD_MS 3000  // time the leg stays at "+"
#define REST_MS 2000  // pause at center before the next channel

int onlyChannel = -1;  // -1 = cycle all, 0..3 = repeat one channel

void centerAll() {
  for (int ch = 0; ch < 4; ch++) pwm.setPWM(ch, 0, CENTER);
}

void readSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c >= '0' && c <= '3') {
      onlyChannel = c - '0';
      Serial.print("\n[repeating only ch"); Serial.print(onlyChannel); Serial.println("]");
    } else if (c == 'a' || c == 'A') {
      onlyChannel = -1;
      Serial.println("\n[cycling all channels]");
    }
  }
}

void testChannel(int ch) {
  Serial.print("ch"); Serial.print(ch); Serial.print(" -> + (hold ");
  Serial.print(HOLD_MS / 1000); Serial.println(" s)");
  pwm.setPWM(ch, 0, CENTER + OFFSET);
  delay(HOLD_MS);
  pwm.setPWM(ch, 0, CENTER);
  Serial.println("     back to center");
  delay(REST_MS);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== LEG MAP ===");
  Serial.println("For each channel note: which leg (FL/FR/BL/BR) and FORWARD or BACK.");
  Serial.println("Type 0-3 to repeat one channel, 'a' to cycle all.\n");

  Wire.begin(PIN_SDA, PIN_SCL);
  pwm.begin();
  pwm.setPWMFreq(SERVO_FREQ);

  centerAll();
  Serial.println("All centered. Starting in 3 s...\n");
  delay(3000);
}

void loop() {
  readSerial();
  if (onlyChannel >= 0) {
    testChannel(onlyChannel);
    return;
  }
  for (int ch = 0; ch < 4; ch++) {
    readSerial();
    if (onlyChannel >= 0) return;
    testChannel(ch);
  }
  Serial.println("--- round done, next round in 3 s ---\n");
  delay(3000);
}
