#include <Arduino.h>
#include <avr/wdt.h>
#include <EEPROM.h>
#include <avr/interrupt.h>

#define ACTIVE_TASK 1

const uint8_t LED1 = 2;
const uint8_t LED2 = 3;
const uint8_t LED3 = 4;
const uint8_t LED_SERV = 13;
const uint8_t BTN1 = 5;
const uint8_t BTN2 = 6;
const uint8_t BTN3 = 7;
const uint8_t POT = A0;
const uint8_t BUZZER = 9;

volatile bool led1State = false;
volatile unsigned long msCounter = 0;
volatile unsigned long pulseCount6 = 0;
volatile unsigned long pulseCount8 = 0;

volatile unsigned long riseTime = 0;
volatile unsigned long periodTime = 0;
volatile bool periodReady = false;

volatile bool rpmReady8 = false;
volatile unsigned long rpmValue8 = 0;
volatile bool measureReady9 = false;
volatile unsigned long countValue9 = 0;
volatile unsigned long frequencyValue9 = 0;

ISR(TIMER1_COMPA_vect) {
#if ACTIVE_TASK == 1
    led1State = !led1State;
    digitalWrite(LED1, led1State);
#elif ACTIVE_TASK == 2 || ACTIVE_TASK == 3
    msCounter++;
#endif
}

ISR(TIMER1_OVF_vect) {
#if ACTIVE_TASK == 6
    pulseCount6++;
#elif ACTIVE_TASK == 8
    pulseCount8++;
#endif
}

void periodHandler9() {
    if (digitalRead(BTN1) == HIGH) {
        riseTime = micros();
    } else if (riseTime > 0) {
        periodTime = micros() - riseTime;
        periodReady = true;
        riseTime = 0;
    }
}

ISR(TIMER0_COMPA_vect) {
#if ACTIVE_TASK == 8
    static uint8_t counter = 0;
    counter++;

    if (counter >= 62) {
        counter = 0;

        noInterrupts();
        unsigned long current = TCNT1;
        unsigned long overflows = pulseCount8;
        TCNT1 = 0;
        pulseCount8 = 0;
        interrupts();

        rpmValue8 = (overflows * 65536UL + current) * 60UL;
        rpmReady8 = true;
    }
#elif ACTIVE_TASK == 9
    static uint8_t counter = 0;
    counter++;

    if (counter >= 62) {
        counter = 0;

        noInterrupts();
        unsigned long current = TCNT1;
        TCNT1 = 0;
        unsigned long measuredPeriod = periodTime;
        periodReady = false;
        interrupts();

        countValue9 = current;
        frequencyValue9 = measuredPeriod > 0 ? 1000000UL / measuredPeriod : 0;
        measureReady9 = true;
    }
#endif
}

void setup() {
    Serial.begin(9600);

    pinMode(LED1, OUTPUT);
    pinMode(LED2, OUTPUT);
    pinMode(LED3, OUTPUT);
    pinMode(LED_SERV, OUTPUT);

    pinMode(BTN1, INPUT_PULLUP);
    pinMode(BTN2, INPUT_PULLUP);
    pinMode(BTN3, INPUT_PULLUP);

    pinMode(BUZZER, OUTPUT);

    switch (ACTIVE_TASK) {
        case 1:
            TCCR1A = 0;
            TCCR1B = (1 << WGM12) | (1 << CS12);
            OCR1A = 62499;
            TIMSK1 = (1 << OCIE1A);
            break;

        case 2:
            TCCR1A = 0;
            TCCR1B = (1 << WGM12);
            OCR1A = 15624;
            TIMSK1 = (1 << OCIE1A);
            break;

        case 3:
            TCCR1A = 0;
            TCCR1B = (1 << WGM12) | (1 << CS11);
            OCR1A = 1999;
            TIMSK1 = (1 << OCIE1A);
            break;

        case 4:
            TCCR1A = (1 << COM1A0);
            TCCR1B = (1 << WGM12) | (1 << CS10);
            break;

        case 5:
            TCCR1A = (1 << COM1A1) | (1 << WGM11);
            TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS10);
            ICR1 = 4095;
            break;

        case 6:
            TCCR1A = 0;
            TCCR1B = (1 << CS12) | (1 << CS11) | (1 << CS10);
            TIMSK1 = (1 << TOIE1);
            break;

        case 7: {
            wdt_enable(WDTO_2S);

            uint16_t bootCount = EEPROM.read(0);
            bootCount |= (uint16_t)EEPROM.read(1) << 8;
            bootCount++;

            EEPROM.write(0, bootCount & 0xFF);
            EEPROM.write(1, (bootCount >> 8) & 0xFF);

            Serial.print("Boot count: ");
            Serial.println(bootCount);

            attachInterrupt(digitalPinToInterrupt(2), []() {
                while (true) {
                }
            }, FALLING);
            break;
        }

        case 8:
            TCCR1A = 0;
            TCCR1B = (1 << CS12) | (1 << CS11) | (1 << CS10);
            TIMSK1 = (1 << TOIE1);

            TCCR0A = (1 << WGM01);
            TCCR0B = (1 << CS01);
            OCR0A = 124;
            TIMSK0 = (1 << OCIE0A);
            break;

        case 9:
            TCCR1A = 0;
            TCCR1B = (1 << CS12) | (1 << CS11) | (1 << CS10);

            attachInterrupt(digitalPinToInterrupt(2), periodHandler9, CHANGE);

            TCCR0A = (1 << WGM01);
            TCCR0B = (1 << CS01);
            OCR0A = 124;
            TIMSK0 = (1 << OCIE0A);
            break;
    }
}

