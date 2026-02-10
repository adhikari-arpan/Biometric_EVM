#include <SPI.h>
#include <SD.h>
#include <Adafruit_Fingerprint.h>
#include <HardwareSerial.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>


// ====== FINGERPRINT SENSOR =====
HardwareSerial mySerial(2);  // UART2 (RX=16, TX=17)
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);


// ====== LCD =====
LiquidCrystal_I2C lcd(0x27, 16, 2); // I2C address 0x27, 16x2 LCD


// ====== BUZZER =====
#define BUZZER_PIN 2  // Connect + to D2, - to GND


// ====== BUTTON & LED CONFIG =====
#define NUM_CANDIDATES 5
int buttonPins[NUM_CANDIDATES] = {26, 27, 32, 33, 15};
int ledPins[NUM_CANDIDATES]    = {25, 14, 12, 13, 4};


int lastButtonState[NUM_CANDIDATES];
int currentButtonState[NUM_CANDIDATES];


// ====== SD Card Config =====
const int chipSelect = 5;


// ====== Voting variables =====
String enteredVoterID = "";
int voterFingerID = -1;
bool allowVoting = false;


// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(2000);


  // ====== LCD Setup =====
  Wire.begin(21, 22); // SDA, SCL
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Voting System");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");
  delay(1500);


  // ====== BUZZER =====
  pinMode(BUZZER_PIN, OUTPUT);


  // ====== SD Card Setup =====
  Serial.println("Initializing SD card...");
  if (!SD.begin(chipSelect)) {
    Serial.println("❌ SD card init failed!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("SD Init Failed!");
    errorSound();
    while (1);
  }
  Serial.println("✅ SD card initialized");
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("SD Ready");
  delay(1000);


  // ====== Fingerprint Setup =====
  mySerial.begin(57600, SERIAL_8N1, 16, 17);
  finger.begin(57600);
  if (!finger.verifyPassword()) {
    Serial.println("❌ Fingerprint not found");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Fingerprint");
    lcd.setCursor(0, 1);
    lcd.print("Not Found!");
    errorSound();
    while (1);
  }


  // ====== Buttons & LEDs Setup =====
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
    currentButtonState[i] = digitalRead(buttonPins[i]);
  }


  Serial.println("✅ System Ready");
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("System Ready");
  lcd.setCursor(0, 1);
  lcd.print("Enter Voter ID");
}


// ============================================================
// LOOP
// ============================================================
void loop() {
  // Step 1: Officer enters voter ID
  if (Serial.available()) {
    enteredVoterID = Serial.readStringUntil('\n');
    enteredVoterID.trim();
    if (enteredVoterID.length() == 0) return;


    Serial.print("🔎 Verifying Voter ID: ");
    Serial.println(enteredVoterID);


    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Verifying ID...");
    lcd.setCursor(0, 1);
    lcd.print(enteredVoterID);


    voterFingerID = getFingerprintIDFromSD(enteredVoterID);


    if (voterFingerID != -1) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Voter Verified");
      lcd.setCursor(0, 1);
      lcd.print("Scan Finger");


      allowVoting = scanAndMatchFingerprint(voterFingerID);


      if (allowVoting) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Fingerprint OK");
        lcd.setCursor(0, 1);
        lcd.print("Cast Your Vote");
        Serial.println("✅ Fingerprint matched. Vote now.");
        successSound();
      } else {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Access Denied");
        lcd.setCursor(0, 1);
        lcd.print("Fingerprint Err");
        Serial.println("❌ Fingerprint mismatch.");
        errorSound();
      }


    } else {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Access Denied");
      lcd.setCursor(0, 1);
      lcd.print("Voter Invalid");
      Serial.println("❌ Voter ID invalid or already voted!");
      errorSound();
    }
  }


  // Step 2: Detect vote
  if (allowVoting) detectButtonPresses();


  delay(50);
}


