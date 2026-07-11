#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define RST_PIN 9 
#define SS_PIN 10 
MFRC522 rfid(SS_PIN, RST_PIN); 
#define GREEN_LED 3 
#define RED_LED   4 
#define BUZZER    5 

LiquidCrystal_I2C lcd(0x27, 16, 2);  

struct Student { 
  String uid; 
  String name; 
  bool present; 
}; 

Student studentList[] = { 
  {"12491C9", "Mohamed AlBry", false}, 
  {"22439E1C", "Omar Gafaar", false}, 
  {"9FEA5B1C", "Moustafa Tamer", false}, 
  {"FF27781E", "Youssef Nashaat", false}, 
}; 

const int studentCount = sizeof(studentList) / sizeof(studentList[0]); 
String startTimestamp = ""; 
unsigned long startMillis = 0; 

void setup() { 
  Serial.begin(9600); 
  SPI.begin(); 
  rfid.PCD_Init(); 
  pinMode(GREEN_LED, OUTPUT); 
  pinMode(RED_LED, OUTPUT); 
  pinMode(BUZZER, OUTPUT); 
  lcd.init(); 
  lcd.backlight(); 
  lcd.clear(); 
  lcd.setCursor(0, 0); 
  lcd.print("Scan Your Card"); 
  Serial.println("Ready to Scan. Send TIME:YYYY-MM-DD HH:MM:SS to set clock."); 
} 

void loop() { 
  checkIncomingTime(); 
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return; 
  
  String scannedUID = getUID(); 
  rfid.PICC_HaltA(); 
  
  int index = mapUIDToStudent(scannedUID); 
  
  if (index == -1) { 
    Serial.println("Unrecognized ID: " + scannedUID); 
    lcd.clear(); 
    lcd.setCursor(0, 0); 
    lcd.print("Unknown Card!"); 
    lcd.setCursor(0, 1); 
    lcd.print(scannedUID); 
    beepBuzzer("red"); 
    delay(2000); 
    lcd.clear(); 
    lcd.setCursor(0, 0); 
    lcd.print("Scan Your Card"); 
    return; 
  } 
  
  if (studentList[index].present) { 
    Serial.println("Already Present: " + studentList[index].name); 
    lcd.clear(); 
    lcd.setCursor(0, 0); 
    lcd.print("Already Present:"); 
    lcd.setCursor(0, 1); 
    lcd.print(studentList[index].name); 
    beepBuzzer("red"); 
    delay(1000); 
  } else { 
    studentList[index].present = true; 
    String name = studentList[index].name; 
    Serial.println("Welcome " + name); 
    logAttendance(scannedUID, name); 
    lcd.clear(); 
    lcd.setCursor(0, 0); 
    lcd.print("Welcome:"); 
    lcd.setCursor(0, 1); 
    lcd.print(name); 
    beepBuzzer("green");  
    delay(1000); 
  } 
  
  lcd.clear(); 
  lcd.setCursor(0, 0); 
  lcd.print("Scan Your Card"); 
} 

String getUID() { 
  String uidStr = ""; 
  for (byte i = 0; i < rfid.uid.size; i++) { 
    uidStr += String(rfid.uid.uidByte[i], HEX); 
  } 
  uidStr.toUpperCase(); 
  return uidStr; 
} 

int mapUIDToStudent(String uid) { 
  for (int i = 0; i < studentCount; i++) { 
    if (studentList[i].uid == uid) return i; 
  } 
  return -1; 
} 

void logAttendance(String uid, String name) { 
  String timeStr = getCurrentTimestamp(); 
  Serial.println("Log: " + uid + "," + name + "," + timeStr + ",Present"); 
} 

void checkIncomingTime() { 
  if (Serial.available()) { 
    String msg = Serial.readStringUntil('\n'); 
    msg.trim(); 
    if (msg.startsWith("TIME:")) { 
      startTimestamp = msg.substring(5); 
      startMillis = millis(); 
      Serial.println("Time updated to: " + startTimestamp); 
    } 
  } 
} 

String getCurrentTimestamp() { 
  if (startTimestamp == "") return "UNKNOWN"; 
  unsigned long elapsedSec = (millis() - startMillis) / 1000; 
  int year = startTimestamp.substring(0, 4).toInt(); 
  int month = startTimestamp.substring(5, 7).toInt(); 
  int day = startTimestamp.substring(8, 10).toInt(); 
  int hour = startTimestamp.substring(11, 13).toInt(); 
  int minute = startTimestamp.substring(14, 16).toInt(); 
  int second = startTimestamp.substring(17, 19).toInt(); 
  second += elapsedSec; 
  if (second >= 60) { minute += second / 60; second %= 60; } 
  if (minute >= 60) { hour += minute / 60; minute %= 60; } 
  if (hour >= 24) { day += hour / 24; hour %= 24; } 
  String period = "AM"; 
  if (hour >= 12) { period = "PM"; if (hour > 12) hour -= 12; } 
  if (hour == 0) hour = 12; 
  char buf[30]; 
  sprintf(buf, "%04d-%02d-%02d %02d:%02d:%02d %s", year, month, day, hour, minute, second, period.c_str()); 
  return String(buf); 
} 

void beepBuzzer(String color) { 
  if (color == "red") { 
    digitalWrite(RED_LED, HIGH); 
    for (int i = 0; i < 2; i++) { 
      tone(BUZZER, 1200); 
      delay(150); 
      noTone(BUZZER); 
      delay(100); 
    } 
    digitalWrite(RED_LED, LOW); 
  } else if (color == "green") { 
    digitalWrite(GREEN_LED, HIGH); 
    tone(BUZZER, 1200);  
    delay(300); 
    noTone(BUZZER); 
    digitalWrite(GREEN_LED, LOW); 
  } 
}