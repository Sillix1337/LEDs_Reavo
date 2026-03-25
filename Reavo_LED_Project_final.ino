#include <Adafruit_NeoPixel.h>

// Konfiguration für die LED-Strips
#define LED_PIN_1 2
#define LED_PIN_2 3
#define NUM_LEDS 120
#define FSR_PIN A0
#define THRESHOLD 350

Adafruit_NeoPixel strip1(NUM_LEDS, LED_PIN_1, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel strip2(NUM_LEDS, LED_PIN_2, NEO_GRB + NEO_KHZ800);

void setup() {
  strip1.begin();
  strip2.begin();
  
  strip1.show();
  strip2.show();
  
  pinMode(FSR_PIN, INPUT);

  // --- Serial Monitor + Plotter ---
  Serial.begin(115200);
  Serial.println("System gestartet.");
  delay(300);
}

void loop() {
  static unsigned long lastNoPressureTime = 0;
  static bool standbyActive = false;
  static unsigned long lastPrint = 0;

  int fsrValue = analogRead(FSR_PIN);

  // Serial Plotter Ausgabe (alle 30 ms)
  if (millis() - lastPrint > 30) {
    Serial.print("FSR:");
    Serial.print(fsrValue);
    Serial.print("  Mode:");

    if (fsrValue > THRESHOLD) Serial.println("LightChase");
    else if (millis() - lastNoPressureTime > 1500) Serial.println("Standby");
    else Serial.println("Idle");

    lastPrint = millis();
  }

  if (fsrValue > THRESHOLD) {
    lastNoPressureTime = millis();
    standbyActive = false;
    lightChase();
  } else {
    if (millis() - lastNoPressureTime > 1500) {
      if (!standbyActive) {
        stopLights();
        standbyActive = true;
      }
      standbyLight();
    } else {
      stopLights();
    }
  }
}

// Funktion: Lichtfahrt von unten nach oben
void lightChase() {
  static int currentLED = 0;
  static unsigned long lastUpdate = 0;
  int stepDelay = 25;
  int stepSize = 10;

  while (currentLED < NUM_LEDS) {
    unsigned long currentTime = millis();

    if (currentTime - lastUpdate >= stepDelay) {
      lastUpdate = currentTime;

      float ratio = float(currentLED) / (NUM_LEDS - 1);
      uint8_t r = (1 - ratio * 0.5) * 255;
      uint8_t g = ratio * 128;
      uint32_t color = strip1.Color(r, g, 0);

      for (int j = 0; j < stepSize && (currentLED + j) < NUM_LEDS; j++) {
        strip1.setPixelColor(currentLED + j, color);
        strip2.setPixelColor(currentLED + j, color);
      }

      strip1.show();
      strip2.show();
      currentLED += stepSize;
    }

    int fsrValue = analogRead(FSR_PIN);
    if (fsrValue <= THRESHOLD) {
      stopLights();
      currentLED = 0;
      return;
    }
  }

  currentLED = 0;
}

// Funktion: Standby (pulsierendes Rot)
void standbyLight() {
  static unsigned long lastUpdate = 0;
  static float brightness = 0;
  static float fadeAmount = 5.0;

  if (millis() - lastUpdate > 9) {
    lastUpdate = millis();

    brightness += fadeAmount;
    if (brightness <= 0 || brightness >= 255) {
      fadeAmount = -fadeAmount;
    }

    uint32_t color = strip1.Color((int)brightness, 0, 0);
    for (int i = 0; i < NUM_LEDS; i++) {
      strip1.setPixelColor(i, color);
      strip2.setPixelColor(i, color);
    }
    strip1.show();
    strip2.show();
  }
}

// LEDs ausschalten
void stopLights() {
  for (int i = 0; i < NUM_LEDS; i++) {
    strip1.setPixelColor(i, 0);
    strip2.setPixelColor(i, 0);
  }
  strip1.show();
  strip2.show();
}
