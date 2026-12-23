#include <Arduino.h>
#include <avr/pgmspace.h>
#include <avr/interrupt.h>

#define ACTIVE_TASK 1   // 1...6

const uint8_t BTN1 = 2;
const uint8_t BTN2 = 3;
const uint8_t POT  = A0;
const uint8_t BUZZER = 9;
const uint8_t LED_SERV = 13;

#if ACTIVE_TASK == 1

const uint8_t SEG_PINS[7] = {4, 5, 6, 7, 8, 10, 11};

const uint8_t digitCodes[] PROGMEM = {
  0b00111111, // 0
  0b00000110, // 1
  0b01011011, // 2
  0b01001111, // 3
  0b01100110, // 4
  0b01101101, // 5
  0b01111101, // 6
  0b00000111, // 7
  0b01111111, // 8
  0b01101111, // 9
  0b01110111, // A
  0b01111100, // b
  0b00111001, // C
  0b01011110, // d
  0b01111001, // E
  0b01110001  // F
};

uint8_t number = 0;
int8_t direction = 1;
bool hexMode = false;
bool oldButton = HIGH;
unsigned long lastStep = 0;

void showDigit(uint8_t value) {
  uint8_t mask = pgm_read_byte(&digitCodes[value & 0x0F]);

  for (uint8_t i = 0; i < 7; i++) {
    digitalWrite(SEG_PINS[i], bitRead(mask, i));
  }
}

void setup() {
  Serial.begin(9600);

  for (uint8_t i = 0; i < 7; i++) {
    pinMode(SEG_PINS[i], OUTPUT);
  }
  pinMode(BTN1, INPUT_PULLUP);
  showDigit(0);
}

void loop() {
  bool button = digitalRead(BTN1);

  if (oldButton == HIGH && button == LOW) {
    direction = -direction;
    hexMode = !hexMode;
    delay(30);
  }
  oldButton = button;

  if (millis() - lastStep >= 500) {
    lastStep = millis();
    uint8_t limit = hexMode ? 16 : 10;

    number = (number + direction + limit) % limit;
    showDigit(number);
  }
}

#elif ACTIVE_TASK == 2

const uint8_t DATA_PIN = 4;
const uint8_t CLOCK_PIN = 5;
const uint8_t LATCH_PIN = 6;

const uint8_t waveFrames[] PROGMEM = {
  0b00000001, 0b00000011, 0b00000111, 0b00001111,
  0b00011111, 0b00111111, 0b01111111, 0b11111111
};

uint8_t effect = 0;
uint8_t position = 0;
bool oldButton = HIGH;
unsigned long lastFrame = 0;

void writeRegister(uint8_t value) {
  digitalWrite(LATCH_PIN, LOW);
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, value);
  digitalWrite(LATCH_PIN, HIGH);
}

void setup() {
  pinMode(DATA_PIN, OUTPUT);
  pinMode(CLOCK_PIN, OUTPUT);
  pinMode(LATCH_PIN, OUTPUT);
  pinMode(BTN1, INPUT_PULLUP);
  writeRegister(0);
}

void loop() {
  bool button = digitalRead(BTN1);

  if (oldButton == HIGH && button == LOW) {
    effect = (effect + 1) % 3;
    position = 0;
    delay(30);
  }
  oldButton = button;

  if (millis() - lastFrame >= 120) {
    lastFrame = millis();
    uint8_t pattern = 0;

    if (effect == 0) {
      bitWrite(pattern, position, 1);
    }
    else if (effect == 1) {
      bitWrite(pattern, position, 1);
      bitWrite(pattern, 7 - position, 1);
    }
    else {
      pattern = pgm_read_byte(&waveFrames[position]);
    }

    writeRegister(pattern);
    position = (position + 1) % 8;
  }
}

// 10.3. Четырёхразрядная динамическая индикация

#elif ACTIVE_TASK == 3

const uint8_t SEG_PINS[7] = {4, 5, 6, 7, 8, 9, 10};
const uint8_t DIGIT_PINS[4] = {11, 12, 13, A1};

const uint8_t digitCodes[] PROGMEM = {
  0b00111111, 0b00000110, 0b01011011, 0b01001111,
  0b01100110, 0b01101101, 0b01111101, 0b00000111,
  0b01111111, 0b01101111
};

