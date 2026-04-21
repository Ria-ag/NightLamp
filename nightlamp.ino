#include <Servo.h>

//Pins
int rPin = 11, gPin = 6, bPin = 5;

int lightPin = A2;
int graphitePin = A1;
int buttonPin = 2;
int servoPin = 7;

Servo myServo;

//Modes
int mode = 1;
bool lastButton = HIGH;

unsigned long buttonPressTime = 0;
bool isLocked = false;

// Mode 2
int currentR = 255;
int currentG = 0;
int currentB = 0;

int gMin = 1023;
int gMax = 0;

int lockedR, lockedG, lockedB;
int graphiteBaseline = 0;

// Mode 1
int hue = 0;
unsigned long lastHueUpdate = 0; 

void setup() {
  pinMode(rPin, OUTPUT);
  pinMode(gPin, OUTPUT);
  pinMode(bPin, OUTPUT);

  pinMode(buttonPin, INPUT_PULLUP);

  myServo.attach(servoPin);
  myServo.write(20);

  Serial.begin(9600);

  // baseline calibration for graphite stability
  // Help from ChatGPT
  long sum = 0;
  for (int i = 0; i < 50; i++) {
    sum += analogRead(graphitePin);
    delay(5);
  }
  graphiteBaseline = sum / 50;
}

void loop() {
  int light = analogRead(lightPin);
  int graphite = analogRead(graphitePin);
  int brightness = map(light, 0, 900, 20, 255);
  brightness = constrain(255 - brightness, 20, 255);
  handleButton();
  
  // Graphite part help from ChatGPT
  int graphiteRaw = analogRead(graphitePin);
  if (graphiteRaw < gMin) gMin = graphiteRaw;
  if (graphiteRaw > gMax) gMax = graphiteRaw;
  if (gMax - gMin < 20) {
    gMax = gMin + 20;
  }

  if (mode == 1) mode1(brightness);
  if (mode == 2) mode2(brightness);
  if (mode == 3) mode3(brightness);
}

// Button, short = modes, long = lock
void handleButton() {
  bool current = digitalRead(buttonPin);
  if (lastButton == HIGH && current == LOW) {
    buttonPressTime = millis();
  }
  if (lastButton == LOW && current == HIGH) {
    unsigned long duration = millis() - buttonPressTime;
    // short press → mode switch
    if (duration < 500) {
      mode++;
      if (mode > 3) mode = 1;
      isLocked = false;
    }
    // long press → lock in mode 2
    if (duration >= 500 && mode == 2) {
      isLocked = !isLocked;
    }
  }
  lastButton = current;
}

// Mode 1
void mode1(int brightness) {
  // Advance hue every 15ms to be smooth
  if (millis() - lastHueUpdate >= 15) {
    hue++;
    if (hue >= 256) hue = 0;
    lastHueUpdate = millis();
  }

  int r, g, b;
  rainbow(hue, r, g, b);
  setColorScaled(r, g, b, brightness);
}

// Mode 2
// Help from ChatGPT
void mode2(int brightness) {
  int graphiteRaw = analogRead(graphitePin);

// continuously learn range
if (graphiteRaw < gMin) gMin = graphiteRaw;
if (graphiteRaw > gMax) gMax = graphiteRaw;

// prevent collapse
if (gMax - gMin < 30) {
  gMax = gMin + 30;
}

// expand to full 0–255
int mapped = map(graphiteRaw, gMin, gMax, 0, 255);
mapped = mapped * 2;  // amplify sensitivity
mapped = constrain(mapped, 0, 255);

  int r, g, b;
  rainbow(mapped, r, g, b);

  if (!isLocked) {
    currentR = r;
    currentG = g;
    currentB = b;
  }

  setColorScaled(currentR, currentG, currentB, brightness);
}

// Mode 3
void mode3(int light) {
  float t = millis() / 1000.0;
  float wave = (sin(t * 2.0) + 1.0) / 2.0;
  myServo.write(20 + wave * 80);
  int brightness = map(light, 50, 900, 255, 30);
  brightness = constrain(brightness, 30, 255);
  if (wave < 0.5) {
    // opening → bright white
    setColorScaled(255, 255, 255, brightness);
  } else {
     // closing → warm yellow
    setColorScaled(255, 200, 120, brightness);
  }
}

// Rainbow color helper
void rainbow(int val, int &r, int &g, int &b) {
  int v = val % 256;

  if (v < 85) {
    r = constrain(255 - v * 3, 0, 255);
    g = constrain(v * 3, 0, 255);
    b = 0;
  }
  else if (v < 170) {
    v -= 85;
    r = 0;
    g = constrain(255 - v * 3, 0, 255);
    b = constrain(v * 3, 0, 255);
  }
  else {
    v -= 170;
    r = constrain(v * 3, 0, 255);
    g = 0;
    b = constrain(255 - v * 3, 0, 255);
  }
}

// Color output
void setColor(int r, int g, int b) {
  analogWrite(rPin, r);
  analogWrite(gPin, g);
  analogWrite(bPin, b);
}

// Brightness scale
void setColorScaled(int r, int g, int b, int brightness) {
  int rr = (r * brightness) / 255;
  int gg = (g * brightness) / 255;
  int bb = (b * brightness) / 255;

  analogWrite(rPin, rr);
  analogWrite(gPin, gg);
  analogWrite(bPin, bb);
}
