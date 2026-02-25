/*
   SOCCER ROBOT – AUTO SCOOP + SERVO SCAN
   ANTI DINDING BAK + ULTRASONIC FILTER PERMUKAAN AIR
*/

#include <TinyGPSPlus.h>
#include <ESP32Servo.h>

TinyGPSPlus gps;
HardwareSerial gpsSerial(2);
Servo servoScan;

////////////////////////////////////////
// PIN SETUP
////////////////////////////////////////

#define IN_1 27
#define IN_2 14
#define IN_3 32
#define IN_4 33

#define TRIG 5
#define ECHO 18
#define BUZZER 19
#define SERVO_PIN 15

////////////////////////////////////////
// BUZZER TIMER
////////////////////////////////////////

unsigned long lastBeep = 0;
const unsigned long BUZZ_INTERVAL = 5000; // 5 detik

////////////////////////////////////////
// MOTOR
////////////////////////////////////////

void majuCepat() {
  digitalWrite(IN_1, HIGH);
  digitalWrite(IN_2, LOW);
  digitalWrite(IN_3, LOW);
  digitalWrite(IN_4, HIGH);
}

void majuPelan() {
  digitalWrite(IN_1, HIGH);
  digitalWrite(IN_2, LOW);
  digitalWrite(IN_3, LOW);
  digitalWrite(IN_4, HIGH);
  delay(10);
}

void belokKiri() {
  digitalWrite(IN_1, LOW);
  digitalWrite(IN_2, HIGH);
  digitalWrite(IN_3, LOW);
  digitalWrite(IN_4, HIGH);
}

void belokKanan() {
  digitalWrite(IN_1, HIGH);
  digitalWrite(IN_2, LOW);
  digitalWrite(IN_3, HIGH);
  digitalWrite(IN_4, LOW);
}

void mundurSedikit() {
  digitalWrite(IN_1, LOW);
  digitalWrite(IN_2, HIGH);
  digitalWrite(IN_3, HIGH);
  digitalWrite(IN_4, LOW);
  delay(300);
}

void berhenti() {
  digitalWrite(IN_1, LOW);
  digitalWrite(IN_2, LOW);
  digitalWrite(IN_3, LOW);
  digitalWrite(IN_4, LOW);
}

////////////////////////////////////////
// BUZZER
////////////////////////////////////////

void beep(int dur = 100) {
  digitalWrite(BUZZER, LOW);
  delay(dur);
  digitalWrite(BUZZER, HIGH);
}

////////////////////////////////////////
// ULTRASONIC
////////////////////////////////////////

long bacaUltrasonikRaw() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  long durasi = pulseIn(ECHO, HIGH);
  return durasi * 0.034 / 2;
}

long bacaUltrasonikFiltered() {
  long data[5];

  for (int i = 0; i < 5; i++) {
    data[i] = bacaUltrasonikRaw();
    delay(10);
  }

  for (int i = 0; i < 4; i++) {
    for (int j = i + 1; j < 5; j++) {
      if (data[j] < data[i]) {
        long tmp = data[i];
        data[i] = data[j];
        data[j] = tmp;
      }
    }
  }

  long median = data[2];

  if (median > 60) {
    return 999;
  }

  return median;
}

////////////////////////////////////////
// SERVO SCAN
////////////////////////////////////////

long scanKiri() {
  servoScan.write(130);
  delay(300);
  return bacaUltrasonikFiltered();
}

long scanTengah() {
  servoScan.write(90);
  delay(250);
  return bacaUltrasonikFiltered();
}

long scanKanan() {
  servoScan.write(50);
  delay(300);
  return bacaUltrasonikFiltered();
}

////////////////////////////////////////
// SETUP
////////////////////////////////////////

void setup() {

  Serial.begin(9600);
  gpsSerial.begin(9600);

  pinMode(IN_1, OUTPUT);
  pinMode(IN_2, OUTPUT);
  pinMode(IN_3, OUTPUT);
  pinMode(IN_4, OUTPUT);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);

  servoScan.attach(SERVO_PIN);
  servoScan.write(90);

  // 🔊 INIT BEEP 3x
  for (int i = 0; i < 3; i++) {
    beep(150);
    delay(200);
  }
}

////////////////////////////////////////
// LOOP
////////////////////////////////////////

void loop() {

  // GPS update
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  // 🔊 Beep tiap 5 detik (operasional)
  if (millis() - lastBeep > BUZZ_INTERVAL) {
    beep(80);
    lastBeep = millis();
  }

  long kiri = scanKiri();
  long tengah = scanTengah();
  long kanan = scanKanan();

  Serial.print("Kiri: ");   Serial.print(kiri);
  Serial.print(" | Tengah: "); Serial.print(tengah);
  Serial.print(" | Kanan: ");  Serial.println(kanan);

  long minJarak = min(kiri, min(tengah, kanan));

  if (minJarak > 40) {
    majuCepat();
    return;
  }

  if (minJarak == kiri) {
    belokKiri();
    delay(200);
  }
  else if (minJarak == kanan) {
    belokKanan();
    delay(200);
  }
  else {
    if (tengah > 20) {
      majuCepat();
    }
    else if (tengah > 10) {
      majuPelan();
    }
    else {
      majuPelan();
      delay(500);
      mundurSedikit();
      berhenti();
      delay(500);
    }
  }

  delay(60);
}