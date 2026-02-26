/*
   SOCCER ROBOT – DEBUG VERSION
   + SMOOTH SERVO
   + AUTO RETURN 30 DETIK
   + RETRY HOME GPS
*/

#include <TinyGPSPlus.h>
#include <ESP32Servo.h>

TinyGPSPlus gps;
HardwareSerial gpsSerial(2);
Servo servoScan;

////////////////////////////////////////
// PIN
////////////////////////////////////////

#define IN_1 27
#define IN_2 14
#define IN_3 32
#define IN_4 33

#define ENA 25
#define ENB 26

#define TRIG 21
#define ECHO 22
#define BUZZER 19
#define SERVO_PIN 15

////////////////////////////////////////
// GLOBAL
////////////////////////////////////////

double homeLat = 0.0;
double homeLng = 0.0;
bool homeSet = false;
bool returningHome = false;

unsigned long operationStartTime = 0;
const unsigned long OPERATION_DURATION = 30000;

unsigned long returnBeepTimer = 0;
const unsigned long RETURN_BEEP_INTERVAL = 1000;

unsigned long gpsWaitBeepTimer = 0;
const unsigned long GPS_WAIT_BEEP_INTERVAL = 3000;

const double HOME_ARRIVE_DISTANCE = 2.5;

int currentAngle = 90;

////////////////////////////////////////
// MOTOR
////////////////////////////////////////

void motorSpeed(int leftSpeed, int rightSpeed) {
  analogWrite(ENA, leftSpeed);
  analogWrite(ENB, rightSpeed);
}

void majuKanan() {
  Serial.println("MOTOR: MAJU KANAN");
  digitalWrite(IN_1, HIGH);
  digitalWrite(IN_2, LOW);
}
void majuKiri() {
  Serial.println("MOTOR: MAJU KIRI");
  digitalWrite(IN_3, HIGH);
  digitalWrite(IN_4, LOW);
}

void mundurKanan() {
  Serial.println("MOTOR: MUNDUR KANAN");
  digitalWrite(IN_1, LOW);
  digitalWrite(IN_2, HIGH);
}
void mundurKiri() {
  Serial.println("MOTOR: MUNDUR KIRI");
  digitalWrite(IN_3, LOW);
  digitalWrite(IN_4, HIGH);
}

void majuPelan() {
  Serial.println("MOTOR: MAJU PELAN");
  majuKanan();
  majuKiri();
  motorSpeed(130, 130);
}

void mundur() {
  Serial.println("MOTOR: MUNDUR");
  mundurKanan();
  mundurKiri();
  motorSpeed(130, 130);
}

void belokKiri() {
  Serial.println("MOTOR: BELOK KIRI");
  majuKanan();
  mundurKiri();
  motorSpeed(140, 140);
}

void belokKanan() {
  Serial.println("MOTOR: BELOK KANAN");
  majuKiri();
  mundurKanan();
  motorSpeed(140, 140);
}

void berhenti() {
  Serial.println("MOTOR: STOP");
  motorSpeed(0, 0);
  digitalWrite(IN_1, HIGH);
  digitalWrite(IN_2, HIGH);
  digitalWrite(IN_3, HIGH);
  digitalWrite(IN_4, HIGH);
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

// long bacaUltrasonik() {
//   digitalWrite(TRIG, LOW);
//   delayMicroseconds(2);
//   digitalWrite(TRIG, HIGH);
//   delayMicroseconds(10);
//   digitalWrite(TRIG, LOW);

//   long durasi = pulseIn(ECHO, HIGH);
//   long jarak = durasi * 0.034 / 2;

//   Serial.print("Ultrasonic: ");
//   Serial.print(jarak);
//   Serial.println(" cm");

//   return jarak;
// }

////////////////////////////////////////
//    ULTRASONIC RAW + FILTER AIR     //
////////////////////////////////////////

long bacaUltrasonikRaw() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  long durasi = pulseIn(ECHO, HIGH);
  long cm = durasi * 0.034 / 2;
  return cm;
}

long bacaUltrasonikFiltered() {
  long data[5];

  for (int i = 0; i < 5; i++) {
    data[i] = bacaUltrasonikRaw();
    delay(10);
  }

  // Sorting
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

  // Anti dinding bak
  if (median > 60) {
    beep(1000);   // beri tanda dinding
    return 999;
  }

  return median;
}

////////////////////////////////////////
// SERVO SMOOTH SCAN
////////////////////////////////////////

// long scan(int targetAngle) {

//   Serial.print("Servo ke: ");
//   Serial.println(targetAngle);

//   if (currentAngle < targetAngle) {
//     for (int a = currentAngle; a <= targetAngle; a += 3) {
//       servoScan.write(a);
//       delay(15);
//     }
//   } else {
//     for (int a = currentAngle; a >= targetAngle; a -= 3) {
//       servoScan.write(a);
//       delay(15);
//     }
//   }

//   currentAngle = targetAngle;

//   delay(500);
//   return bacaUltrasonik();
// }

////////////////////////////////////////
//           SERVO SCAN               //
////////////////////////////////////////

