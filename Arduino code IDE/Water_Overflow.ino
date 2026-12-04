// Smart Irrigation System - Water Level Indicator + Overflow Prevention
// v2: handles the pulsing/noisy output of the Proteus water sensor model
#include <LiquidCrystal.h>

const int PIN_SENSOR = A0;
const int LED_BLUE = 2, LED_GREEN = 3, LED_YELLOW = 4, LED_RED = 5;
const int BUZZER = 6;
const int RELAY  = 7;
LiquidCrystal lcd(13, 12, 11, 10, 9, 8);   // RS, E, D4, D5, D6, D7

// ---- SETTINGS ----
const bool DEBUG_RAW   = false; // true = LCD shows raw ADC avg/min/max (for calibration)
const bool INVERT      = true;  // true: RV1 1% -> level 1%  (fixes reversed reading)
const bool USE_PEAK    = false; // true = use peak value instead of average
// Calibration: raw A0 reading when RV1 = 0,10,20,...,100 %  (fill from DEBUG screen)
// Default = straight line. Edit these so LCD % == RV1 % exactly.
const int CAL[11] = {0, 102, 205, 307, 409, 512, 614, 716, 818, 921, 1023};
const int  PUMP_OFF_AT = 100, PUMP_ON_BELOW = 90;
const bool RELAY_ACTIVE_HIGH = true;
const int  SAMPLES = 200;       // samples per reading (averages out pulses)

bool pumpOn = true;
float smooth = 0;
int lastPct = -1; bool lastPump = true;

float rawToPct(int raw) {
  if (raw <= CAL[0]) return 0;
  for (int i = 1; i <= 10; i++)
    if (raw <= CAL[i] && CAL[i] > CAL[i-1])
      return (i - 1) * 10 + 10.0 * (raw - CAL[i-1]) / (CAL[i] - CAL[i-1]);
  return 100;
}

void setRelay(bool on) { digitalWrite(RELAY, (on == RELAY_ACTIVE_HIGH) ? HIGH : LOW); }

void setup() {
  pinMode(LED_BLUE, OUTPUT); pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT); pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER, OUTPUT); pinMode(RELAY, OUTPUT);
  lcd.begin(16, 2);
  lcd.print("Smart Irrigation");
  delay(1000);
  lcd.clear();
  setRelay(true);
}

void loop() {
  // ---- read sensor: many samples, average / peak ----
  long sum = 0; int mn = 1023, mx = 0;
  for (int i = 0; i < SAMPLES; i++) {
    int v = analogRead(PIN_SENSOR);
    sum += v;
    if (v < mn) mn = v;
    if (v > mx) mx = v;
  }
  int avg = sum / SAMPLES;
  if (INVERT) { avg = 1023 - avg; int t = 1023 - mx; mx = 1023 - mn; mn = t; }

  if (DEBUG_RAW) {
    char a[17], b[17];
    sprintf(a, "avg:%4d        ", avg);
    sprintf(b, "min%4d max%4d ", mn, mx);
    lcd.setCursor(0, 0); lcd.print(a);
    lcd.setCursor(0, 1); lcd.print(b);
    delay(300);
    return;
  }

  int raw = USE_PEAK ? mx : avg;
  float p = rawToPct(raw);
  smooth += 0.5 * (p - smooth);            // smoothing, stops flicker
  int pct = (int)(smooth + 0.5);

  // ---- LEDs / buzzer ----
  digitalWrite(LED_BLUE,   pct >= 1);
  digitalWrite(LED_GREEN,  pct >= 25);
  digitalWrite(LED_YELLOW, pct >= 50);
  digitalWrite(LED_RED,    pct >= 75);
  digitalWrite(BUZZER,     pct > 97);

  // ---- Pump / relay ----
  if (pct >= PUMP_OFF_AT) pumpOn = false;
  else if (pct < PUMP_ON_BELOW) pumpOn = true;
  setRelay(pumpOn);

  // ---- LCD: redraw only when something changed ----
  if (pct != lastPct || pumpOn != lastPump) {
    lastPct = pct; lastPump = pumpOn;
    const char* status;
    if      (pct > 97)  status = "Turn OFF PUMP!  ";
    else if (pct >= 75) status = "Nearly Full      ";
    else if (pct >= 50) status = "High             ";
    else if (pct >= 25) status = "Medium           ";
    else if (pct >= 1)  status = "Low              ";
    else                status = "Empty            ";
    char l1[17];
    sprintf(l1, "Water:%3d%% %s", pct, pumpOn ? "P:ON " : "P:OFF");
    lcd.setCursor(0, 0); lcd.print(l1);
    lcd.setCursor(0, 1); lcd.print(status);
  }
}