
#include <Arduino.h>
#include <avr/sleep.h>
#include <avr/power.h>
#include <avr/interrupt.h>

#define ACTIVE_TASK 1
#define TASK2_MODE 'B'
#define TASK8_MODE 'A'

// Пины кнопок
const uint8_t BTN1 = 2;
const uint8_t BTN2 = 3;
const uint8_t BTN3 = 8;

// Пины светодиодов
const uint8_t LED1 = 4;
const uint8_t LED2 = 5;
const uint8_t LED3 = 6;
const uint8_t LED_SERV = 7;

const uint8_t RGB_R = 9;
const uint8_t RGB_G = 10;
const uint8_t RGB_B = 11;
const uint8_t TRIG = 12;

// Задание 1
volatile bool ledState1 = false;
volatile unsigned long lastInt1 = 0;

void int0Handler1() {
    unsigned long now = micros();

    if (now - lastInt1 > 5000) {
        ledState1 = !ledState1;
        lastInt1 = now;
    }
}

// Задание 2
volatile int count2 = 0;
volatile unsigned long react2_int = 0;
unsigned long pressTime2 = 0;

void int0Handler2() {
    if (micros() - lastInt1 > 5000) {
        count2++;

        if (pressTime2 > 0) {
            react2_int = micros() - pressTime2;
        }

        lastInt1 = micros();
    }
}

// Задание 3
volatile bool flagRed3 = false;
volatile unsigned long redStart3 = 0;
volatile bool flagBlink3 = false;
volatile unsigned long blinkReq3 = 0;

void int0Handler3() {
    flagRed3 = true;
    redStart3 = millis();
}

void int1Handler3() {
    flagBlink3 = true;
    blinkReq3 = millis();
}

// Задание 4
volatile unsigned long pulseCount4 = 0;

void int0Handler4() {
    pulseCount4++;
}

// Задание 5
volatile unsigned long pressStart5 = 0;
volatile bool pressReady5 = false;
volatile unsigned long pressDuration5 = 0;
volatile unsigned long lastChange5 = 0;

void int0Handler5() {
    unsigned long now = micros();

    if (now - lastChange5 < 5000) return;
    lastChange5 = now;

    if (digitalRead(BTN1) == LOW) {
        pressStart5 = now;
    } else if (pressStart5 > 0) {
        pressDuration5 = now - pressStart5;
        pressReady5 = true;
        pressStart5 = 0;
    }
}

// Задание 6
void int0Handler6() {
}

// Задание 7
volatile bool btn7_1 = false;
volatile bool btn7_2 = false;
volatile bool btn7_3 = false;

void int0Handler7() {
    btn7_1 = true;
}

void int1Handler7() {
    btn7_2 = true;
}

ISR(PCINT0_vect) {
    static uint8_t prev = PINB;
    uint8_t curr = PINB;
    uint8_t changed = prev ^ curr;

    if (changed & (1 << PB0)) {
        if (!(curr & (1 << PB0))) {
            btn7_3 = true;
        }
    }

    prev = curr;
}

// Задание 8
volatile int encCount8 = 0;
volatile uint8_t encState8 = 0;

void int0Handler8() {
    uint8_t a = digitalRead(BTN1);
    uint8_t b = digitalRead(BTN2);

    encState8 = (encState8 << 2) | (a << 1) | b;

    if (encState8 == 0b0010 || encState8 == 0b1011 ||
        encState8 == 0b1101 || encState8 == 0b0100) {
        encCount8++;
    } else if (encState8 == 0b0001 || encState8 == 0b0111 ||
               encState8 == 0b1110 || encState8 == 0b1000) {
        encCount8--;
    }
}

void int1Handler8() {
    int0Handler8();
}

// Задание 9
volatile unsigned long echoStart9 = 0;
volatile unsigned long echoDuration9 = 0;
volatile bool echoReady9 = false;

void int0Handler9() {
    if (digitalRead(BTN1) == HIGH) {
        echoStart9 = micros();
    } else {
        echoDuration9 = micros() - echoStart9;
        echoReady9 = true;
    }
}

// Перевод кода Морзе в букву
void decodeMorse(String code) {
    if (code == ".-") Serial.println("A");
    else if (code == "-...") Serial.println("B");
    else if (code == "-.-.") Serial.println("C");
    else if (code == "-..") Serial.println("D");
    else if (code == ".") Serial.println("E");
    else if (code == "..-.") Serial.println("F");
    else if (code == "--.") Serial.println("G");
    else if (code == "....") Serial.println("H");
    else if (code == "..") Serial.println("I");
    else if (code == ".---") Serial.println("J");
    else if (code == "-.-") Serial.println("K");
    else if (code == ".-..") Serial.println("L");
    else if (code == "--") Serial.println("M");
    else if (code == "-.") Serial.println("N");
    else if (code == "---") Serial.println("O");
    else if (code == ".--.") Serial.println("P");
    else if (code == "--.-") Serial.println("Q");
    else if (code == ".-.") Serial.println("R");
    else if (code == "...") Serial.println("S");
    else if (code == "-") Serial.println("T");
    else if (code == "..-") Serial.println("U");
    else if (code == "...-") Serial.println("V");
    else if (code == ".--") Serial.println("W");
    else if (code == "-..-") Serial.println("X");
    else if (code == "-.--") Serial.println("Y");
    else if (code == "--..") Serial.println("Z");
    else Serial.println("?");
}

