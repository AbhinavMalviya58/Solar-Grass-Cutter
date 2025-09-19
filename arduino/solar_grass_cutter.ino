/*
  Solar Grass Cutter - Arduino Sketch
  File: arduino/solar_grass_cutter.ino

  Features:
  
  - Control rover (2 DC drive motors) and blade motor
  - Remote control via Bluetooth (HC-05 / HC-06)
  - Read battery voltage (for display/monitoring)
  - Emergency stop and blade on/off toggle
  - Simple obstacle avoidance hook (optional ultrasonic sensor)

  Commands (via Bluetooth or Serial monitor):
    'F' -> Forward
    'B' -> Backward
    'L' -> Turn Left
    'R' -> Turn Right
    'S' -> Stop
    'C' -> Toggle Cutter Blade (on/off)
    'E' -> Emergency Stop (all off)
    'V' -> Send battery voltage
    'A' -> Auto (placeholder - not implemented)
*/

#define DEBUG true

// --- Motor driver pins (example using two H-bridge channels) ---
// Left motor
const int L_IN1 = 2;
const int L_IN2 = 3;
const int L_PWM = 5; // PWM pin for left motor speed

// Right motor
const int R_IN1 = 4;
const int R_IN2 = 7;
const int R_PWM = 6; // PWM pin for right motor speed

// Blade motor (driven via transistor/MOSFET, PWM to control speed)
const int BLADE_PWM = 9;
bool bladeOn = false;
const int BLADE_SPEED = 200; // 0-255

// Battery voltage sensing
const int VBAT_PIN = A0;
const float VOLTAGE_DIVIDER_RATIO = 2.0; // e.g., R1 = R2 -> ratio 2.0
const float ADC_REF = 5.0;
const int ADC_RES = 1023;

// Bluetooth serial (using hardware Serial for many boards)
// If using SoftwareSerial, change accordingly.
#define BT Serial

// Optional ultrasonic (HC-SR04) pins for obstacle detection (placeholder)
const int US_TRIG = 10;
const int US_ECHO = 11;
long lastUltrasonicMillis = 0;
const long ULTRASONIC_INTERVAL = 200; // ms

// Motor speed default
int driveSpeed = 200; // 0-255

// Utility
void setLeftMotor(int speed)
{
    if (speed > 0)
    {
        digitalWrite(L_IN1, HIGH);
        digitalWrite(L_IN2, LOW);
        analogWrite(L_PWM, speed);
    }
    else if (speed < 0)
    {
        digitalWrite(L_IN1, LOW);
        digitalWrite(L_IN2, HIGH);
        analogWrite(L_PWM, -speed);
    }
    else
    {
        digitalWrite(L_IN1, LOW);
        digitalWrite(L_IN2, LOW);
        analogWrite(L_PWM, 0);
    }
}

void setRightMotor(int speed)
{
    if (speed > 0)
    {
        digitalWrite(R_IN1, HIGH);
        digitalWrite(R_IN2, LOW);
        analogWrite(R_PWM, speed);
    }
    else if (speed < 0)
    {
        digitalWrite(R_IN1, LOW);
        digitalWrite(R_IN2, HIGH);
        analogWrite(R_PWM, -speed);
    }
    else
    {
        digitalWrite(R_IN1, LOW);
        digitalWrite(R_IN2, LOW);
        analogWrite(R_PWM, 0);
    }
}

void driveForward(int speed)
{
    setLeftMotor(speed);
    setRightMotor(speed);
}

void driveBackward(int speed)
{
    setLeftMotor(-speed);
    setRightMotor(-speed);
}

void turnLeft(int speed)
{
    setLeftMotor(-speed / 2);
    setRightMotor(speed / 2);
}

void turnRight(int speed)
{
    setLeftMotor(speed / 2);
    setRightMotor(-speed / 2);
}

void stopAll()
{
    setLeftMotor(0);
    setRightMotor(0);
    analogWrite(BLADE_PWM, 0);
}

void toggleBlade()
{
    bladeOn = !bladeOn;
    if (bladeOn)
        analogWrite(BLADE_PWM, BLADE_SPEED);
    else
        analogWrite(BLADE_PWM, 0);
}