long scanKiri() {
  servoScan.write(130);
  delay(350);
  return bacaUltrasonikFiltered();
}

long scanTengah() {
  servoScan.write(90);
  delay(250);
  return bacaUltrasonikFiltered();
}

long scanKanan() {
  servoScan.write(50);
  delay(350);
  return bacaUltrasonikFiltered();
}

////////////////////////////////////////
// SET HOME
////////////////////////////////////////

void trySetHome() {

  if (homeSet) return;

  if (gps.location.isValid() &&
      gps.location.age() < 2000) {   // data fresh < 2 detik

    homeLat = gps.location.lat();
    homeLng = gps.location.lng();
    homeSet = true;

    Serial.println("HOME SET BERHASIL DI-LOCK!");
    Serial.print("Lat: "); Serial.println(homeLat, 6);
    Serial.print("Lng: "); Serial.println(homeLng, 6);

    beep(150);
    delay(200);
    beep(150);

    operationStartTime = millis();
  }
  else {

    if (millis() - gpsWaitBeepTimer > GPS_WAIT_BEEP_INTERVAL) {
      Serial.println("Menunggu GPS fix...");
      beep(50);
      gpsWaitBeepTimer = millis();
    }
  }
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
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, HIGH);

  servoScan.attach(SERVO_PIN);
  servoScan.write(90);

  ////////////////////////////////////////
  // 🔥 TEST ULTRASONIC
  ////////////////////////////////////////

  Serial.println("=== TEST ULTRASONIC ===");

  for (int i = 0; i < 5; i++) {

    long jarak = bacaUltrasonikFiltered();

    Serial.print("Baca ke-");
    Serial.print(i + 1);
    Serial.print(": ");
    Serial.print(jarak);
    Serial.println(" cm");

    delay(1000);
  }

   ////////////////////////////////////////
  // 🔥 TEST MOTOR SEBELUM OPERASI
  ////////////////////////////////////////

  Serial.println("TEST MOTOR MULAI");

  majuPelan();
  delay(3000);
  mundur();
  delay(3000);

  Serial.println("TEST MOTOR SELESAI");
  beep(200);
  delay(200);
  beep(200);

  Serial.println("Menunggu GPS fix...");
  
  while (!homeSet) {
    while (gpsSerial.available()) {
      gps.encode(gpsSerial.read());
    }
    trySetHome();
    Serial.print("Satellites: ");
    Serial.println(gps.satellites.value());
    delay(200); // biar nggak terlalu ngebut
  }

  Serial.println("SYSTEM START");
}

////////////////////////////////////////
// LOOP
////////////////////////////////////////

void loop() {

  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  Serial.println("----- LOOP -----");

  if (!homeSet) {
    trySetHome();
    berhenti();
    return;
  }

  if (!returningHome &&
      millis() - operationStartTime >= OPERATION_DURATION) {

    Serial.println("AUTO RETURN AKTIF!");
    returningHome = true;
  }

  ////////////////////////////////////////
  // MODE RETURN
  ////////////////////////////////////////

  if (returningHome) {

    double distanceToHome =
      TinyGPSPlus::distanceBetween(
        gps.location.lat(),
        gps.location.lng(),
        homeLat,
        homeLng
      );

    double courseToHome =
      TinyGPSPlus::courseTo(
        gps.location.lat(),
        gps.location.lng(),
        homeLat,
        homeLng
      );

    Serial.print("Distance to HOME: ");
    Serial.println(distanceToHome);

    if (millis() - returnBeepTimer > RETURN_BEEP_INTERVAL) {
      Serial.println("Beep return");
      beep(80);
      returnBeepTimer = millis();
    }

    if (distanceToHome < HOME_ARRIVE_DISTANCE) {

      Serial.println("SAMPAI HOME!");

      berhenti();
      beep(3000);
      delay(60000);

      while (true) {
        berhenti();
      }
    }

    double currentCourse = gps.course.deg();
    double selisih = courseToHome - currentCourse;

    if (selisih > 180) selisih -= 360;
    if (selisih < -180) selisih += 360;

    Serial.print("Heading Error: ");
    Serial.println(selisih);

    if (abs(selisih) < 10) {
      majuPelan();
    }
    else if (selisih > 0) {
      belokKanan();
    }
    else {
      belokKiri();
    }

    return;
  }

  ////////////////////////////////////////
  // MODE NORMAL
  ////////////////////////////////////////

  Serial.println("MODE: NORMAL");

  // long kiri = scan(130);
  // long tengah = scan(90);
  // long kanan = scan(50);

  long kiri = scanKiri();
  long tengah = scanTengah();
  long kanan = scanKanan();

  Serial.print("Kiri: "); Serial.print(kiri);
  Serial.print(" | Tengah: "); Serial.print(tengah);
  Serial.print(" | Kanan: "); Serial.println(kanan);

  long minJarak = min(kiri, min(tengah, kanan));

  if (minJarak > 40) {
    Serial.println("Jalan Maju");
    majuPelan();
  }
  else if (minJarak == kiri) {
    belokKiri();
  }
  else if (minJarak == kanan) {
    belokKanan();
  }
  else {
    berhenti();
  }

  delay(80);
}