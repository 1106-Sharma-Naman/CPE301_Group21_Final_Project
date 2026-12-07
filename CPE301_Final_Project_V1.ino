/*
  CPE 301 - Final Project Part 3
  Automatic Room Lighting and Energy Conservation System
  Akshay Kalia, Naman Sharma, Shawn Alphonso

  The photoresistor measures room brightness. In automatic mode,
  the Arduino turns the room light on when it gets dark and off
  when enough light returns. Manual mode lets us control it ourselves.
  The LCD shows the current state and the RTC timestamps our logs.
  Board: Arduino Mega 2560 | RTC: DS1307 Module V03
*/
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <util/twi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// We can change these after testing the sensor in the lab.
const int darkLimit = 350;
const int brightLimit = 450;
const unsigned long lightWait = 2000;
const unsigned long faultWait = 1000;
const unsigned long displayWait = 60000;
const bool setClock = false; // Set true for one upload, then false.

enum State { OFF, IDLE, ACTIVE, ERROR };
State state = OFF;
const char* names[] = {"OFF", "IDLE", "ACTIVE", "ERROR"};
bool manualMode = false;
volatile bool startIRQ = false;
bool startPending = false;
unsigned int light = 0;
uint8_t pwm = 0;
unsigned long lastSample = 0, lastDisplay = 0;
unsigned long lightSince = 0, faultSince = 0;
bool lightWaiting = false, faultWaiting = false;

// UART: send characters directly to the Serial Monitor at 9600 baud.
void uartInit() {
  UCSR0A = 0;
  UBRR0H = 0;
  UBRR0L = 103;
  UCSR0B = (1 << TXEN0);
  UCSR0C = 0x06;
}
void printText(const char* text) {
  while (*text) {
    while (!(UCSR0A & (1 << UDRE0))) {}
    UDR0 = *text++;
  }
}

// I2C: the DS1307 uses SDA (20), SCL (21), and address 0x68.
// Timeouts keep the program from getting stuck if the RTC disconnects.
bool busWait() {
  unsigned long start = millis();
  while (!(TWCR & (1 << TWINT))) {
    if (millis() - start >= 50) return false;
  }
  return true;
}
bool busStart(uint8_t address) {
  TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
  if (!busWait()) return false;
  if (TW_STATUS != TW_START && TW_STATUS != TW_REP_START) return false;
  TWDR = address;
  TWCR = (1 << TWINT) | (1 << TWEN);
  return busWait() && TW_STATUS == ((address & 1) ? TW_MR_SLA_ACK : TW_MT_SLA_ACK);
}
bool busWrite(uint8_t value) {
  TWDR = value;
  TWCR = (1 << TWINT) | (1 << TWEN);
  return busWait() && TW_STATUS == TW_MT_DATA_ACK;
}
void busStop() {
  TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
  unsigned long start = millis();
  while (TWCR & (1 << TWSTO)) {
    if (millis() - start >= 50) {
      TWCR = 0;
      TWCR = (1 << TWEN);
      break;
    }
  }
}
bool rtcRead(uint8_t* data, uint8_t count) {
  if (!busStart(0xD0) || !busWrite(0) || !busStart(0xD1)) {
    busStop();
    return false;
  }
  for (uint8_t i = 0; i < count; i++) {
    bool ack = i < count - 1;
    TWCR = (1 << TWINT) | (1 << TWEN) | (ack ? (1 << TWEA) : 0);
    if (!busWait() || TW_STATUS != (ack ? TW_MR_DATA_ACK : TW_MR_DATA_NACK)) {
      busStop();
      return false;
    }
    data[i] = TWDR;
  }
  busStop();
  return true;
}
bool rtcWrite(uint8_t* data, uint8_t count) {
  bool ok = busStart(0xD0) && busWrite(0);
  for (uint8_t i = 0; ok && i < count; i++) ok = busWrite(data[i]);
  busStop();
  return ok;
}
uint8_t fromBCD(uint8_t n) { return (n >> 4) * 10 + (n & 15); }
uint8_t toBCD(uint8_t n) { return (n / 10) * 16 + n % 10; }

