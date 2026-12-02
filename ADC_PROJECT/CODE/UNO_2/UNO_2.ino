// =====================================================
// HAMMING (7,4) RECEIVER
// ARDUINO UNO #2
// =====================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const byte DATA_PIN  = 2;
const byte CLOCK_PIN = 3;

const unsigned long FRAME_TIMEOUT = 10000;
const unsigned long MARKER_TIME = 250;

byte cleanReceived[7];
byte received[7];
byte corrupted[7];


// =====================================================
// WAIT FOR START-OF-FRAME MARKER
// =====================================================

bool waitForMarker()
{
  unsigned long waitStart = millis();
  unsigned long highStart = 0;

  bool trackingHigh = false;

  while (millis() - waitStart < FRAME_TIMEOUT)
  {
    if (digitalRead(DATA_PIN) == HIGH &&
        digitalRead(CLOCK_PIN) == LOW)
    {
      if (!trackingHigh)
      {
        trackingHigh = true;
        highStart = millis();
      }

      if (millis() - highStart >= MARKER_TIME)
      {
        return true;
      }
    }
    else
    {
      trackingHigh = false;
    }
  }

  return false;
}


// =====================================================
// RECEIVE ONE SEVEN-BIT FRAME
// =====================================================

bool receiveFrame(byte destination[])
{
  if (!waitForMarker())
  {
    Serial.println("ERROR: MARKER TIMEOUT");
    return false;
  }

  Serial.println("START MARKER DETECTED");

  // Wait for marker to finish
  unsigned long start = millis();

  while (digitalRead(DATA_PIN) == HIGH)
  {
    if (millis() - start > FRAME_TIMEOUT)
    {
      Serial.println("ERROR: MARKER END TIMEOUT");
      return false;
    }
  }

  // Read seven bits on clock rising edges
  for (byte i = 0; i < 7; i++)
  {
    start = millis();

    while (digitalRead(CLOCK_PIN) == LOW)
    {
      if (millis() - start > FRAME_TIMEOUT)
      {
        Serial.println("ERROR: CLOCK TIMEOUT");
        return false;
      }
    }

    delayMicroseconds(1000);

    destination[i] = digitalRead(DATA_PIN);

    start = millis();

    while (digitalRead(CLOCK_PIN) == HIGH)
    {
      if (millis() - start > FRAME_TIMEOUT)
      {
        Serial.println("ERROR: CLOCK END TIMEOUT");
        return false;
      }
    }
  }

  return true;
}


// =====================================================
// PRINT SEVEN BITS
// =====================================================

void printCodeword(const char *label, byte codeword[])
{
  Serial.print(label);

  for (byte i = 0; i < 7; i++)
  {
    Serial.print(codeword[i]);
  }

  Serial.println();
}


// =====================================================
// DISPLAY INPUT
// =====================================================

void showInput(byte d3, byte d2, byte d1, byte d0)
{
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("INPUT:");

  lcd.print(d3);
  lcd.print(d2);
  lcd.print(d1);
  lcd.print(d0);

  lcd.setCursor(0, 1);
  lcd.print("4-BIT DATA");

  delay(1500);
}


// =====================================================
// DISPLAY PARITY AND CODEWORD
// =====================================================

void showCodeword(byte p1, byte p2, byte p3,
                  byte codeword[])
{
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("P:");

  lcd.print(p1);
  lcd.print(p2);
  lcd.print(p3);

  lcd.setCursor(0, 1);
  lcd.print("CW:");

  for (byte i = 0; i < 7; i++)
  {
    lcd.print(codeword[i]);
  }

  delay(2000);
}


// =====================================================
// SETUP
// =====================================================

void setup()
{
  pinMode(DATA_PIN, INPUT);
  pinMode(CLOCK_PIN, INPUT);

  Serial.begin(9600);

  lcd.init();
  lcd.backlight();

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("HAMMING (7,4)");

  lcd.setCursor(0, 1);
  lcd.print("RECEIVER READY");

  Serial.println();
  Serial.println("HAMMING (7,4) RECEIVER READY");

  delay(1000);
}


// =====================================================
// MAIN LOOP
// =====================================================