// ============================================================
// BUTTON HANDLING
// ============================================================
void detectButtonPresses() {
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    lastButtonState[i] = currentButtonState[i];
    currentButtonState[i] = digitalRead(buttonPins[i]);


    if (lastButtonState[i] == HIGH && currentButtonState[i] == LOW) {
      Serial.print("Vote Casted.");
      // Serial.println(i + 1);


      blinkLED(i);
      recordVote(i + 1);
      updateVoterStatus(enteredVoterID);


      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Vote for C");
      lcd.print(i + 1);
      lcd.setCursor(0, 1);
      lcd.print("Recorded");


      successSound();
      allowVoting = false;
      delay(2000);


      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Next Voter ID");
    }
  }
}


// ============================================================
// LED BLINK
// ============================================================
void blinkLED(int index) {
  digitalWrite(ledPins[index], HIGH);
  delay(300);
  digitalWrite(ledPins[index], LOW);
}


// ============================================================
// READ auth_db.csv
// ============================================================
int getFingerprintIDFromSD(String voterID) {
  File dbFile = SD.open("/auth_db.csv");
  if (!dbFile) return -1;


  while (dbFile.available()) {
    String line = dbFile.readStringUntil('\n');
    line.trim();
    if (line.startsWith("VOTER_ID")) continue;


    int c1 = line.indexOf(',');
    int c2 = line.indexOf(',', c1 + 1);
    if (c1 == -1 || c2 == -1) continue;


    String id = line.substring(0, c1);
    String fid = line.substring(c1 + 1, c2);
    String status = line.substring(c2 + 1);


    if (id == voterID) {
      dbFile.close();
      if (status == "VOTED") return -1;
      return fid.toInt();
    }
  }
  dbFile.close();
  return -1;
}


// ============================================================
// FINGERPRINT VERIFY
// ============================================================
bool scanAndMatchFingerprint(int authorizedFingerID) {
  int p = -1;
  while (p != FINGERPRINT_OK) p = finger.getImage();
  if (finger.image2Tz() != FINGERPRINT_OK) return false;
  p = finger.fingerFastSearch();
  if (p == FINGERPRINT_OK)
    return finger.fingerID == authorizedFingerID;
  return false;
}


// ============================================================
// RECORD VOTE → votes.csv
// ============================================================
void recordVote(int candidateID) {
  if (!SD.exists("/votes.csv")) {
    File file = SD.open("/votes.csv", FILE_WRITE);
    if (!file) return;
    file.println("CANDIDATE_ID,TIMESTAMP");
    file.close();
  }


  File voteFile = SD.open("/votes.csv", FILE_APPEND);
  if (!voteFile) return;


  voteFile.print(candidateID);
  voteFile.print(",");
  voteFile.println(millis());
  voteFile.close();


  Serial.println("✅ Vote stored in votes.csv");
}


// ============================================================
// UPDATE auth_db.csv → VOTED
// ============================================================
void updateVoterStatus(String voterID) {
  File dbFile = SD.open("/auth_db.csv");
  if (!dbFile) return;


  String newCSV = "";
  while (dbFile.available()) {
    String line = dbFile.readStringUntil('\n');
    line.trim();
    if (line.startsWith(voterID + ",")) {
      int lastComma = line.lastIndexOf(',');
      line = line.substring(0, lastComma + 1) + "VOTED";
    }
    newCSV += line + "\n";
  }
  dbFile.close();


  dbFile = SD.open("/auth_db.csv", FILE_WRITE);
  if (!dbFile) return;
  dbFile.print(newCSV);
  dbFile.close();
}


// ============================================================
// BUZZER SOUNDS
// ============================================================
void successSound() {
  tone(BUZZER_PIN, 1200);
  delay(100);
  noTone(BUZZER_PIN);
  delay(30);
  tone(BUZZER_PIN, 1800);
  delay(180);
  noTone(BUZZER_PIN);
}


void errorSound() {
  for (int i = 0; i < 2; i++) {
    tone(BUZZER_PIN, 300);
    delay(250);
    noTone(BUZZER_PIN);
    delay(100);
  }
}