float readBatteryVoltage()
{
    int raw = analogRead(VBAT_PIN);
    float volts = (raw * ADC_REF) / ADC_RES;      // measured at analog pin
    float actual = volts * VOLTAGE_DIVIDER_RATIO; // account voltage divider
    return actual;
}

void setup()
{
    // pins
    pinMode(L_IN1, OUTPUT);
    pinMode(L_IN2, OUTPUT);
    pinMode(L_PWM, OUTPUT);

    pinMode(R_IN1, OUTPUT);
    pinMode(R_IN2, OUTPUT);
    pinMode(R_PWM, OUTPUT);

    pinMode(BLADE_PWM, OUTPUT);

    pinMode(VBAT_PIN, INPUT);

    // ultrasonic pins optional
    pinMode(US_TRIG, OUTPUT);
    pinMode(US_ECHO, INPUT);

    // start serial / bluetooth
    BT.begin(9600);
    if (DEBUG)
    {
        Serial.begin(115200);
        Serial.println("Solar Grass Cutter Arduino starting...");
    }

    // ensure everything is off
    stopAll();
    bladeOn = false;
}

void loop()
{
    // handle incoming BT/Serial commands
    if (BT.available())
    {
        char c = BT.read();
        handleCommand(c);
        if (DEBUG)
        {
            Serial.print("Cmd received: ");
            Serial.println(c);
        }
    }

    // also handle USB serial commands (for debugging)
    if (Serial.available())
    {
        char c = Serial.read();
        handleCommand(c);
    }

    // optional periodic battery reporting (if needed)
    static unsigned long lastReport = 0;
    if (millis() - lastReport > 5000)
    { // every 5s
        float v = readBatteryVoltage();
        // send to BT/Serial for monitoring
        BT.print("V:");
        BT.println(v);
        if (DEBUG)
        {
            Serial.print("Battery: ");
            Serial.print(v);
            Serial.println(" V");
        }
        lastReport = millis();
    }

    // optional ultrasonic check (simple obstacle detect - placeholder)
    if (millis() - lastUltrasonicMillis > ULTRASONIC_INTERVAL)
    {
        lastUltrasonicMillis = millis();
        long dist = readUltrasonic();
        if (dist > 0 && dist < 20)
        { // less than 20 cm -> obstacle
            // stop as safety
            stopAll();
            if (DEBUG)
            {
                Serial.print("Obstacle! dist=");
                Serial.println(dist);
            }
            BT.println("OBSTACLE");
        }
    }
}

// Handle single-character commands
void handleCommand(char c)
{
    switch (c)
    {
    case 'F': // forward
    case 'f':
        driveForward(driveSpeed);
        break;
    case 'B':
    case 'b':
        driveBackward(driveSpeed);
        break;
    case 'L':
    case 'l':
        turnLeft(driveSpeed);
        break;
    case 'R':
    case 'r':
        turnRight(driveSpeed);
        break;
    case 'S':
    case 's':
        stopAll();
        break;
    case 'C':
    case 'c':
        toggleBlade();
        break;
    case 'E':
    case 'e':
        // emergency stop - disable everything
        bladeOn = false;
        stopAll();
        break;
    case 'V':
    case 'v':
    {
        float v = readBatteryVoltage();
        BT.print("BatteryVoltage:");
        BT.println(v);
        if (DEBUG)
        {
            Serial.print("BatteryVoltage:");
            Serial.println(v);
        }
        break;
    }
    case '+': // increase speed
        driveSpeed = min(255, driveSpeed + 20);
        break;
    case '-': // decrease speed
        driveSpeed = max(60, driveSpeed - 20);
        break;
    case 'A': // placeholder for Auto mode
    case 'a':
        // Not implemented in this sketch; could be expanded
        BT.println("AUTO_NOT_IMPL");
        break;
    default:
        // ignore or echo
        break;
    }
}

// Ultrasonic distance (cm). returns -1 on error.
long readUltrasonic()
{
    // send trigger pulse
    digitalWrite(US_TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(US_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(US_TRIG, LOW);

    long duration = pulseIn(US_ECHO, HIGH, 30000); // timeout 30ms
    if (duration == 0)
        return -1;
    long distanceCm = duration / 58; // typical conversion
    return distanceCm;
}
