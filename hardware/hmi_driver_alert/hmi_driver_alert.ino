// HMI driver alert
// Breadboard LEDs: green = push, blue = lift/coast, both off while braking.
// Board's built-in light: RED = brake. Otherwise steady yellow while battery is under 5 %, else off.
// Buzzer = low battery only: one 0.85 s beep each time battery drops under 5, 4, 3 %. Two beeps under 2 %.
#define BUZZ_PIN 13
#define GREEN_PIN 4
#define BLUE_PIN 5
void leds(int g, int b) { digitalWrite(GREEN_PIN, g); digitalWrite(BLUE_PIN, b); }
void show(int r, int g, int b) { neopixelWrite(RGB_BUILTIN, r, g, b); }

char state = '0';   // '0' push, '1' lift/coast, 'B' brake
char lvl = 'n';     // 'n' ok, 'a' <5%, 'b' <4%, 'c' <3%, 'd' <2%
int warned = 0;     // highest level already beeped

// non-blocking buzzer
bool tonePlaying = false, pinState = false;
unsigned long buzzUntil = 0, nextBeepAt = 0, lastToggle = 0;
int pendingBeeps = 0;
const int BEEP_MS = 850, GAP_MS = 300;

void beep(int ms) {   // blocking, only used in the startup test
  int cycles = ms * 2;
  for (int i = 0; i < cycles; i++) {
    digitalWrite(BUZZ_PIN, HIGH); delayMicroseconds(250);
    digitalWrite(BUZZ_PIN, LOW);  delayMicroseconds(250);
  }
}
void startBeeps(int n) { pendingBeeps = n; nextBeepAt = millis(); }
void buzzTick() {
  unsigned long now = millis();
  if (tonePlaying) {
    if (now >= buzzUntil) { tonePlaying = false; digitalWrite(BUZZ_PIN, LOW); }
    else { unsigned long u = micros(); if (u - lastToggle >= 250) { lastToggle = u; pinState = !pinState; digitalWrite(BUZZ_PIN, pinState); } }
  } else if (pendingBeeps > 0 && now >= nextBeepAt) {
    tonePlaying = true; buzzUntil = now + BEEP_MS; pendingBeeps--;
    nextBeepAt = now + BEEP_MS + GAP_MS; lastToggle = micros();
  }
}
int rankOf(char c) { return c == 'a' ? 1 : c == 'b' ? 2 : c == 'c' ? 3 : c == 'd' ? 4 : 0; }

int lastCol = -1, lastLg = -1, lastLb = -1;

void setup() {
  Serial.begin(115200);
  pinMode(BUZZ_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  digitalWrite(BUZZ_PIN, LOW);
  leds(0, 0);
  // self-test: blue -> red + 3 beeps -> green -> blue LED -> off
  show(0, 0, 120); delay(1000);
  show(150, 0, 0);
  for (int i = 0; i < 3; i++) { beep(300); delay(300); }
  show(0, 120, 0); leds(1, 0); delay(1000);
  show(0, 0, 150); leds(0, 1); delay(1000);
  leds(0, 0); show(0, 0, 0);
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '0' || c == '1' || c == 'B') state = c;
    if (c == 'n' || c == 'a' || c == 'b' || c == 'c' || c == 'd') {
      lvl = c;
      int r = rankOf(c);
      if (r > warned) { warned = r; startBeeps(r == 4 ? 2 : 1); }
    }
    if (c == 'R') { warned = 0; lvl = 'n'; pendingBeeps = 0; }   // reset for a new lap
  }
  buzzTick();

  // board light: red = brake, else steady yellow when battery low, else off
  int col = (state == 'B') ? 2 : (lvl != 'n') ? 1 : 0;
  if (col != lastCol) { lastCol = col; if (col == 2) show(150, 0, 0); else if (col == 1) show(150, 100, 0); else show(0, 0, 0); }

  // breadboard LEDs: push = green, lift = blue, brake = both off (red is on the board)
  int lg = (state == '0') ? 1 : 0;
  int lb = (state == '1') ? 1 : 0;
  if (lg != lastLg || lb != lastLb) { lastLg = lg; lastLb = lb; leds(lg, lb); }
}
