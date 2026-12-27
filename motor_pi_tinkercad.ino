// Optical Tachometer & Closed-Loop DC Motor Speed Regulator (Tinkercad Version)
// Board: Arduino Uno (ATmega328P)
// D2 (INT0) = Encoder Output A | D9 = PWM (analogWrite for Tinkercad)
// D7/D8     = L293D Direction  | A0 = Target RPM Potentiometer

const uint8_t PIN_SENSOR = 2;   // INT0 hardware interrupt (Encoder Output A)
const uint8_t PIN_PWM    = 9;   // PWM output (L293D Enable 1,2)
const uint8_t PIN_IN1    = 7;   // L293D Input 1
const uint8_t PIN_IN2    = 8;   // L293D Input 2
const uint8_t PIN_POT    = A0;  // Target RPM potentiometer

// Tinkercad Encoder & Motor Parameters
// Adjust SLOTS_PER_REV until Serial Measured_RPM matches the Tinkercad motor label
const float SLOTS_PER_REV = 140.0;
const float MAX_RPM       = 416.0;  // Matches your Tinkercad motor rating

// Timing
const unsigned long SAMPLE_MS = 100;  // 10 Hz control loop
const float DT = SAMPLE_MS / 1000.0;

// PI Tuning Gains (starting values for Tinkercad simulation)
float Kp = 0.5;
float Ki = 3.0;

// Control Variables
volatile unsigned long pulseCount = 0;
unsigned long lastTime = 0;
float integralSum = 0.0;
float measuredRPM = 0.0;
float setpointRPM = 0.0;
int   pwmOutput   = 0;

// Logical max duty cycle (mapped down to 0-255 for analogWrite in Tinkercad)
const uint16_t PWM_TOP = 799;

// INT0 Interrupt Service Routine
void onEncoderPulse() {
  pulseCount++;
}

void setMotorDuty(int duty) {
  if (duty < 0)       duty = 0;
  if (duty > PWM_TOP) duty = PWM_TOP;
  analogWrite(PIN_PWM, map(duty, 0, PWM_TOP, 0, 255));
}

void setup() {
  Serial.begin(115200);

  // Set forward direction on L293D
  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);
  digitalWrite(PIN_IN1, HIGH);
  digitalWrite(PIN_IN2, LOW);

  // Configure PWM pin
  pinMode(PIN_PWM, OUTPUT);
  analogWrite(PIN_PWM, 0); // Start with motor off

  // Configure encoder input on INT0 (Pin 2)
  pinMode(PIN_SENSOR, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_SENSOR), onEncoderPulse, FALLING);

  lastTime = millis();
  Serial.println("Setpoint,Measured_RPM,PWM");
}

void loop() {
  unsigned long now = millis();
  if (now - lastTime >= SAMPLE_MS) {
    lastTime = now;

    // 1. Atomically read and reset pulse count
    noInterrupts();
    unsigned long pulses = pulseCount;
    pulseCount = 0;
    interrupts();

    // 2. Calculate RPM
    measuredRPM = (pulses / SLOTS_PER_REV) * (60.0 / DT);

    // 3. Read target RPM from potentiometer (0 to MAX_RPM)
    int potRaw = analogRead(PIN_POT);
    setpointRPM = (potRaw / 1023.0) * MAX_RPM;

    // Stop motor cleanly if setpoint is near zero
    if (setpointRPM < 20.0) {
      integralSum = 0.0;
      pwmOutput = 0;
      setMotorDuty(0);
    } else {
      // 4. PI Controller with anti-windup
      float error = setpointRPM - measuredRPM;
      integralSum += error * DT;

      float maxIntegral = (float)PWM_TOP / Ki;
      if (integralSum > maxIntegral) integralSum = maxIntegral;
      if (integralSum < 0.0)         integralSum = 0.0;

      float output = (Kp * error) + (Ki * integralSum);
      pwmOutput = (int)output;

      if (pwmOutput < 0)       pwmOutput = 0;
      if (pwmOutput > PWM_TOP) pwmOutput = PWM_TOP;

      setMotorDuty(pwmOutput);
    }

    // 5. Output telemetry for Serial Monitor / Plotter
    Serial.print(setpointRPM);
    Serial.print(",");
    Serial.print(measuredRPM);
    Serial.print(",");
    Serial.println(pwmOutput);
  }
}