void rtcInit() {
  TWSR = 0;
  TWBR = 72; // 100 kHz on the 16 MHz Mega
  TWCR = (1 << TWEN);
  if (setClock) {
    // Use the computer's compile date/time to set the clock once.
    const char* months = "JanFebMarAprMayJunJulAugSepOctNovDec";
    uint8_t month = 1;
    while (month < 12 && strncmp(__DATE__, months + 3 * (month - 1), 3)) month++;
    int year = atoi(__DATE__ + 7);
    int day = atoi(__DATE__ + 4);
    const int offset[] = {0,3,2,5,0,3,5,1,4,6,2,4};
    int y = year - (month < 3);
    int weekday = (y + y/4 - y/100 + y/400 + offset[month-1] + day) % 7 + 1;
    uint8_t data[] = {toBCD(atoi(__TIME__ + 6)), toBCD(atoi(__TIME__ + 3)),
      toBCD(atoi(__TIME__)), toBCD(weekday), toBCD(day), toBCD(month), toBCD(year % 100)};
    printText(rtcWrite(data, 7) ? "RTC time set\r\n" : "RTC set failed\r\n");
  } else {
    uint8_t seconds;
    // Bit 7 stops the oscillator on the DS1307. Clear it if needed.
    if (rtcRead(&seconds, 1) && (seconds & 0x80)) {
      seconds &= 0x7F;
      rtcWrite(&seconds, 1);
    }
  }
}
void printTime() {
  uint8_t t[7];
  if (!rtcRead(t, 7) || (t[0] & 0x80)) {
    printText("[RTC unavailable] ");
    return;
  }
  int hour = fromBCD(t[2] & 0x3F);
  if (t[2] & 0x40) hour = fromBCD(t[2] & 0x1F) % 12 + ((t[2] & 0x20) ? 12 : 0);
  char text[40];
  snprintf(text, sizeof(text), "[%04d-%02d-%02d %02d:%02d:%02d] ",
    2000 + fromBCD(t[6]), fromBCD(t[5] & 0x1F), fromBCD(t[4] & 0x3F),
    hour, fromBCD(t[1] & 0x7F), fromBCD(t[0] & 0x7F));
  printText(text);
}

// LCD: we use four data wires, so each character is sent in two halves.
// RS = D11, EN = D12, data = D4, D5, D6, D7.
void lcdHalf(uint8_t n) {
  PORTG &= ~(1 << PG5);
  PORTE &= ~(1 << PE3);
  PORTH &= ~((1 << PH3) | (1 << PH4));
  if (n & 1) PORTG |= (1 << PG5);
  if (n & 2) PORTE |= (1 << PE3);
  if (n & 4) PORTH |= (1 << PH3);
  if (n & 8) PORTH |= (1 << PH4);
  _delay_us(1);
  PORTB |= (1 << PB6);
  _delay_us(2);
  PORTB &= ~(1 << PB6);
  _delay_us(100);
}
void lcdSend(uint8_t n, bool data) {
  if (data) PORTB |= (1 << PB5);
  else PORTB &= ~(1 << PB5);
  lcdHalf(n >> 4);
  lcdHalf(n & 15);
}
void lcdLine(uint8_t row, const char* text) {
  lcdSend(row ? 0xC0 : 0x80, false);
  uint8_t i = 0;
  while (i < 16 && text[i]) lcdSend(text[i++], true);
  while (i++ < 16) lcdSend(' ', true);
}
void lcdInit() {
  DDRB |= (1 << PB5) | (1 << PB6);
  DDRG |= (1 << PG5);
  DDRE |= (1 << PE3);
  DDRH |= (1 << PH3) | (1 << PH4);
  PORTB &= ~((1 << PB5) | (1 << PB6));
  // These short hardware timing waits are needed by the LCD controller.
  _delay_ms(50);
  lcdHalf(3); _delay_ms(5);
  lcdHalf(3); _delay_us(150);
  lcdHalf(3); lcdHalf(2);
  lcdSend(0x28, false);
  lcdSend(0x0C, false);
  lcdSend(0x06, false);
  lcdSend(0x01, false); _delay_ms(2);
}

// ADC: read A0 as a number from 0 to 1023.
unsigned int readLight() {
  ADCSRA |= (1 << ADSC);
  while (ADCSRA & (1 << ADSC)) {}
  return ADC;
}

// White LED on D9 uses Timer2 PWM. Zero means completely off.
void lamp(uint8_t value) {
  pwm = value;
  if (value == 0 || value == 255) {
    TCCR2A &= ~((1 << COM2B1) | (1 << COM2B0));
    if (value) PORTH |= (1 << PH6);
    else PORTH &= ~(1 << PH6);
  } else {
    OCR2B = value;
    TCCR2A |= (1 << COM2B1);
  }
}
void updateLamp() {
  if (state != ACTIVE) lamp(0);
  else if (manualMode) lamp(255);
  else if (light < darkLimit / 3) lamp(255);
  else if (light < 2 * darkLimit / 3) lamp(160);
  else lamp(80);
}

void showDisplay() {
  char top[24], bottom[24];
  if (state == OFF) {
    lcdLine(0, "SYSTEM OFF");
    lcdLine(1, "PRESS START");
    return;
  }
  if (state == ERROR) {
    lcdLine(0, "ERROR: SENSOR");
    snprintf(bottom, sizeof(bottom), "ADC:%u RESET", light);
  } else {
    snprintf(top, sizeof(top), "%s %s", names[state], manualMode ? "MANUAL" : "AUTO");
    lcdLine(0, top);
    snprintf(bottom, sizeof(bottom), "L:%u PWM:%u%%", light, (unsigned int)pwm * 100 / 255);
  }
  lcdLine(1, bottom);
}
void logEvent(const char* reason) {
  char text[110];
  printTime();
  if (state == OFF) snprintf(text, sizeof(text), "%s | OFF | Light: N/A | PWM: 0\r\n", reason);
  else snprintf(text, sizeof(text), "%s | %s | %s | Light: %u | PWM: %u\r\n",
    reason, names[state], manualMode ? "MANUAL" : "AUTO", light, (unsigned int)pwm);
  printText(text);
}
void changeState(State next, const char* reason) {
  if (state == OFF && next != OFF) lastDisplay = millis();
  state = next;
  lightWaiting = false;
  // Keep a pending sensor fault across ordinary lighting transitions.
  if (next == OFF || next == ERROR) faultWaiting = false;
  PORTC = (PORTC & 0x0F) | (1 << (7 - state));
  updateLamp();
  showDisplay();
  logEvent(reason);
}

