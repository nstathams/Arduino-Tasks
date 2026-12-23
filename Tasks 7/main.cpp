#include <Arduino.h>
#define ACTIVE_TASK 1   // СТАВИТЬ 1, 2, 3, 4, 5 ИЛИ 6

#if ACTIVE_TASK == 6
#include <DHT.h>
#define DHTPIN 2
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);
#endif


#if ACTIVE_TASK == 1

const int LED1 = 11;
const int LED2 = 10;
const int LED3 = 9;
const int LED4 = 8;
const int BUTTON = 7;
const int POT = A0;

unsigned long t1 = 0, t2 = 0, t3 = 0, potTime = 0;
unsigned long maxLoopTime = 0;
bool s1 = false, s2 = false, s3 = false;

void setup() {
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);
  pinMode(LED4, OUTPUT);
  pinMode(BUTTON, INPUT_PULLUP);
  Serial.begin(9600);
}

void task7_1() {
  unsigned long now = millis();

  if (now - t1 >= 200) {
    t1 = now;
    s1 = !s1;
    digitalWrite(LED1, s1);
  }

  if (now - t2 >= 750) {
    t2 = now;
    s2 = !s2;
    digitalWrite(LED2, s2);
  }

  if (now - t3 >= 1300) {
    t3 = now;
    s3 = !s3;
    digitalWrite(LED3, s3);
  }

  digitalWrite(LED4, !digitalRead(BUTTON));

  if (now - potTime >= 2000) {
    potTime = now;
    Serial.print("Potentiometer: ");
    Serial.println(analogRead(POT));
  }
}

void loop() {
  unsigned long start = micros();
  task7_1();
  unsigned long duration = micros() - start;

  if (duration > maxLoopTime) {
    maxLoopTime = duration;
  }

  static unsigned long printTime = 0;
  if (millis() - printTime >= 1000) {
    printTime = millis();
    Serial.print("Max loop time: ");
    Serial.print(maxLoopTime);
    Serial.println(" us");
    maxLoopTime = 0;
  }
}

#elif ACTIVE_TASK == 2

unsigned long time1 = 0;
unsigned long time2 = 0;
unsigned long startTime = 0;
unsigned long delayTime = 0;
int count1 = 0;
int count2 = 0;
bool finished = false;

void setup() {
  Serial.begin(9600);
  startTime = millis();
  time1 = startTime;
  time2 = startTime;
  delayTime = startTime;
}

void loop() {
  if (finished) return;

  unsigned long now = millis();

  if (now - time1 >= 100) {
    time1 = now;
    count1++;
  }

  if (now - time2 >= 100) {
    time2 += 100;
    count2++;
  }

  if (now - delayTime >= 1000) {
    delayTime = now;
    delay(37);
  }

  if (millis() - startTime >= 60000) {
    Serial.print("Counter 1: ");
    Serial.println(count1);
    Serial.print("Counter 2: ");
    Serial.println(count2);
    Serial.println("Expected: 600");
    Serial.print("Difference: ");
    Serial.println(count2 - count1);
    finished = true;
  }
}

#elif ACTIVE_TASK == 3

const int BUTTON = 7;
const int LED = 13;

enum StopwatchState { STOPPED, RUNNING, PAUSED };
StopwatchState state = STOPPED;

unsigned long startTime = 0;
unsigned long savedTime = 0;
unsigned long pressTime = 0;
unsigned long debounceTime = 0;
unsigned long printTime = 0;
unsigned long blinkTime = 0;

bool lastReading = HIGH;
bool buttonState = HIGH;
bool longPressDone = false;
bool ledState = false;

