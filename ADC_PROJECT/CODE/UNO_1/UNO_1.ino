// =====================================================
// HAMMING (7,4) TRANSMITTER
// ARDUINO UNO #1
// =====================================================

const byte D3_PIN = 5;
const byte D2_PIN = 6;
const byte D1_PIN = 7;
const byte D0_PIN = 8;

const byte ERROR_BUTTON = 4;

const byte DATA_PIN  = 2;
const byte CLOCK_PIN = 3;

const unsigned long BIT_TIME = 100;
const unsigned long FRAME_GAP = 300;
const unsigned long ERROR_WAIT_TIME = 5000;
const unsigned long CYCLE_GAP = 3000;

// Retains the next error position between cycles.
byte nextErrorPosition = 1;


// =====================================================
// SEND ONE BIT
// =====================================================

void sendBit(byte bitValue)
{
  digitalWrite(CLOCK_PIN, LOW);
  digitalWrite(DATA_PIN, bitValue);

  delay(10);

  digitalWrite(CLOCK_PIN, HIGH);
  delay(BIT_TIME / 2);

  digitalWrite(CLOCK_PIN, LOW);
  delay(BIT_TIME / 2);
}


// =====================================================
// SEND ONE FRAME
// =====================================================

void sendFrame(byte codeword[])
{
  digitalWrite(CLOCK_PIN, LOW);
  digitalWrite(DATA_PIN, LOW);

  delay(FRAME_GAP);

  // Start-of-frame marker
  digitalWrite(DATA_PIN, HIGH);
  delay(350);

  digitalWrite(DATA_PIN, LOW);
  delay(50);

  // Seven data bits
  for (byte i = 0; i < 7; i++)
  {
    sendBit(codeword[i]);
  }

  digitalWrite(CLOCK_PIN, LOW);
  digitalWrite(DATA_PIN, LOW);
}


// =====================================================
// PRINT CODEWORD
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
// SETUP
// =====================================================

void setup()
{
  pinMode(D3_PIN, INPUT_PULLUP);
  pinMode(D2_PIN, INPUT_PULLUP);
  pinMode(D1_PIN, INPUT_PULLUP);
  pinMode(D0_PIN, INPUT_PULLUP);

  pinMode(ERROR_BUTTON, INPUT_PULLUP);

  pinMode(DATA_PIN, OUTPUT);
  pinMode(CLOCK_PIN, OUTPUT);

  digitalWrite(DATA_PIN, LOW);
  digitalWrite(CLOCK_PIN, LOW);

  Serial.begin(9600);

  Serial.println();
  Serial.println("HAMMING (7,4) TRANSMITTER");
  Serial.println("READY");

  delay(2000);
}


// =====================================================
// MAIN LOOP
// =====================================================

void loop()
{
  // ---------------------------------------------------
  // 1. READ FOUR INPUT BITS
  // ---------------------------------------------------

  byte d3 = !digitalRead(D3_PIN);
  byte d2 = !digitalRead(D2_PIN);
  byte d1 = !digitalRead(D1_PIN);
  byte d0 = !digitalRead(D0_PIN);


  // ---------------------------------------------------
  // 2. CALCULATE PARITY
  // ---------------------------------------------------

  byte p1 = d3 ^ d2 ^ d0;
  byte p2 = d3 ^ d1 ^ d0;
  byte p3 = d2 ^ d1 ^ d0;


  // ---------------------------------------------------
  // 3. CREATE HAMMING (7,4) CODEWORD
  // Positions: 1 2 3 4 5 6 7
  // Contents:  p1 p2 d3 p3 d2 d1 d0
  // ---------------------------------------------------

  byte cleanCodeword[7] =
  {
    p1, p2, d3, p3, d2, d1, d0
  };


  // ---------------------------------------------------
  // 4. PRINT INPUT AND CLEAN CODEWORD
  // ---------------------------------------------------

  Serial.println();
  Serial.println("================================");

  Serial.print("INPUT DATA        : ");
  Serial.print(d3);
  Serial.print(d2);
  Serial.print(d1);
  Serial.println(d0);

  Serial.print("PARITY BITS       : ");
  Serial.print(p1);
  Serial.print(p2);
  Serial.println(p3);

  printCodeword("CLEAN CODEWORD    : ", cleanCodeword);


  // ---------------------------------------------------
  // 5. SEND FIRST CLEAN FRAME
  // ---------------------------------------------------

  Serial.println("SENDING FRAME 1: CLEAN");

  sendFrame(cleanCodeword);

  Serial.println("FRAME 1 SENT");


  // ---------------------------------------------------
  // 6. WAIT FOR ERROR BUTTON
  // ---------------------------------------------------

  Serial.println("WAITING 5 SECONDS FOR D4");

  bool errorRequested = false;

  unsigned long startTime = millis();

  while (millis() - startTime < ERROR_WAIT_TIME)
  {
    if (digitalRead(ERROR_BUTTON) == LOW)
    {
      errorRequested = true;
    }
  }


  // ---------------------------------------------------
  // 7. CREATE SECOND FRAME
  // ---------------------------------------------------

  byte txCodeword[7];

  for (byte i = 0; i < 7; i++)
  {
    txCodeword[i] = cleanCodeword[i];
  }


  // ---------------------------------------------------
  // 8. INJECT ERROR AT SUCCESSIVE POSITIONS
  // ---------------------------------------------------

  if (errorRequested)
  {
    byte arrayIndex = nextErrorPosition - 1;

    txCodeword[arrayIndex] = !txCodeword[arrayIndex];

    Serial.print("ERROR INJECTED AT POSITION: ");
    Serial.println(nextErrorPosition);

    nextErrorPosition++;

    if (nextErrorPosition > 7)
    {
      nextErrorPosition = 1;
    }
  }
  else
  {
    Serial.println("NO ERROR INJECTED");
  }


  // ---------------------------------------------------
  // 9. PRINT SECOND TRANSMITTED CODEWORD
  // ---------------------------------------------------

  printCodeword("SECOND TX FRAME   : ", txCodeword);


  // ---------------------------------------------------
  // 10. SEND SECOND FRAME
  // ---------------------------------------------------

  if (errorRequested)
  {
    Serial.println("SENDING FRAME 2: CORRUPTED");
  }
  else
  {
    Serial.println("SENDING FRAME 2: CLEAN");
  }

  sendFrame(txCodeword);

  Serial.println("FRAME 2 SENT");
  Serial.println("TRANSMISSION COMPLETE");


  // ---------------------------------------------------
  // 11. WAIT BEFORE NEXT CYCLE
  // ---------------------------------------------------

  delay(CYCLE_GAP);
}