#include <Arduino.h>

// Segment pins
#define SEG_C A3
#define SEG_P 3
#define SEG_E A4
#define SEG_D 5
#define SEG_G 6
#define SEG_B 7
#define SEG_F 8
#define SEG_A 9

// Digit control pins
#define DISPLAY_1 13
#define DISPLAY_2 12
#define DISPLAY_3 11
#define DISPLAY_4 10

// Sensor (interrupts only on pins 2,3)
#define TRIGGER 4
#define ECHO 2

// display vars
int currentNumber = 0;
unsigned long lastUpdate = 0;

// sensor vars
volatile unsigned long echoEnd = 0;
volatile bool newMeasurement = false;

// new
volatile unsigned long echoStart = 0;
volatile unsigned long duration = 0;
volatile bool measurementReady = false;

unsigned long lastTrigger = 0;

void echoRising();
void echoFalling();

// Segment table for digits 0-9
const byte digitMap[10][7] = {
    {1, 1, 1, 1, 1, 1, 0}, // 0
    {0, 1, 1, 0, 0, 0, 0}, // 1
    {1, 1, 0, 1, 1, 0, 1}, // 2
    {1, 1, 1, 1, 0, 0, 1}, // 3
    {0, 1, 1, 0, 0, 1, 1}, // 4
    {1, 0, 1, 1, 0, 1, 1}, // 5
    {1, 0, 1, 1, 1, 1, 1}, // 6
    {1, 1, 1, 0, 0, 0, 0}, // 7
    {1, 1, 1, 1, 1, 1, 1}, // 8
    {1, 1, 1, 1, 0, 1, 1}  // 9
};

void echoISR()
{
    if (digitalRead(ECHO) == HIGH)
    {
        echoStart = micros(); // rising edge
    }
    else
    {
        echoEnd = micros(); // falling edge
        newMeasurement = true;
    }
}

void echoRising()
{
    echoStart = micros();
    attachInterrupt(digitalPinToInterrupt(ECHO), echoFalling, FALLING);
}

void echoFalling()
{
    duration = micros() - echoStart;
    measurementReady = true;
    attachInterrupt(digitalPinToInterrupt(ECHO), echoRising, RISING);
}

void setup()
{
    pinMode(SEG_A, OUTPUT);
    pinMode(SEG_B, OUTPUT);
    pinMode(SEG_C, OUTPUT);
    pinMode(SEG_D, OUTPUT);
    pinMode(SEG_E, OUTPUT);
    pinMode(SEG_F, OUTPUT);
    pinMode(SEG_G, OUTPUT);
    pinMode(SEG_P, OUTPUT);

    pinMode(DISPLAY_1, OUTPUT);
    pinMode(DISPLAY_2, OUTPUT);
    pinMode(DISPLAY_3, OUTPUT);
    pinMode(DISPLAY_4, OUTPUT);

    pinMode(TRIGGER, OUTPUT);
    pinMode(ECHO, INPUT);

    // attachInterrupt(digitalPinToInterrupt(ECHO), echoISR, CHANGE);
    attachInterrupt(digitalPinToInterrupt(ECHO), echoRising, RISING);
}

void triggerSensor()
{
    digitalWrite(TRIGGER, LOW);
    delayMicroseconds(2);

    digitalWrite(TRIGGER, HIGH);
    delayMicroseconds(10);

    digitalWrite(TRIGGER, LOW);
}

void setSegments(int digit)
{
    digitalWrite(SEG_A, digitMap[digit][0]);
    digitalWrite(SEG_B, digitMap[digit][1]);
    digitalWrite(SEG_C, digitMap[digit][2]);
    digitalWrite(SEG_D, digitMap[digit][3]);
    digitalWrite(SEG_E, digitMap[digit][4]);
    digitalWrite(SEG_F, digitMap[digit][5]);
    digitalWrite(SEG_G, digitMap[digit][6]);
}

void disableAllDisplays()
{
    digitalWrite(DISPLAY_1, LOW);
    digitalWrite(DISPLAY_2, LOW);
    digitalWrite(DISPLAY_3, LOW);
    digitalWrite(DISPLAY_4, LOW);
}

void blankSegments()
{
    digitalWrite(SEG_A, LOW);
    digitalWrite(SEG_B, LOW);
    digitalWrite(SEG_C, LOW);
    digitalWrite(SEG_D, LOW);
    digitalWrite(SEG_E, LOW);
    digitalWrite(SEG_F, LOW);
    digitalWrite(SEG_G, LOW);
}

void refreshDisplay()
{
    static int currentDigit = 0;

    int digits[4];
    digits[0] = (currentNumber / 1000) % 10;
    digits[1] = (currentNumber / 100) % 10;
    digits[2] = (currentNumber / 10) % 10;
    digits[3] = currentNumber % 10;

    disableAllDisplays();

    // Determine if this digit should be blank
    bool blank = false;

    if (currentDigit == 0 && digits[0] == 0 && currentNumber < 1000)
        blank = true;

    if (currentDigit == 1 && digits[1] == 0 && currentNumber < 100)
        blank = true;

    if (currentDigit == 2 && digits[2] == 0 && currentNumber < 10)
        blank = true;

    if (blank)
    {
        blankSegments();
        digitalWrite(SEG_P, LOW);
    }
    else
    {
        setSegments(digits[currentDigit]);

        // Turn ON decimal point on digit 2 (after tens place)
        if (currentDigit == 2)
            digitalWrite(SEG_P, HIGH);
        else
            digitalWrite(SEG_P, LOW);
    }

    switch (currentDigit)
    {
    case 0:
        digitalWrite(DISPLAY_1, HIGH);
        break;
    case 1:
        digitalWrite(DISPLAY_2, HIGH);
        break;
    case 2:
        digitalWrite(DISPLAY_3, HIGH);
        break;
    case 3:
        digitalWrite(DISPLAY_4, HIGH);
        break;
    }

    currentDigit++;
    if (currentDigit > 3)
        currentDigit = 0;

    delay(2);
}

int measureDistance()
{
    digitalWrite(TRIGGER, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIGGER, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIGGER, LOW);

    return pulseIn(ECHO, HIGH);
}

void loop()
{
    refreshDisplay();

    if (millis() - lastTrigger > 60)
    {
        lastTrigger = millis();
        triggerSensor();
    }

    if (measurementReady)
    {
        noInterrupts();
        unsigned long localDuration = duration;
        measurementReady = false;
        interrupts();

        // distance in cm with one decimal (multiply by 10)
        long cm10 = (localDuration * 10) / 58;

        if (cm10 > 9999)
            cm10 = 9999;

        currentNumber = cm10;
    }
}