void task1() {
    static unsigned long startTime = 0;
    static unsigned long count = 0;
    static bool started = false;

    unsigned long now = millis();

    if (!started) {
        startTime = now;
        started = true;
    }

    if (now - startTime >= 60000) {
        noInterrupts();
        unsigned long result = count;
        interrupts();

        Serial.print("Count: ");
        Serial.print(result);
        Serial.print(" Error: ");
        Serial.println((int)result - 120);

        startTime = now;
        count = 0;
    }

    count++;
    delay(3000);
}

void task2() {
    static uint8_t prescalerIdx = 0;
    static unsigned long lastChange = 0;
    static unsigned long blinkStart = 0;
    static uint8_t blinkCount = 0;

    unsigned long now = millis();
    const uint16_t prescalers[] = {1, 8, 64, 256, 1024};
    const uint8_t clockBits[] = {1, 2, 3, 4, 5};

    if (now - lastChange >= 20000) {
        lastChange = now;

        TCCR1B = (TCCR1B & 0xF8) | clockBits[prescalerIdx];

        Serial.print("Prescaler: ");
        Serial.println(prescalers[prescalerIdx]);

        prescalerIdx = (prescalerIdx + 1) % 5;
        blinkCount = 0;
        blinkStart = now;
    }

    if (led1State && blinkCount < 20) {
        blinkCount++;

        if (blinkCount == 20) {
            Serial.print("Period: ");
            Serial.println((now - blinkStart) / 20.0);
        }
    }
}

void task3() {
    enum State { STOPPED, RUNNING, PAUSED };
    static State state = STOPPED;
    static unsigned long lastDisplay = 0;
    static bool btnPrev = HIGH;

    unsigned long now = millis();
    bool btnCurr = digitalRead(BTN1);

    if (btnPrev == HIGH && btnCurr == LOW) {
        if (state == STOPPED) {
            state = RUNNING;
        } else if (state == RUNNING) {
            state = PAUSED;
        } else {
            state = RUNNING;
            msCounter = 0;
        }
    }
    btnPrev = btnCurr;

    if (state == RUNNING && now - lastDisplay >= 100) {
        lastDisplay = now;

        noInterrupts();
        unsigned long ms = msCounter;
        interrupts();

        unsigned long minutes = ms / 60000;
        unsigned long seconds = (ms % 60000) / 1000;
        unsigned long millisPart = ms % 1000;

        if (minutes < 10) Serial.print('0');
        Serial.print(minutes);
        Serial.print(':');
        if (seconds < 10) Serial.print('0');
        Serial.print(seconds);
        Serial.print('.');
        if (millisPart < 100) Serial.print('0');
        if (millisPart < 10) Serial.print('0');
        Serial.println(millisPart);
    }
}

void task4() {
    static unsigned long lastPrint = 0;
    unsigned long now = millis();

    int potVal = analogRead(POT);
    unsigned long freq = 100 + (potVal * 4900L / 1023);
    unsigned long ocr = 16000000UL / (2UL * freq) - 1;

    OCR1A = ocr;

    if (now - lastPrint >= 500) {
        lastPrint = now;
        Serial.print("Freq: ");
        Serial.println(freq);
    }
}

void task5() {
    static unsigned long lastPrint = 0;
    static uint16_t brightness = 0;
    static int8_t direction = 1;

    unsigned long now = millis();

    brightness += direction;
    if (brightness >= 4095) direction = -1;
    if (brightness == 0) direction = 1;

    OCR1A = brightness;
    analogWrite(LED2, brightness >> 4);

    if (now - lastPrint >= 500) {
        lastPrint = now;

        Serial.print("16-bit: ");
        Serial.print(brightness);
        Serial.print(" 8-bit: ");
        Serial.println(brightness >> 4);
    }
}

void task6() {
    static unsigned long lastSec = 0;
    unsigned long now = millis();

    if (now - lastSec >= 1000) {
        lastSec = now;

        noInterrupts();
        unsigned long count = TCNT1;
        unsigned long overflows = pulseCount6;
        TCNT1 = 0;
        pulseCount6 = 0;
        interrupts();

        unsigned long total = overflows * 65536UL + count;
        Serial.println(total);
    }
}

void task7() {
    wdt_reset();
    digitalWrite(LED_SERV, !digitalRead(LED_SERV));
    delay(500);
}

void task8() {
    static unsigned long lastPrint = 0;
    unsigned long now = millis();

    if (rpmReady8) {
        noInterrupts();
        unsigned long rpm = rpmValue8;
        rpmReady8 = false;
        interrupts();

        Serial.println(rpm);
    }

    if (now - lastPrint >= 1000) {
        lastPrint = now;

        unsigned long cycleStart = micros();
        delay(10);
        unsigned long cycleTime = micros() - cycleStart;

        Serial.print("Cycle time: ");
        Serial.println(cycleTime);
    }
}

void task9() {
    static unsigned long lastPrint = 0;
    unsigned long now = millis();

    if (measureReady9) {
        noInterrupts();
        unsigned long count = countValue9;
        unsigned long frequency = frequencyValue9;
        measureReady9 = false;
        interrupts();

        Serial.print("Count: ");
        Serial.print(count);

        if (frequency > 0) {
            Serial.print(" Period: ");
            Serial.println(frequency);
        } else {
            Serial.println();
        }
    }

    if (now - lastPrint >= 1000) {
        lastPrint = now;
        Serial.println("Task 9 running");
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