volatile uint8_t displayBuffer[4] = {0, 0, 0, 0};
volatile uint8_t scanPosition = 0;
volatile uint16_t scanDelay = 249;
unsigned long lastBlink = 0;
bool ledState = false;
unsigned long lastRead = 0;
unsigned long lastTestStep = 0;
bool slowScanTest = false;

void setNumber(uint16_t value) {
  uint8_t temp[4];
  for (int8_t i = 3; i >= 0; i--) {
    temp[i] = value % 10;
    value /= 10;
  }

  bool leading = true;
  for (uint8_t i = 0; i < 4; i++) {
    if (leading && i < 3 && temp[i] == 0) {
      displayBuffer[i] = 10;
    } else {
      leading = false;
      displayBuffer[i] = temp[i];
    }
  }
}

void refreshDisplay() {
  for (uint8_t i = 0; i < 4; i++) {
    digitalWrite(DIGIT_PINS[i], HIGH);
  }

  uint8_t value = displayBuffer[scanPosition];
  uint8_t mask = (value == 10) ? 0 : pgm_read_byte(&digitCodes[value]);

  for (uint8_t i = 0; i < 7; i++) {
    digitalWrite(SEG_PINS[i], bitRead(mask, i));
  }

  digitalWrite(DIGIT_PINS[scanPosition], LOW);
  scanPosition = (scanPosition + 1) % 4;
}

ISR(TIMER1_COMPA_vect) {
  refreshDisplay();
}

void setup() {
  for (uint8_t i = 0; i < 7; i++) pinMode(SEG_PINS[i], OUTPUT);
  for (uint8_t i = 0; i < 4; i++) pinMode(DIGIT_PINS[i], OUTPUT);
  pinMode(LED_SERV, OUTPUT);

  cli();
  TCCR1A = 0;
  TCCR1B = (1 << WGM12) | (1 << CS11) | (1 << CS10);
  OCR1A = 249;
  TIMSK1 = (1 << OCIE1A);
  sei();

  setNumber(0);
}

void loop() {
  if (millis() - lastRead >= 100) {
    lastRead = millis();
    setNumber(map(analogRead(POT), 0, 1023, 0, 9999));
  }

  if (millis() - lastBlink >= 300) {
    lastBlink = millis();
    ledState = !ledState;
    digitalWrite(LED_SERV, ledState);
  }

  if (millis() - lastTestStep >= 2000) {
    lastTestStep = millis();
    if (scanDelay < 4999) scanDelay += 250;
    else scanDelay = 249;

    noInterrupts();
    OCR1A = scanDelay;
    interrupts();
  }
}


// 10.4. Таймер обратного отсчёта

#elif ACTIVE_TASK == 4

const uint8_t SEG_PINS[7] = {4, 5, 6, 7, 8, 10, A2};
const uint8_t DIGIT_PINS[2] = {11, 12};

const uint8_t digitCodes[] PROGMEM = {
  0b00111111, 0b00000110, 0b01011011, 0b01001111,
  0b01100110, 0b01101101, 0b01111101, 0b00000111,
  0b01111111, 0b01101111
};

enum TimerState { SET_TIME, COUNTING, PAUSED, FINISHED };
volatile TimerState timerState = SET_TIME;
volatile uint8_t secondsLeft = 1;
volatile bool blinkFlag = false;
volatile uint8_t scanDigit = 0;
unsigned long lastButtonChange = 0;
unsigned long pressStarted = 0;
bool oldStart = HIGH;
bool oldPause = HIGH;
bool pauseHandled = false;
unsigned long lastPotRead = 0;
uint8_t selectedTime = 1;

void showTwoDigits(uint8_t value) {
  uint8_t digits[2] = {value / 10, value % 10};

  for (uint8_t i = 0; i < 2; i++) {
    digitalWrite(DIGIT_PINS[i], HIGH);
  }

  uint8_t mask = pgm_read_byte(&digitCodes[digits[scanDigit]]);
  for (uint8_t i = 0; i < 7; i++) {
    digitalWrite(SEG_PINS[i], bitRead(mask, i));
  }
  digitalWrite(DIGIT_PINS[scanDigit], LOW);
  scanDigit ^= 1;
}

