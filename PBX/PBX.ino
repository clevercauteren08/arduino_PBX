
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// LCD adres 0x27, 16 kolommen, 2 rijen
LiquidCrystal_I2C lcd(0x27, 16, 2);

const int speakerPin = 2;

const int pulsePin = 8;
const int lockPin  = 9;
const int hookPin  = 7;

const int relayPin951 = 53;
const int relayPin101 = 52;

const int ledPin = 12;

int pulseCount = 0;

bool lastPulse = HIGH;
bool lastLock  = HIGH;
bool lastHook  = HIGH;

String dialBuffer = "";

bool pendingRing951 = false;
bool pendingRing101 = false;

bool ringing = false;
bool callConnected = false;
bool sitActive = false;

unsigned long lastPulseChange = 0;
unsigned long lastLockChange = 0;

const unsigned long pulseDebounce = 5;
const unsigned long lockDebounce = 20;


// --------------------------------------------------
// LCD + BEWERKBARE HOOK-ICONEN
// --------------------------------------------------

// Pas deze patronen gerust aan.
// 8 rijen met telkens 5 pixels.
// 0 = pixel uit, 1 = pixel aan.

const byte CHAR_ON_HOOK  = 0;
const byte CHAR_OFF_HOOK = 1;

// Hook-icoon blijft verborgen tijdens het startscherm.
bool hookIconEnabled = false;

// ON-HOOK icoon
byte onHookChar[8] = {
  B00000,
  B11111,
  B10101,
  B01110,
  B01010,
  B11111,
  B11111,
  B11111
};

// OFF-HOOK icoon
byte offHookChar[8] = {
  B11111,
  B10001,
  B00000,
  B01110,
  B01010,
  B11111,
  B11111,
  B11111
};


// Hookstatus rechtsboven weergeven
void updateHookIcon() {

  lcd.setCursor(15, 0);

  // Tijdens het startscherm blijft de rechterbovenhoek leeg.
  if (!hookIconEnabled) {
    lcd.print(" ");
    return;
  }

  bool isOffHook = (digitalRead(hookPin) == LOW);

  lcd.write(byte(isOffHook ? CHAR_OFF_HOOK : CHAR_ON_HOOK));
}


// LCD tekst weergeven
void lcdShow(String line1, String line2) {

  lcd.setCursor(0, 0);
  lcd.print("                ");

  lcd.setCursor(0, 1);
  lcd.print("                ");

  // Laatste kolom bovenaan reserveren voor hook-icoon
  lcd.setCursor(0, 0);
  lcd.print(line1.substring(0, 15));

  lcd.setCursor(0, 1);
  lcd.print(line2.substring(0, 16));

  updateHookIcon();
}


// --------------------------------------------------
// RINGPATROON
// --------------------------------------------------

enum RingState {
  RING_IDLE,
  RING_ON,
  RING_OFF
};

RingState ringState = RING_IDLE;

unsigned long ringTimer = 0;

int activeRelay = -1;


// --------------------------------------------------
// KIESTOON EN BELTOON
// --------------------------------------------------

// 425 Hz is een gangbare toonfrequentie voor telefonie.
const unsigned int callToneFrequency = 50;
bool callTonePlaying = false;


// --------------------------------------------------
// SIT TONE
// --------------------------------------------------

const int sitFrequencies[] = {
  950, 1400, 1800
};

const unsigned long sitDurations[] = {
  330, 330, 330
};

int sitIndex = 0;

unsigned long sitTimer = 0;

bool sitTonePlaying = false;


// --------------------------------------------------
// SERIAL INVOER
// --------------------------------------------------

String serialBuffer = "";
String loraBuffer = "";      // NIEUW: LoRa ontvangstbuffer


// --------------------------------------------------
// SETUP
// --------------------------------------------------

