#include <Servo.h>
#include <SoftwareSerial.h>
#include <TinyGPS++.h>
#include <SimpleTimer.h>

// --- Motor Driver Pins (L298N) ---
#define IN1 2
#define IN2 4
#define IN3 7
#define IN4 8

// --- Servo Pins ---
#define SERVO_PLOUGH_PIN 3
#define SERVO_SEEDING_PIN 6
#define SERVO_SOWING_PIN 5

// --- Soil Sensor ---
#define SOIL_SENSOR_PIN A0
const int dryThreshold = 500;

// --- Pump Relay ---
#define PUMP_RELAY_PIN 13

// --- Servo Motors ---
Servo servoPlough;
Servo servoSeeding;
Servo servoSowing;

// --- GSM and GPS Serial ---
SoftwareSerial gsm(11, 12);       // GSM TX, RX
SoftwareSerial gpsSerial(9, 10);  // GPS TX, RX
TinyGPSPlus gps;

// --- Timer ---
SimpleTimer timer;

void setup() {
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(PUMP_RELAY_PIN, OUTPUT);
  digitalWrite(PUMP_RELAY_PIN, LOW);
//
//  servoPlough.attach(SERVO_PLOUGH_PIN);
//  servoSeeding.attach(SERVO_SEEDING_PIN);
//  servoSowing.attach(SERVO_SOWING_PIN);

//  servoPlough.write(90);
//  servoSeeding.write(0);
//  servoSowing.write(90);

  Serial.begin(9600);
  gsm.begin(9600);
  gpsSerial.begin(9600);

  Serial.println("System Initialized.");

  // Check soil every 10 seconds
  timer.setInterval(5000L, checkSoilMoisture);
}

void loop() {
  updateGPS();
  handleVoiceCommand();
  timer.run();
}

// --- Motor Controls ---
void moveForward() {
  
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void moveBackward() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
}

void turnLeft() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void turnRight() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
}

void stopMotors() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  servoPlough.write(90);  // Return to neutral
  servoSeeding.write(120);  // Return to rest`
  servoSowing.write(90);  // Return to rest 
  delay(1000);
  servoSeeding.detach();  // Stop driving the servo  
  servoPlough.detach();   // Stop driving the servo     
  servoSowing.detach();  // Stop driving the servo                
}

void performPloughing() {
  servoPlough.attach(SERVO_PLOUGH_PIN);
  servoPlough.write(180);
//  delay(1000);
 
}

void performSeeding() {
  servoSeeding.attach(SERVO_SEEDING_PIN);
  servoSeeding.write(90);
 
  delay(500);
  
}

void performSowing() {
  servoSowing.attach(SERVO_SOWING_PIN);
  servoSowing.write(0);
 delay(500);
}

// --- Voice Commands using switch-case ---
void handleVoiceCommand() {
  if (Serial.available()) {
    char cmd = Serial.read();  // Read single character
    Serial.println(cmd);
    switch (cmd) {
      case 'F':
        moveForward();
        break;
      case 'B':
        moveBackward();
        break;
      case 'L':
        turnLeft();
        break;
      case 'R':
        turnRight();
        break;
      case 'S':
        stopMotors();
        break;
      case '1':
        performPloughing();
        break;
      case '2':
        performSeeding();
        break;
      case '3':
        performSowing();
        break;
      default:
        Serial.println("Unknown command: ");
        
        break;
    }
  }
}
// --- Convert command String to a simple int code ---
int commandHash(String cmd) {
  if (cmd == "forward") return 1;
  if (cmd == "backward") return 2;
  if (cmd == "left") return 3;
  if (cmd == "right") return 4;
  if (cmd == "stop vehicle") return 5;
  if (cmd == "cultivate") return 6;
  if (cmd == "seeding") return 7;
  if (cmd == "planting") return 8;
  return 0;
}

// --- Soil Moisture Check ---
void checkSoilMoisture() {
  int moisture = analogRead(SOIL_SENSOR_PIN);
  Serial.print("Soil Moisture: ");
  Serial.println(moisture);

  if (moisture > dryThreshold) {
    digitalWrite(PUMP_RELAY_PIN, HIGH);
    String gpsLink = getGoogleMapsLink();
    sendSMS("Alert: Soil is dry. Pump turned ON.\n" + gpsLink);
  } else {
    digitalWrite(PUMP_RELAY_PIN, LOW);
  }
}

// --- Send SMS ---
void sendSMS(String message) {
  gsm.println("AT+CMGF=1");
  delay(1000);
  gsm.println("AT+CMGS=\"+918904197817\"");  // Your number
  delay(1000);
  gsm.print(message);
  delay(500);
  gsm.write(26);
  delay(5000);
  Serial.println("SMS sent.");
}

// --- GPS Handling ---
void updateGPS() {
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }
}

String getGoogleMapsLink() {
  if (gps.location.isValid()) {
    float lat = gps.location.lat();
    float lon = gps.location.lng();
    return "https://www.google.com/maps?q=" + String(lat, 6) + "," + String(lon, 6);
  }
 
}