void loop()
{
  // ---------------------------------------------------
  // 1. RECEIVE CLEAN FRAME
  // ---------------------------------------------------

  Serial.println();
  Serial.println("WAITING FOR CLEAN FRAME");

  if (!receiveFrame(cleanReceived))
  {
    delay(500);
    return;
  }

  printCodeword("CLEAN RX CODEWORD: ", cleanReceived);


  // ---------------------------------------------------
  // 2. EXTRACT ORIGINAL DATA AND PARITY
  // ---------------------------------------------------

  byte d3 = cleanReceived[2];
  byte d2 = cleanReceived[4];
  byte d1 = cleanReceived[5];
  byte d0 = cleanReceived[6];

  byte p1 = cleanReceived[0];
  byte p2 = cleanReceived[1];
  byte p3 = cleanReceived[3];


  // ---------------------------------------------------
  // 3. RECEIVE SECOND FRAME
  // ---------------------------------------------------

  Serial.println("WAITING FOR SECOND FRAME");

  if (!receiveFrame(received))
  {
    delay(500);
    return;
  }


  // ---------------------------------------------------
  // 4. PRESERVE THE ACTUAL RECEIVED CODEWORD
  // ---------------------------------------------------

  for (byte i = 0; i < 7; i++)
  {
    corrupted[i] = received[i];
  }


  // ---------------------------------------------------
  // 5. CALCULATE SYNDROME
  // ---------------------------------------------------

  byte s1 =
      received[0] ^
      received[2] ^
      received[4] ^
      received[6];

  byte s2 =
      received[1] ^
      received[2] ^
      received[5] ^
      received[6];

  byte s3 =
      received[3] ^
      received[4] ^
      received[5] ^
      received[6];

  byte errorPosition =
      (s3 << 2) |
      (s2 << 1) |
      s1;


  // ---------------------------------------------------
  // 6. CORRECT SINGLE-BIT ERROR
  // ---------------------------------------------------

  if (errorPosition >= 1 && errorPosition <= 7)
  {
    received[errorPosition - 1] =
        !received[errorPosition - 1];
  }


  // ---------------------------------------------------
  // 7. EXTRACT DECODED DATA
  // ---------------------------------------------------

  byte out_d3 = received[2];
  byte out_d2 = received[4];
  byte out_d1 = received[5];
  byte out_d0 = received[6];


  // ---------------------------------------------------
  // 8. SERIAL MONITOR OUTPUT
  // ---------------------------------------------------

  Serial.println();
  Serial.println("================================");
  Serial.println(" HAMMING RECEIVER RESULTS");
  Serial.println("================================");

  Serial.print("ORIGINAL INPUT    : ");
  Serial.print(d3);
  Serial.print(d2);
  Serial.print(d1);
  Serial.println(d0);

  Serial.print("ORIGINAL PARITY   : ");
  Serial.print(p1);
  Serial.print(p2);
  Serial.println(p3);

  printCodeword("CLEAN CODEWORD    : ", cleanReceived);
  printCodeword("ACTUAL RX CODEWORD: ", corrupted);

  Serial.print("SYNDROME (S3S2S1) : ");
  Serial.print(s3);
  Serial.print(s2);
  Serial.println(s1);

  Serial.print("ERROR POSITION    : ");

  if (errorPosition == 0)
  {
    Serial.println("NONE");
  }
  else
  {
    Serial.println(errorPosition);
  }

  printCodeword("CORRECTED CODEWORD: ", received);

  Serial.print("DECODED OUTPUT    : ");
  Serial.print(out_d3);
  Serial.print(out_d2);
  Serial.print(out_d1);
  Serial.println(out_d0);

  Serial.println("================================");


  // ---------------------------------------------------
  // 9. LCD STAGE 1
  // ---------------------------------------------------

  showInput(d3, d2, d1, d0);


  // ---------------------------------------------------
  // 10. LCD STAGE 2
  // ---------------------------------------------------

  showCodeword(p1, p2, p3, cleanReceived);


  // ---------------------------------------------------
  // 11. LCD STAGE 3A
  // ---------------------------------------------------

  lcd.clear();

  lcd.setCursor(0, 0);

  if (errorPosition == 0)
  {
    lcd.print("ERR POS:NONE");
  }
  else
  {
    lcd.print("ERR POS:");
    lcd.print(errorPosition);
  }

  lcd.setCursor(0, 1);
  lcd.print("RX:");

  for (byte i = 0; i < 7; i++)
  {
    lcd.print(corrupted[i]);
  }

  delay(1800);


  // ---------------------------------------------------
  // 12. LCD STAGE 3B
  // ---------------------------------------------------

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("HAMMING DECODED");

  lcd.setCursor(0, 1);
  lcd.print("OUT:");

  lcd.print(out_d3);
  lcd.print(out_d2);
  lcd.print(out_d1);
  lcd.print(out_d0);

  delay(2500);
}