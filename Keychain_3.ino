#include "BluetoothA2DPSink.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

BluetoothA2DPSink a2dp_sink;

const int nextTrackPin = 13;
const int prevTrackPin = 14;
const int pauseTrackPin = 26;

volatile bool nextPressed = false;
volatile bool prevPressed = false;
volatile bool pausePressed = false;

volatile unsigned long lastNextDebounce = 0;
volatile unsigned long lastPrevDebounce = 0;
volatile unsigned long lastPauseDebounce = 0;

const unsigned long debounceDelay = 200; 

String currentTitle = "Waiting";
String currentArtist = "For bluetooth";

void IRAM_ATTR nextISR() {
  unsigned long currentTime = millis();
  if ((currentTime - lastNextDebounce) > debounceDelay) {
    nextPressed = true;
    lastNextDebounce = currentTime;
  }
}

void IRAM_ATTR prevISR() {
  unsigned long currentTime = millis();
  if ((currentTime - lastPrevDebounce) > debounceDelay) {
    prevPressed = true;
    lastPrevDebounce = currentTime;
  }
}

void IRAM_ATTR pauseISR() {
  unsigned long currentTime = millis();
  if ((currentTime - lastPauseDebounce) > debounceDelay) {
    pausePressed = true;
    lastPauseDebounce = currentTime;
  }
}

void updateDisplay() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0,10);
  display.println(currentArtist);

  display.setTextSize(2);
  display.setCursor(0, 30);
  display.println(currentTitle);

  display.display();
}

void avrc_metadata_callback(uint8_t id, const uint8_t *text) {
  if(id == 0x1) {
    currentTitle = (char*)text;
    updateDisplay();
  } 
  else if (id == 0x2) {
    currentArtist = (char*)text;
    updateDisplay();
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(nextTrackPin, INPUT_PULLUP);
  pinMode(prevTrackPin, INPUT_PULLUP);
  pinMode(pauseTrackPin, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(nextTrackPin), nextISR, FALLING);
  attachInterrupt(digitalPinToInterrupt(prevTrackPin), prevISR, FALLING);
  attachInterrupt(digitalPinToInterrupt(pauseTrackPin), pauseISR, FALLING);

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); 
  }
  updateDisplay();

  a2dp_sink.set_avrc_metadata_callback(avrc_metadata_callback);
  a2dp_sink.start("esp32_music_controller");
}

void loop() {
  if (nextPressed) {
    nextPressed = false;
    Serial.println("Next Track");
    a2dp_sink.next();
  }

  if (prevPressed) {
    prevPressed = false;
    Serial.println("Previous Track");
    a2dp_sink.previous();
  }

  if (pausePressed) {
    pausePressed = false;

    static bool isPlaying = false;

    isPlaying = !isPlaying;
    
    if (isPlaying) {
      Serial.println("Sending Play Command");
      a2dp_sink.play();
    } else {
      Serial.println("Sending Pause Command");
      a2dp_sink.pause();
    }
  }
}