// Buttons are active LOW because we use the internal pull-up resistors.
// The START ISR only sets a flag; all other work happens in loop().
void startISR() { startIRQ = true; }
bool rawButton(uint8_t i) {
  if (i == 0) return !(PINE & (1 << PE4));
  return !(PINA & (1 << (i - 1)));
}
bool pressed(uint8_t i) {
  static bool old[5] = {}, stable[5] = {};
  static unsigned long changed[5] = {};
  bool now = rawButton(i);
  if (now != old[i]) {
    old[i] = now;
    changed[i] = millis();
  }
  if (now != stable[i] && millis() - changed[i] >= 40) {
    stable[i] = now;
    return now;
  }
  return false;
}
void checkButtons() {
  // Capture the interrupt flag atomically before debouncing START.
  uint8_t saved = SREG;
  cli();
  bool irq = startIRQ;
  startIRQ = false;
  SREG = saved;
  if (irq && state == OFF) startPending = true;
  bool start = pressed(0), stop = pressed(1), reset = pressed(2);
  bool mode = pressed(3), manual = pressed(4);
  if (!rawButton(0)) startPending = false;

  if (stop) {
    manualMode = false;
    startPending = false;
    if (state != OFF) changeState(OFF, "OFF button");
    return;
  }
  if (reset) {
    manualMode = false;
    startPending = false;
    faultWaiting = false;
    light = readLight();
    changeState(IDLE, "RESET button");
    return;
  }
  if (start && startPending && state == OFF) {
    startPending = false;
    manualMode = false;
    light = readLight();
    changeState(IDLE, "START interrupt");
    return;
  }
  if (state == OFF || state == ERROR) return;
  if (mode) {
    manualMode = !manualMode;
    changeState(IDLE, manualMode ? "Manual mode" : "Automatic mode");
    return;
  }
  if (manual && manualMode && light > 20 && light < 1018) {
    changeState(state == IDLE ? ACTIVE : IDLE, "Manual light button");
  }
}

// Read the sensor even in ERROR so the LCD can show diagnostic readings.
// A sustained near-endpoint ADC reading is treated as a possible disconnected sensor.
void checkLight() {
  if (state == OFF) return;
  light = readLight();
  if (state == ERROR) return; // RESET is needed to leave ERROR.
  unsigned long now = millis();
  if (light <= 20 || light >= 1018) {
    lightWaiting = false;
    if (!faultWaiting) { faultWaiting = true; faultSince = now; }
    lamp(0); // Shut the lamp off while checking the suspected fault.
    if (now - faultSince >= faultWait) changeState(ERROR, "Sensor fault");
    return;
  }
  faultWaiting = false;
  if (!manualMode) {
    bool shouldChange = (state == IDLE && light < darkLimit) ||
                        (state == ACTIVE && light > brightLimit);
    if (shouldChange) {
      if (!lightWaiting) { lightWaiting = true; lightSince = now; }
      if (now - lightSince >= lightWait) {
        changeState(state == IDLE ? ACTIVE : IDLE, "Light threshold");
      }
    } else lightWaiting = false;
  }
  uint8_t previous = pwm;
  updateLamp();
  if (pwm != previous) {
    showDisplay();
    logEvent("Brightness changed");
  }
}

void setup() {
  // State LEDs D30-D33 and white LED D9.
  DDRC |= 0xF0;
  DDRH |= (1 << PH6);
  TCCR2A = (1 << WGM21) | (1 << WGM20);
  TCCR2B = (1 << CS22);
  lamp(0);
  PORTC = (PORTC & 0x0F) | (1 << PC7);

  // A0 ADC, 5V reference, prescaler 128.
  ADMUX = (1 << REFS0);
  ADCSRA = 0x87;
  ADCSRB = 0;
  DIDR0 |= (1 << ADC0D);

  // START D2, other buttons D22-D25.
  DDRE &= ~(1 << PE4);
  PORTE |= (1 << PE4);
  DDRA &= ~0x0F;
  PORTA |= 0x0F;
  attachInterrupt(digitalPinToInterrupt(2), startISR, FALLING);

  uartInit();
  lcdInit();
  rtcInit();
  changeState(OFF, "System ready");
}
void loop() {
  checkButtons();
  unsigned long now = millis();
  if (now - lastSample >= 100) {
    lastSample = now;
    checkLight();
  }
  // Update the LCD and log the reading once a minute while running.
  if (state != OFF && millis() - lastDisplay >= displayWait) {
    lastDisplay = millis();
    showDisplay();
    logEvent("60-second update");
  }
}