void setup() {
    Serial.begin(9600);

    pinMode(BTN1, INPUT_PULLUP);
    pinMode(BTN2, INPUT_PULLUP);
    pinMode(BTN3, INPUT_PULLUP);

    pinMode(LED1, OUTPUT);
    pinMode(LED2, OUTPUT);
    pinMode(LED3, OUTPUT);
    pinMode(LED_SERV, OUTPUT);

    pinMode(RGB_R, OUTPUT);
    pinMode(RGB_G, OUTPUT);
    pinMode(RGB_B, OUTPUT);
    pinMode(TRIG, OUTPUT);

    switch (ACTIVE_TASK) {
        case 1:
            attachInterrupt(digitalPinToInterrupt(BTN1), int0Handler1, FALLING);
            break;

        case 2:
            attachInterrupt(digitalPinToInterrupt(BTN1), int0Handler2, FALLING);
            break;

        case 3:
            attachInterrupt(digitalPinToInterrupt(BTN1), int0Handler3, FALLING);
            attachInterrupt(digitalPinToInterrupt(BTN2), int1Handler3, FALLING);
            break;

        case 4:
            attachInterrupt(digitalPinToInterrupt(BTN1), int0Handler4, CHANGE);
            break;

        case 5:
            attachInterrupt(digitalPinToInterrupt(BTN1), int0Handler5, CHANGE);
            break;

        case 6:
            attachInterrupt(digitalPinToInterrupt(BTN1), int0Handler6, LOW);
            set_sleep_mode(SLEEP_MODE_PWR_DOWN);
            break;

        case 7:
            attachInterrupt(digitalPinToInterrupt(BTN1), int0Handler7, FALLING);
            attachInterrupt(digitalPinToInterrupt(BTN2), int1Handler7, FALLING);
            PCICR |= (1 << PCIE0);
            PCMSK0 |= (1 << PCINT0);
            break;

        case 8:
            attachInterrupt(digitalPinToInterrupt(BTN1), int0Handler8, CHANGE);
            attachInterrupt(digitalPinToInterrupt(BTN2), int1Handler8, CHANGE);
            break;

        case 9:
            attachInterrupt(digitalPinToInterrupt(BTN1), int0Handler9, CHANGE);
            break;
    }
}

void task1() {
    digitalWrite(LED1, ledState1);
}

void task2() {
    if (TASK2_MODE == 'A') {
        if (digitalRead(BTN1) == LOW && pressTime2 == 0) {
            pressTime2 = millis();
            count2++;

            digitalWrite(LED1, HIGH);
            Serial.print("Poll count: ");
            Serial.println(count2);
        } else if (digitalRead(BTN1) == HIGH) {
            pressTime2 = 0;
            digitalWrite(LED1, LOW);
        }

        delay(200);
    } else {
        if (digitalRead(BTN1) == LOW && pressTime2 == 0) {
            pressTime2 = micros();
        } else if (digitalRead(BTN1) == HIGH) {
            pressTime2 = 0;
        }

        if (react2_int > 0) {
            Serial.print("Int count: ");
            Serial.print(count2);
            Serial.print(" React: ");
            Serial.println(react2_int);
            react2_int = 0;
        }

        delay(200);
    }
}

void task3() {
    unsigned long now = millis();
    unsigned long phase = now % 4000;

    int bright;
    if (phase < 2000) {
        bright = phase * 255 / 2000;
    } else {
        bright = (4000 - phase) * 255 / 2000;
    }

    analogWrite(RGB_B, bright);

    if (flagRed3) {
        analogWrite(RGB_R, 255);

        if (now - redStart3 > 2000) {
            flagRed3 = false;
            analogWrite(RGB_R, 0);
        }
    }

    if (flagBlink3) {
        unsigned long p = now % 4000;

        if (p == 0 || now - blinkReq3 > 4000) {
            for (int i = 0; i < 5; i++) {
                analogWrite(RGB_B, 255);
                delay(100);
                analogWrite(RGB_B, 0);
                delay(100);
            }

            flagBlink3 = false;
        }
    }
}