ISR(TIMER1_COMPA_vect) {
  static uint16_t ticks = 0;
  static uint8_t blinkTicks = 0;

  if (timerState == COUNTING) {
    ticks++;
    if (ticks >= 1000) {
      ticks = 0;
      if (secondsLeft > 0) secondsLeft--;
      if (secondsLeft == 0) timerState = FINISHED;
    }
  } else {
    ticks = 0;
  }

  blinkTicks++;
  if (blinkTicks >= 250) {
    blinkTicks = 0;
    blinkFlag = !blinkFlag;
  }

  showTwoDigits((timerState == SET_TIME) ? selectedTime : secondsLeft);
}

void setup() {
  for (uint8_t i = 0; i < 7; i++) pinMode(SEG_PINS[i], OUTPUT);
  for (uint8_t i = 0; i < 2; i++) pinMode(DIGIT_PINS[i], OUTPUT);
  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  cli();
  TCCR1A = 0;
  TCCR1B = (1 << WGM12) | (1 << CS11) | (1 << CS10);
  OCR1A = 249;
  TIMSK1 = (1 << OCIE1A);
  sei();
}

void loop() {
  bool startButton = digitalRead(BTN1);
  bool pauseButton = digitalRead(BTN2);

  if (timerState == SET_TIME && millis() - lastPotRead >= 100) {
    lastPotRead = millis();
    selectedTime = map(analogRead(POT), 0, 1023, 1, 100);
    if (selectedTime > 99) selectedTime = 99;
  }

  if (oldStart == HIGH && startButton == LOW && timerState == SET_TIME) {
    noInterrupts();
    secondsLeft = selectedTime;
    timerState = COUNTING;
    interrupts();
  }
  oldStart = startButton;

  if (oldPause == HIGH && pauseButton == LOW) {
    pressStarted = millis();
    pauseHandled = false;
  }

  if (pauseButton == LOW && !pauseHandled &&
      millis() - pressStarted >= 1000) {
    noInterrupts();
    secondsLeft = selectedTime;
    timerState = SET_TIME;
    interrupts();
    pauseHandled = true;
  }

  if (oldPause == LOW && pauseButton == HIGH && !pauseHandled) {
    if (timerState == COUNTING) timerState = PAUSED;
    else if (timerState == PAUSED) timerState = COUNTING;
  }
  oldPause = pauseButton;

  if (timerState == FINISHED) {
    digitalWrite(BUZZER, blinkFlag);
    if (blinkFlag) {
    }
  } else {
    digitalWrite(BUZZER, LOW);
  }
}

// 10.5. Матрица 8x8 через SN74HC595

#elif ACTIVE_TASK == 5

const uint8_t DATA_PIN = 4;
const uint8_t CLOCK_PIN = 5;
const uint8_t LATCH_PIN = 6;
const uint8_t ROW_PINS[8] = {7, 8, 9, 10, 11, 12, 13, A1};

const uint8_t pictures[4][8] PROGMEM = {
  {0b00111100,0b01000010,0b10100101,0b10000001,
   0b10100101,0b10011001,0b01000010,0b00111100},
  {0b00111100,0b01000010,0b10100101,0b10000001,
   0b10011001,0b10100101,0b01000010,0b00111100},
  {0b00011000,0b00111000,0b01111111,0b11111111,
   0b01111111,0b00111000,0b00011000,0b00000000},
  {0b00000000,0b01100110,0b11111111,0b11111111,
   0b01111110,0b00111100,0b00011000,0b00000000}
};

volatile uint8_t currentRow = 0;
volatile uint8_t currentImage = 0;
volatile uint8_t matrixFrame[8];
uint8_t selectedImage = 0;
bool oldButton = HIGH;
unsigned long lastAnimation = 0;
unsigned long lastScroll = 0;
uint8_t scrollOffset = 0;

void writeMatrixColumns(uint8_t value) {
  digitalWrite(LATCH_PIN, LOW);
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, value);
  digitalWrite(LATCH_PIN, HIGH);
}

void refreshMatrix() {
  for (uint8_t i = 0; i < 8; i++) digitalWrite(ROW_PINS[i], LOW);

  writeMatrixColumns(matrixFrame[currentRow]);
  digitalWrite(ROW_PINS[currentRow], HIGH);
  currentRow = (currentRow + 1) & 7;
}

ISR(TIMER1_COMPA_vect) {
  refreshMatrix();
}

void loadPicture(uint8_t index) {
  for (uint8_t i = 0; i < 8; i++) {
    matrixFrame[i] = pgm_read_byte(&pictures[index][i]);
  }
}

