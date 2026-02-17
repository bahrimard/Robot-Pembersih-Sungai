/*
   SOCCER ROBOT – AUTO SCOOP + SERVO SCAN
   ANTI DINDING BAK + ULTRASONIC FILTER PERMUKAAN AIR
*/

#include <TinyGPSPlus.h>

TinyGPSPlus gps;
HardwareSerial gpsSerial(2);

////////////////////////////////////////
//               PIN SETUP            //
////////////////////////////////////////

#define IN_1 27
#define IN_2 14
#define IN_3 32
#define IN_4 33

#define TRIG 5
#define ECHO 18

#define BUZZER 19   // Buzzer pin

////////////////////////////////////////
//             SERVO SETUP            //
////////////////////////////////////////
#include <ESP32Servo.h>
Servo servoScan;
#define SERVO_PIN 15

////////////////////////////////////////
//          FUNGSI MOTOR              //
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
//           FUNGSI BUZZER            //
////////////////////////////////////////

void buzzerBeep() {
  // digitalWrite(BUZZER, HIGH);
  // delay(100);
  // digitalWrite(BUZZER, LOW);
}

void buzzerDoubleBeep() {
  // for (int i = 0; i < 2; i++) {
  //   digitalWrite(BUZZER, HIGH);
  //   delay(80);
  //   digitalWrite(BUZZER, LOW);
  //   delay(80);
  // }
}

void buzzerSerok() {
  // digitalWrite(BUZZER, HIGH);
  // delay(200);
  // digitalWrite(BUZZER, LOW);
}

void buzzerWarning() {
  // digitalWrite(BUZZER, HIGH);
  // delay(1000);
  // digitalWrite(BUZZER, LOW);
}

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
    buzzerWarning();   // beri tanda dinding
    return 999;
  }

  return median;
}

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
//               SETUP                //
////////////////////////////////////////

void setup() {
  Serial.begin(9600);
  Serial.println("Inisialisasi GPS...");
  gpsSerial.begin(9600);  // otomatis pakai RX2 TX2
  Serial.println("GPS Start...");

  pinMode(IN_1, OUTPUT);
  pinMode(IN_2, OUTPUT);
  pinMode(IN_3, OUTPUT);
  pinMode(IN_4, OUTPUT);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, HIGH);

  servoScan.attach(SERVO_PIN);
  servoScan.write(90);
  digitalWrite(BUZZER, LOW);
  delay(100);
  digitalWrite(BUZZER, HIGH);
  delay(500);
}

////////////////////////////////////////
//                LOOP                //
////////////////////////////////////////

void loop() {

  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  if (gps.location.isUpdated()) {
    double lat = gps.location.lat();
    double lng = gps.location.lng();
    Serial.print("Latitude: ");
    Serial.println(lat, 6);

    Serial.print("Longitude: ");
    Serial.println(lng, 6);

    Serial.print("Satellites: ");
    Serial.println(gps.satellites.value());

    Serial.println("-------------------");

    Serial.println();
    Serial.print("Google Maps Link: ");
    Serial.print("https://www.google.com/maps?q=");
    Serial.print(lat, 6);
    Serial.print(",");
    Serial.println(lng, 6);
    Serial.println("================================");
    Serial.println();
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
    buzzerBeep();
    delay(200);
  }
  else if (minJarak == kanan) {
    belokKanan();
    buzzerBeep();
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

      buzzerSerok(); // Berhasil serok

      mundurSedikit();
      berhenti();
      delay(500);
    }
  }

  delay(60);
}