void task4() {
    static unsigned long lastSec = 0;
    static unsigned long lastBlink = 0;
    static bool blinkState = false;

    unsigned long now = millis();

    if (now - lastBlink >= 250) {
        lastBlink = now;
        blinkState = !blinkState;
        digitalWrite(LED_SERV, blinkState);
    }

    if (now - lastSec >= 1000) {
        lastSec = now;

        noInterrupts();
        unsigned long cnt = pulseCount4;
        pulseCount4 = 0;
        interrupts();

        Serial.println(cnt);

        if (cnt < 2) {
            digitalWrite(RGB_G, HIGH);
            digitalWrite(RGB_R, LOW);
            digitalWrite(RGB_B, LOW);
        } else if (cnt <= 20) {
            digitalWrite(RGB_G, HIGH);
            digitalWrite(RGB_R, HIGH);
            digitalWrite(RGB_B, LOW);
        } else {
            digitalWrite(RGB_G, LOW);
            digitalWrite(RGB_R, HIGH);
            digitalWrite(RGB_B, LOW);
        }
    }
}

void task5() {
    static String currentSymbol = "";
    static unsigned long lastPressTime = 0;

    if (pressReady5) {
        pressReady5 = false;
        unsigned long dur = pressDuration5;

        Serial.print("Dur: ");
        Serial.println(dur);

        if (dur < 300000) {
            currentSymbol += ".";
        } else if (dur < 1000000) {
            currentSymbol += "-";
        } else {
            currentSymbol += " ";
        }

        lastPressTime = millis();
    }

    if (currentSymbol.length() > 0 && millis() - lastPressTime > 1500) {
        Serial.print("Code: ");
        Serial.println(currentSymbol);

        decodeMorse(currentSymbol);
        currentSymbol = "";
    }
}

void task6() {
    static bool justWokeUp = false;
    static unsigned long wakeTime = 0;

    if (!justWokeUp) {
        justWokeUp = true;
        wakeTime = millis();

        Serial.println("Awake!");
        digitalWrite(LED1, HIGH);
    }

    if (millis() - wakeTime > 5000) {
        digitalWrite(LED1, LOW);
        Serial.println("Sleeping...");
        Serial.flush();

        power_adc_disable();
        sleep_enable();
        sleep_cpu();
        sleep_disable();
        power_adc_enable();

        justWokeUp = false;
    }
}

void task7() {
    if (btn7_1) {
        Serial.println("INT0");
        digitalWrite(LED1, !digitalRead(LED1));
        btn7_1 = false;
    }

    if (btn7_2) {
        Serial.println("INT1");
        digitalWrite(LED2, !digitalRead(LED2));
        btn7_2 = false;
    }

    if (btn7_3) {
        Serial.println("PCINT0");
        digitalWrite(LED3, !digitalRead(LED3));
        btn7_3 = false;
    }
}

void task8() {
    if (TASK8_MODE == 'A') {
        noInterrupts();
        int cnt = encCount8;
        interrupts();

        Serial.println(cnt);
    } else {
        static uint8_t state = 0;
        static int cnt = 0;

        uint8_t a = digitalRead(BTN1);
        uint8_t b = digitalRead(BTN2);

        state = (state << 2) | (a << 1) | b;

        if (state == 0b0010 || state == 0b1011 ||
            state == 0b1101 || state == 0b0100) {
            cnt++;
        } else if (state == 0b0001 || state == 0b0111 ||
                   state == 0b1110 || state == 0b1000) {
            cnt--;
        }

        Serial.println(cnt);
    }

    delay(200);
}

void task9() {
    static unsigned long lastMeasure = 0;
    static unsigned long lastBlink = 0;
    static bool blinkState = false;
    static long dists[3] = {0, 0, 0};
    static uint8_t idx = 0;

    unsigned long now = millis();

    if (now - lastBlink >= 250) {
        lastBlink = now;
        blinkState = !blinkState;
        digitalWrite(LED_SERV, blinkState);
    }

    if (now - lastMeasure >= 100) {
        lastMeasure = now;
        echoReady9 = false;

        digitalWrite(TRIG, LOW);
        delayMicroseconds(2);
        digitalWrite(TRIG, HIGH);
        delayMicroseconds(10);
        digitalWrite(TRIG, LOW);

        unsigned long startWait = micros();
        while (!echoReady9 && micros() - startWait < 30000) {
        }

        if (echoReady9) {
            long d = echoDuration9 / 58;
            dists[idx] = d;
            idx = (idx + 1) % 3;

            long a = dists[0];
            long b = dists[1];
            long c = dists[2];
            long med = a;

            if ((a <= b && b <= c) || (c <= b && b <= a)) {
                med = b;
            } else if ((a <= c && c <= b) || (b <= c && c <= a)) {
                med = c;
            }

            Serial.println(med);
        } else {
            Serial.println("Timeout");
        }
    }
}

void loop() {
    switch (ACTIVE_TASK) {
        case 1: task1(); break;
        case 2: task2(); break;
        case 3: task3(); break;
        case 4: task4(); break;
        case 5: task5(); break;
        case 6: task6(); break;
        case 7: task7(); break;
        case 8: task8(); break;
        case 9: task9(); break;
    }
}