void setup() {

  pinMode(pulsePin, INPUT);
  pinMode(lockPin, INPUT);
  pinMode(hookPin, INPUT);

  pinMode(relayPin951, OUTPUT);
  pinMode(relayPin101, OUTPUT);

  pinMode(ledPin, OUTPUT);
  pinMode(speakerPin, OUTPUT);

  digitalWrite(relayPin951, LOW);
  digitalWrite(relayPin101, LOW);

  digitalWrite(ledPin, LOW);

  noTone(speakerPin);

  Serial.begin(9600);

  // NIEUW: LoRa starten op Serial1
  // Arduino Mega RX1 = pin 19
  // Alleen ontvangen, niets verzenden.
  Serial1.begin(9600);

  // LCD starten
  lcd.init();
  lcd.backlight();

  // Custom characters laden
  lcd.createChar(CHAR_ON_HOOK, onHookChar);
  lcd.createChar(CHAR_OFF_HOOK, offHookChar);

  // Startscherm tonen zonder hook-icoon.
  hookIconEnabled = false;
  lcdShow("TELEFOONCENTRALE", " COPYRIGHT CV08 ");

  delay(1500);

  // Startscherm is voorbij: vanaf nu het hook-icoon tonen.
  hookIconEnabled = true;
  lcdShow("TEL.", "KLAAR");

  Serial.println("Telefoon gestart");
  Serial.println("951 = Ring relais 53");
  Serial.println("101 = Ring relais 52");
  Serial.println("Andere nummers = SIT tone");
  Serial.println("s = Stop ringing");
}


// --------------------------------------------------
// RELAIS
// --------------------------------------------------

void allRelaysOff() {

  digitalWrite(relayPin951, LOW);
  digitalWrite(relayPin101, LOW);
}


void startRinging(int relay) {

  stopSIT();

  ringing = true;

  activeRelay = relay;

  callConnected = false;

  ringState = RING_ON;

  ringTimer = millis();

  allRelaysOff();

  digitalWrite(activeRelay, HIGH);

  Serial.println("RING START");

  if (relay == relayPin951) {

    lcdShow("LIJN 1", "BELLEN ...");
  }

  else {

    lcdShow("LIJN 2", "BELLEN ...");
  }
}


void stopRinging() {

  ringing = false;

  ringState = RING_IDLE;

  allRelaysOff();

  activeRelay = -1;

  Serial.println("RING STOP");
}


// --------------------------------------------------
// RING PATTERN
// --------------------------------------------------

void updateRing() {

  if (!ringing)
    return;

  unsigned long now = millis();

  // 2 seconden relais AAN

  if (ringState == RING_ON) {

    if (now - ringTimer >= 2000) {

      digitalWrite(activeRelay, LOW);

      ringState = RING_OFF;

      ringTimer = now;

      Serial.println("RING OFF");
    }
  }

  // 6 seconden relais UIT

  else if (ringState == RING_OFF) {

    unsigned long elapsed = now - ringTimer;

    if (elapsed >= 5800 && elapsed < 6000) {

      if (digitalRead(hookPin) == LOW) {

        Serial.println("CALL ANSWERED");

        callConnected = true;

        stopRinging();

        digitalWrite(ledPin, HIGH);

        lcdShow("", "VERBONDEN");

        return;
      }
    }

    if (elapsed >= 6000) {

      digitalWrite(activeRelay, HIGH);

      ringState = RING_ON;

      ringTimer = now;

      Serial.println("RING ON");

      lcdShow("", "BELLEN ...");
    }
  }
}


// --------------------------------------------------
// SIT TONE
// --------------------------------------------------

void startSIT() {

  sitActive = true;

  sitIndex = 0;

  sitTonePlaying = false;

  sitTimer = 0;

  Serial.println("SIT TONE START");

  lcdShow("", "SIT ACTIEF");
}


void stopSIT() {

  sitActive = false;

  sitTonePlaying = false;
  callTonePlaying = false;

  noTone(speakerPin);

  Serial.println("SIT TONE STOP");
}