void setup() {
  pinMode(DATA_PIN, OUTPUT);
  pinMode(CLOCK_PIN, OUTPUT);
  pinMode(LATCH_PIN, OUTPUT);
  pinMode(BTN1, INPUT_PULLUP);
  for (uint8_t i = 0; i < 8; i++) pinMode(ROW_PINS[i], OUTPUT);

  loadPicture(0);

  cli();
  TCCR1A = 0;
  TCCR1B = (1 << WGM12) | (1 << CS11);
  OCR1A = 1999;
  TIMSK1 = (1 << OCIE1A);
  sei();
}

void loop() {
  bool button = digitalRead(BTN1);

  if (oldButton == HIGH && button == LOW) {
    selectedImage = (selectedImage + 1) % 4;
    loadPicture(selectedImage);
    delay(30);
  }
  oldButton = button;

  if (millis() - lastAnimation >= 1500) {
    lastAnimation = millis();
  }
  if (millis() - lastScroll >= 180) {
    lastScroll = millis();
    scrollOffset++;
    if (scrollOffset >= 8) scrollOffset = 0;
  }
}

// 10.6. Индикатор уровня: 4-разрядный индикатор, LED-шкала и матрица.

#elif ACTIVE_TASK == 6

const uint8_t DATA_PIN = 4;
const uint8_t CLOCK_PIN = 5;
const uint8_t LATCH_PIN = 6;
const uint8_t MATRIX_ROWS[8] = {7, 8, 9, 10, 11, 12, 13, A1};

const uint8_t digitCodes[] PROGMEM = {
  0b00111111, 0b00000110, 0b01011011, 0b01001111,
  0b01100110, 0b01101101, 0b01111101, 0b00000111,
  0b01111111, 0b01101111
};

volatile uint8_t displayDigits[4] = {0, 0, 0, 0};
volatile uint8_t matrixRows[8] = {0,0,0,0,0,0,0,0};
volatile uint8_t scanPosition = 0;
volatile uint8_t matrixPosition = 0;
uint8_t ledBar = 0;
uint8_t filteredValue = 0;
unsigned long lastSample = 0;

void writeChain(uint8_t seg, uint8_t digit, uint8_t matrix, uint8_t bar) {
  digitalWrite(LATCH_PIN, LOW);
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, bar);
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, matrix);
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, digit);
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, seg);
  digitalWrite(LATCH_PIN, HIGH);
}

ISR(TIMER1_COMPA_vect) {
  uint8_t digitMask = 1 << scanPosition;
  uint8_t segMask = pgm_read_byte(&digitCodes[displayDigits[scanPosition]]);

  writeChain(segMask, digitMask, matrixRows[matrixPosition], ledBar);

  for (uint8_t i = 0; i < 8; i++) digitalWrite(MATRIX_ROWS[i], LOW);
  digitalWrite(MATRIX_ROWS[matrixPosition], HIGH);

  scanPosition = (scanPosition + 1) & 3;
  matrixPosition = (matrixPosition + 1) & 7;
}

void setup() {
  pinMode(DATA_PIN, OUTPUT);
  pinMode(CLOCK_PIN, OUTPUT);
  pinMode(LATCH_PIN, OUTPUT);
  for (uint8_t i = 0; i < 8; i++) pinMode(MATRIX_ROWS[i], OUTPUT);

  cli();
  TCCR1A = 0;
  TCCR1B = (1 << WGM12) | (1 << CS11);
  OCR1A = 1999;
  TIMSK1 = (1 << OCIE1A);
  sei();
}

void loop() {
  if (millis() - lastSample >= 50) {
    lastSample = millis();

    int raw = analogRead(POT);
    filteredValue = (filteredValue * 7 + map(raw, 0, 1023, 0, 100)) / 8;

    uint16_t number = map(filteredValue, 0, 100, 0, 9999);
    for (int8_t i = 3; i >= 0; i--) {
      displayDigits[i] = number % 10;
      number /= 10;
    }

    uint8_t leds = map(filteredValue, 0, 100, 0, 8);
    ledBar = (leds == 0) ? 0 : (uint8_t)((1 << leds) - 1);

    uint8_t height = map(filteredValue, 0, 100, 0, 8);
    for (uint8_t row = 0; row < 8; row++) {
      matrixRows[row] = (row >= 8 - height) ? 0xFF : 0x00;
    }
  }
}

#else
#error "ACTIVE_TASK должен быть от 1 до 6"
#endif