void setup() {
  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(LED, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  unsigned long now = millis();
  bool reading = digitalRead(BUTTON);

  if (reading != lastReading) debounceTime = now;

  if (now - debounceTime >= 50 && reading != buttonState) {
    buttonState = reading;

    if (buttonState == LOW) {
      pressTime = now;
      longPressDone = false;
    } else if (!longPressDone) {
      if (state == STOPPED) {
        savedTime = 0;
        startTime = now;
        state = RUNNING;
      } else if (state == RUNNING) {
        savedTime += now - startTime;
        state = PAUSED;
      } else {
        startTime = now;
        state = RUNNING;
      }
    }
  }
  lastReading = reading;

  if (buttonState == LOW && !longPressDone &&
      now - pressTime >= 1000) {
    state = STOPPED;
    savedTime = 0;
    longPressDone = true;
  }

  if (state == STOPPED) {
    digitalWrite(LED, LOW);
  } else if (state == RUNNING) {
    digitalWrite(LED, HIGH);
  } else if (now - blinkTime >= 300) {
    blinkTime = now;
    ledState = !ledState;
    digitalWrite(LED, ledState);
  }

  if (state != STOPPED && now - printTime >= 100) {
    printTime = now;
    unsigned long elapsed = savedTime;
    if (state == RUNNING) elapsed += now - startTime;

    unsigned long minutes = elapsed / 60000;
    unsigned long seconds = (elapsed / 1000) % 60;
    unsigned long ms = elapsed % 1000;

    if (minutes < 10) Serial.print('0');
    Serial.print(minutes);
    Serial.print(':');
    if (seconds < 10) Serial.print('0');
    Serial.print(seconds);
    Serial.print('.');
    if (ms < 100) Serial.print('0');
    if (ms < 10) Serial.print('0');
    Serial.println(ms);
  }
}

#elif ACTIVE_TASK == 4

const int CAR_GREEN = 11;
const int CAR_YELLOW = 10;
const int CAR_RED = 9;
const int PED_GREEN = 8;
const int PED_RED = 7;
const int BUTTON = 6;
const int SERVICE_LED = 13;

enum TrafficState {
  IDLE, CAR_GO, CAR_WAIT, ALL_RED_1,
  PED_GO, PED_BLINK, ALL_RED_2
};

TrafficState state = IDLE;
unsigned long stateTime = 0;
unsigned long buttonTime = 0;
unsigned long serviceTime = 0;
unsigned long pedBlinkTime = 0;

bool lastReading = HIGH;
bool buttonState = HIGH;
bool serviceState = false;
bool pedState = true;

void changeState(TrafficState newState) {
  Serial.print("t=");
  Serial.print(millis());
  Serial.print(" ");
  Serial.print((int)state);
  Serial.print(" -> ");
  Serial.println((int)newState);

  state = newState;
  stateTime = millis();
}

void setup() {
  pinMode(CAR_GREEN, OUTPUT);
  pinMode(CAR_YELLOW, OUTPUT);
  pinMode(CAR_RED, OUTPUT);
  pinMode(PED_GREEN, OUTPUT);
  pinMode(PED_RED, OUTPUT);
  pinMode(SERVICE_LED, OUTPUT);
  pinMode(BUTTON, INPUT_PULLUP);
  Serial.begin(9600);

  digitalWrite(PED_RED, HIGH);
}

void loop() {
  unsigned long now = millis();

  if (now - serviceTime >= 250) {
    serviceTime = now;
    serviceState = !serviceState;
    digitalWrite(SERVICE_LED, serviceState);
  }

  bool reading = digitalRead(BUTTON);
  if (reading != lastReading) buttonTime = now;

  if (now - buttonTime >= 40 && reading != buttonState) {
    buttonState = reading;
    if (buttonState == LOW && state == IDLE) {
      changeState(CAR_GO);
    }
  }
  lastReading = reading;

  switch (state) {
    case IDLE:
      digitalWrite(CAR_GREEN, LOW);
      digitalWrite(CAR_YELLOW, LOW);
      digitalWrite(CAR_RED, LOW);
      digitalWrite(PED_GREEN, LOW);
      digitalWrite(PED_RED, HIGH);
      break;

    case CAR_GO:
      digitalWrite(CAR_GREEN, HIGH);
      digitalWrite(CAR_YELLOW, LOW);
      digitalWrite(CAR_RED, LOW);
      digitalWrite(PED_GREEN, LOW);
      digitalWrite(PED_RED, HIGH);
      if (now - stateTime >= 5000) changeState(CAR_WAIT);
      break;

    case CAR_WAIT:
      digitalWrite(CAR_GREEN, LOW);
      digitalWrite(CAR_YELLOW, HIGH);
      if (now - stateTime >= 2000) changeState(ALL_RED_1);
      break;

    case ALL_RED_1:
      digitalWrite(CAR_YELLOW, LOW);
      digitalWrite(CAR_RED, HIGH);
      if (now - stateTime >= 1000) changeState(PED_GO);
      break;

    case PED_GO:
      digitalWrite(PED_GREEN, HIGH);
      digitalWrite(PED_RED, LOW);
      if (now - stateTime >= 4000) {
        pedBlinkTime = now;
        pedState = true;
        changeState(PED_BLINK);
      }
      break;

    case PED_BLINK:
      if (now - pedBlinkTime >= 250) {
        pedBlinkTime = now;
        pedState = !pedState;
        digitalWrite(PED_GREEN, pedState);
      }
      if (now - stateTime >= 3000) changeState(ALL_RED_2);
      break;

    case ALL_RED_2:
      digitalWrite(PED_GREEN, LOW);
      digitalWrite(PED_RED, HIGH);
      if (now - stateTime >= 1000) {
        digitalWrite(CAR_RED, LOW);
        changeState(IDLE);
      }
      break;
  }
}

#elif ACTIVE_TASK == 5

const int BUTTON = 7;
const int LED = 13;

struct Task {
  void (*handler)();
  unsigned long period;
  unsigned long lastRun;
  bool enabled;
  bool oneShot;
  unsigned long runCount;
  unsigned long maxDuration;
};

void task1() {
  digitalWrite(LED, !digitalRead(LED));
}

void task2() {
  Serial.println("Task 2");
}

void task3() {
  Serial.print("Potentiometer: ");
  Serial.println(analogRead(A0));
}

void task4() {
  Serial.println("One-time task");
}

Task tasks[4] = {
  {task1, 500, 0, true, false, 0, 0},
  {task2, 1000, 0, true, false, 0, 0},
  {task3, 2000, 0, true, false, 0, 0},
  {task4, 5000, 0, true, true, 0, 0}
};

bool lastButton = HIGH;
unsigned long buttonTime = 0;

void enableTask(int index) {
  if (index >= 0 && index < 4) tasks[index].enabled = true;
}

void disableTask(int index) {
  if (index >= 0 && index < 4) tasks[index].enabled = false;
}

void runScheduler() {
  unsigned long now = millis();

  bool button = digitalRead(BUTTON);
  if (button == LOW && lastButton == HIGH &&
      now - buttonTime >= 200) {
    buttonTime = now;
    if (tasks[1].enabled) disableTask(1);
    else enableTask(1);
  }
  lastButton = button;

  for (int i = 0; i < 4; i++) {
    if (tasks[i].enabled &&
        now - tasks[i].lastRun >= tasks[i].period) {

      unsigned long start = micros();
      tasks[i].handler();
      unsigned long duration = micros() - start;

      tasks[i].lastRun = now;
      tasks[i].runCount++;

      if (duration > tasks[i].maxDuration)
        tasks[i].maxDuration = duration;

      if (tasks[i].oneShot)
        tasks[i].enabled = false;
    }
  }

  static unsigned long printTime = 0;
  if (now - printTime >= 5000) {
    printTime = now;
    for (int i = 0; i < 4; i++) {
      Serial.print("Task ");
      Serial.print(i);
      Serial.print(", runs: ");
      Serial.print(tasks[i].runCount);
      Serial.print(", max time: ");
      Serial.println(tasks[i].maxDuration);
    }
  }
}

void setup() {
  pinMode(LED, OUTPUT);
  pinMode(BUTTON, INPUT_PULLUP);
  Serial.begin(9600);
}

void loop() {
  runScheduler();
}

#elif ACTIVE_TASK == 6

const int LED1 = 11;
const int LED2 = 10;
const int BUTTON = 7;

unsigned long blinkTime = 0;
unsigned long readTime = 0;
unsigned long alarmTime = 0;
unsigned long readInterval = 2000;

bool ledState = false;
bool alarmState = false;
int errors = 0;

void setup() {
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(BUTTON, INPUT_PULLUP);
  Serial.begin(9600);
  dht.begin();
}

void loop() {
  unsigned long now = millis();

  if (now - blinkTime >= 100) {
    blinkTime = now;
    ledState = !ledState;
    digitalWrite(LED1, ledState);
  }

  if (errors < 3) {
    digitalWrite(LED2, !digitalRead(BUTTON));
  }

  if (now - readTime >= readInterval) {
    readTime = now;
    unsigned long start = micros();

    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    unsigned long readDuration = micros() - start;

    Serial.print("DHT read time: ");
    Serial.print(readDuration);
    Serial.println(" us");

    if (isnan(temperature) || isnan(humidity)) {
      errors++;
      Serial.println("Sensor error");

      if (errors >= 3) {
        readInterval += 1000;
      }
    } else {
      errors = 0;
      readInterval = 2000;

      Serial.print("Temperature: ");
      Serial.println(temperature);
      Serial.print("Humidity: ");
      Serial.println(humidity);
    }
  }

  if (errors >= 3 && now - alarmTime >= 100) {
    alarmTime = now;
    alarmState = !alarmState;
    digitalWrite(LED2, alarmState);
  }
}

#else
#error "ACTIVE_TASK должен быть от 1 до 6"
#endif