void updateSIT() {

  if (!sitActive)
    return;

  if (digitalRead(hookPin) == HIGH) {

    stopSIT();

    lcdShow("TELEFOON GEREED", "Kies een nummer");

    return;
  }

  unsigned long now = millis();

  if (!sitTonePlaying) {

    tone(speakerPin, sitFrequencies[sitIndex]);

    sitTimer = now;

    sitTonePlaying = true;
  }

  else if (now - sitTimer >= sitDurations[sitIndex]) {

    noTone(speakerPin);

    sitTonePlaying = false;

    sitIndex++;

    if (sitIndex >= 3) {

      sitIndex = 0;
    }
  }
}


// --------------------------------------------------
// KIESTOON EN BELTOON BIJWERKEN
// --------------------------------------------------

void updateCallTone() {

  // De SIT-generator beheert de luidspreker zelf.
  if (sitActive) {
    callTonePlaying = false;
    return;
  }

  bool shouldPlay = false;

  // Tijdens het bellen klinkt de beltoon alleen wanneer
  // het relais UIT staat (de pauze tussen de belpulsen).
  if (ringing) {
    shouldPlay = (ringState == RING_OFF);
  }

  // Kiestoon zolang de hoorn is opgenomen en er nog
  // geen nummer gekozen wordt of gesprek actief is.
  else {
    bool offHook = (digitalRead(hookPin) == LOW);
    bool waitingForDial = (dialBuffer.length() == 0 && pulseCount == 0);

    shouldPlay = offHook && !callConnected && waitingForDial;
  }

  // Alleen bij een verandering de toon starten of stoppen.
  if (shouldPlay && !callTonePlaying) {
    tone(speakerPin, callToneFrequency);
    callTonePlaying = true;
  }
  else if (!shouldPlay && callTonePlaying) {
    noTone(speakerPin);
    callTonePlaying = false;
  }
}


// --------------------------------------------------
// NUMMER VERWERKEN
// --------------------------------------------------

void processNumber() {

  if (dialBuffer.length() == 0)
    return;

  Serial.print("Nummer gekozen: ");
  Serial.println(dialBuffer);

  if (dialBuffer == "951") {

    Serial.println("951: RINGBACK");

    pendingRing951 = true;
    pendingRing101 = false;

    lcdShow("NUMMER: 951", "WACHT OP HOOK");
  }

  else if (dialBuffer == "101") {

    Serial.println("101: RELAIS 52");

    pendingRing101 = true;
    pendingRing951 = false;

    lcdShow("NUMMER: 101", "WACHT OP HOOK");
  }

  else {

    pendingRing951 = false;
    pendingRing101 = false;

    startSIT();
  }

  dialBuffer = "";

  pulseCount = 0;
}


// --------------------------------------------------
// SERIAL NUMMER INVOER
// --------------------------------------------------

void processSerialNumber(String number) {

  number.trim();

  if (number.length() == 0)
    return;

  Serial.print("Serial nummer ontvangen: ");
  Serial.println(number);

  if (number == "s" || number == "S") {

    pendingRing951 = false;
    pendingRing101 = false;

    stopRinging();
    stopSIT();

    callConnected = false;

    digitalWrite(ledPin, LOW);

    lcdShow("RING GESTOPT", "SYSTEEM GEREED");

    return;
  }

  if (number == "951") {

    pendingRing951 = false;
    pendingRing101 = false;

    callConnected = false;

    startRinging(relayPin951);

    return;
  }

  if (number == "101") {

    pendingRing951 = false;
    pendingRing101 = false;

    callConnected = false;

    startRinging(relayPin101);

    return;
  }

  pendingRing951 = false;
  pendingRing101 = false;

  stopRinging();

  callConnected = false;

  startSIT();
}


// --------------------------------------------------
// USB SERIAL + LORA SERIAL1 ONTVANGST
// --------------------------------------------------

