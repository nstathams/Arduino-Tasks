#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

#define TFT_CS 10
#define TFT_DC 9
#define TFT_RST 8

#define JOY_X A0
#define JOY_Y A1
#define BTN_RST 5
#define JOY_SW 2
#define BUZZER 4

Adafruit_ILI9341 screen(TFT_CS, TFT_DC, TFT_RST);

const byte CELL_SIZE = 10;
const byte FIELD_W = 22;
const byte FIELD_H = 22;
const byte FIELD_X = 10;
const byte FIELD_Y = 10;

const byte MAXLEN = 100;

byte snakeX[MAXLEN];
byte snakeY[MAXLEN];

byte snakeLen = 3;
byte direction = 3;

byte foodX, foodY;

int points = 0;

bool started = false;
bool gameOver = false;
bool paused = false;

int8_t nextDirection = -1;

unsigned long moveTimer = 0;
unsigned long resetTimer = 0;
unsigned long joystickTimer = 0;

const int8_t moveX[4] = {0, 0, -1, 1};
const int8_t moveY[4] = {-1, 1, 0, 0};

void newGame();
void createFood();
void drawField();
void drawSnake();
void printMessage(const char* message);
void updateSnake();
void readJoystick();
bool checkBody(int x, int y, bool eating);
byte oppositeDirection(byte dir);

void setup() {
  pinMode(BTN_RST, INPUT_PULLUP);
  pinMode(JOY_SW, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  screen.begin();
  screen.setSPISpeed(2000000);
  screen.setRotation(1);

  randomSeed(analogRead(A2));

  newGame();
}

void newGame() {
  snakeLen = 3;

  snakeX[0] = 5;
  snakeY[0] = 10;

  snakeX[1] = 6;
  snakeY[1] = 10;

  snakeX[2] = 7;
  snakeY[2] = 10;

  direction = 3;
  nextDirection = -1;

  points = 0;
  started = false;
  gameOver = false;
  paused = false;

  moveTimer = millis();

  screen.fillScreen(ILI9341_BLACK);

  drawField();
  drawSnake();

  createFood();

  printMessage("Push joystick to START Snake.");
}

void drawField() {
  screen.drawRect(9, 9, 222, 222, ILI9341_WHITE);
}

void drawSnake() {
  for (int i = 0; i < snakeLen; i++) {
    screen.fillRect(
      FIELD_X + snakeX[i] * CELL_SIZE,
      FIELD_Y + snakeY[i] * CELL_SIZE,
      CELL_SIZE - 1,
      CELL_SIZE - 1,
      ILI9341_GREEN
    );
  }
}

void printMessage(const char* message) {
  screen.fillRect(0, 232, 320, 8, ILI9341_BLACK);

  screen.setTextColor(ILI9341_CYAN);
  screen.setTextSize(1);
  screen.setCursor(0, 232);
  screen.print(message);
}

bool checkBody(int x, int y, bool eating) {
  int firstPart = eating ? 0 : 1;

  for (int i = firstPart; i < snakeLen; i++) {
    if (snakeX[i] == x && snakeY[i] == y) {
      return true;
    }
  }

  return false;
}

void createFood() {
  do {
    foodX = random(FIELD_W);
    foodY = random(FIELD_H);
  } while (checkBody(foodX, foodY, true));

  screen.fillRect(
    FIELD_X + foodX * CELL_SIZE,
    FIELD_Y + foodY * CELL_SIZE,
    CELL_SIZE - 1,
    CELL_SIZE - 1,
    ILI9341_BLUE
  );
}

byte oppositeDirection(byte dir) {
  return dir ^ 1;
}

void readJoystick() {
  int x = analogRead(JOY_X) - 512;
  int y = analogRead(JOY_Y) - 512;

  int absX = abs(x);
  int absY = abs(y);

  int power = max(absX, absY);

  if (power <= 150) return;

  if (!started) {
    started = true;
  }

  if (nextDirection != -1) return;

  int8_t selected = -1;

  if (absX > absY) {
    selected = (x > 0) ? 3 : 2;
  } else {
    selected = (y > 0) ? 1 : 0;
  }

  if (selected != oppositeDirection(direction)) {
    nextDirection = selected;
  }
}

void updateSnake() {
  if (nextDirection != -1) {
    direction = nextDirection;
    nextDirection = -1;
  }

  int headX = snakeX[snakeLen - 1] + moveX[direction];
  int headY = snakeY[snakeLen - 1] + moveY[direction];

  if (headX < 0 || headX >= FIELD_W ||
      headY < 0 || headY >= FIELD_H) {

    gameOver = true;
    tone(BUZZER, 150, 500);
    printMessage("GAME OVER! Press reset.");
    return;
  }

  bool eating = (headX == foodX && headY == foodY);

  if (checkBody(headX, headY, eating)) {
    gameOver = true;
    tone(BUZZER, 150, 500);
    printMessage("GAME OVER! Press reset.");
    return;
  }

  if (eating) {
    if (snakeLen >= MAXLEN) {
      gameOver = true;
      printMessage("Maximum length reached!");
      return;
    }

    snakeX[snakeLen] = headX;
    snakeY[snakeLen] = headY;
    snakeLen++;

    points++;

    tone(BUZZER, 1200, 50);

    char message[30];
    sprintf(message, "Apples eaten: %d", points);
    printMessage(message);

    createFood();
  } 
  else {
    screen.fillRect(
      FIELD_X + snakeX[0] * CELL_SIZE,
      FIELD_Y + snakeY[0] * CELL_SIZE,
      CELL_SIZE - 1,
      CELL_SIZE - 1,
      ILI9341_BLACK
    );

    for (int i = 0; i < snakeLen - 1; i++) {
      snakeX[i] = snakeX[i + 1];
      snakeY[i] = snakeY[i + 1];
    }

    snakeX[snakeLen - 1] = headX;
    snakeY[snakeLen - 1] = headY;
  }

  screen.fillRect(
    FIELD_X + headX * CELL_SIZE,
    FIELD_Y + headY * CELL_SIZE,
    CELL_SIZE - 1,
    CELL_SIZE - 1,
    ILI9341_GREEN
  );
}

void loop() {
  if (digitalRead(BTN_RST) == LOW &&
      millis() - resetTimer > 300) {

    resetTimer = millis();

    newGame();
    tone(BUZZER, 800, 100);
  }

  if (digitalRead(JOY_SW) == LOW &&
      millis() - joystickTimer > 300) {

    joystickTimer = millis();

    paused = !paused;

    if (paused) {
      printMessage("Snake is paused!");
    } 
    else if (!started) {
      printMessage("Push joystick to START Snake.");
    } 
    else {
      char message[30];
      sprintf(message, "Apples eaten: %d", points);
      printMessage(message);
    }
  }

  if (paused || gameOver) return;

  readJoystick();

  if (!started) return;

  int x = abs(analogRead(JOY_X) - 512);
  int y = abs(analogRead(JOY_Y) - 512);

  int power = max(x, y);
  unsigned long speed = (power > 400) ? 70 : 180;

  if (millis() - moveTimer >= speed) {
    moveTimer = millis();
    updateSnake();
  }
}