void updateSerial() {

  // --------------------------------
  // USB SERIAL MONITOR
  // --------------------------------

  while (Serial.available()) {

    char c = Serial.read();

    if (c == '\n' || c == '\r') {

      if (serialBuffer.length() > 0) {

        processSerialNumber(serialBuffer);

        serialBuffer = "";
      }
    }

    else {

      serialBuffer += c;
    }
  }


  // --------------------------------
  // LORA SERIAL1 - ALLEEN ONTVANGEN
  // --------------------------------

  while (Serial1.available()) {

    char c = Serial1.read();

    if (c == '\n' || c == '\r') {

      if (loraBuffer.length() > 0) {

        Serial.print("LORA RAW: ");
Serial.println(loraBuffer);

String payload = loraBuffer;

// Zoek :
int colonPos = payload.indexOf(':');

if (colonPos >= 0) {
  payload = payload.substring(colonPos + 1);
}

// Zoek " rssi:"
int rssiPos = payload.indexOf(" rssi:");

if (rssiPos >= 0) {
  payload = payload.substring(0, rssiPos);
}

payload.trim();

Serial.print("PAYLOAD: ");
Serial.println(payload);

processSerialNumber(payload);

        loraBuffer = "";
      }
    }

    else {

      loraBuffer += c;
      Serial.println(c);
    }
  }
}


// --------------------------------------------------
// HOOK
// --------------------------------------------------

void updateHook() {

  if (ringing)
    return;

  bool hookState = digitalRead(hookPin);

  if (hookState == lastHook)
    return;

  lastHook = hookState;

  // OFF-HOOK

  if (hookState == LOW) {

    Serial.println("HOOK: OFF-HOOK");

    if (callConnected) {

      digitalWrite(ledPin, HIGH);

      lcdShow("", "VERBONDEN");
    }
  }

  // ON-HOOK

  else {

    Serial.println("HOOK: ON-HOOK");

    stopSIT();

    if (callConnected) {

      callConnected = false;

      digitalWrite(ledPin, LOW);

      lcdShow("", "");
    }

    if (pendingRing951) {

      pendingRing951 = false;

      Serial.println("951: RING START OVER 1 SECOND");

      delay(1000);

      startRinging(relayPin951);
    }

    else if (pendingRing101) {

      pendingRing101 = false;

      Serial.println("101: RING START OVER 1 SECOND");

      delay(1000);

      startRinging(relayPin101);
    }

    else if (!callConnected) {

      lcdShow("TEL.", "KLAAR");
    }

    dialBuffer = "";

    pulseCount = 0;
  }
}


// --------------------------------------------------
// ROTARY DIAL
// --------------------------------------------------

void updateRotary() {

  bool hookState = digitalRead(hookPin);

  if (hookState != LOW)
    return;

  if (ringing || sitActive || callConnected)
    return;

  int rawPulse = digitalRead(pulsePin);
  int rawLock = digitalRead(lockPin);

  digitalWrite(ledPin, rawPulse == LOW ? LOW : HIGH);

  // Pulse detectie

  if (rawPulse != lastPulse &&
      millis() - lastPulseChange > pulseDebounce) {

    lastPulseChange = millis();

    lastPulse = rawPulse;

    if (lastPulse == LOW && rawLock == LOW) {

      pulseCount++;

      Serial.print("Pulse: ");
      Serial.println(pulseCount);
    }
  }

  // Lock detectie

  if (rawLock != lastLock &&
      millis() - lastLockChange > lockDebounce) {

    lastLockChange = millis();

    if (rawLock == LOW) {

      pulseCount = 0;
    }

    if (rawLock == HIGH) {

      int digit = pulseCount;

      if (digit == 10)
        digit = 0;

      Serial.print("Digit: ");
      Serial.println(digit);

      if (dialBuffer.length() < 3) {

        dialBuffer += String(digit);
      }

      Serial.print("Number: ");
      Serial.println(dialBuffer);

      lcdShow("", "> " + dialBuffer);

      if (dialBuffer.length() == 3) {

        processNumber();
      }

      pulseCount = 0;
    }

    lastLock = rawLock;
  }
}


// --------------------------------------------------
// MAIN LOOP
// --------------------------------------------------

void loop() {

  updateSerial();

  updateRing();

  updateHook();

  updateSIT();

  updateCallTone();

  updateRotary();

  // Hookstatus continu bijwerken
  updateHookIcon();
}
