#include "Pitches.h"

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C
#define JOYSTICK_SW 2
#define JOYSTICK_X A0
#define JOYSTICK_Y A1
#define BUZZER_PIN 8
#define LDR_PIN A2
#define NTC_PIN A3
#define TILT_PIN 4

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// Environment sensors
// Divider: 5V -> LDR -> A2 -> 10k -> GND
// Divider: 5V -> 10k -> A3 -> NTC -> GND
const unsigned long ENV_READ_INTERVAL = 1000;
const unsigned long TILT_DEBOUNCE_MS = 50;
const float NTC_NOMINAL_OHMS = 10000.0f;
const float NTC_SERIES_OHMS = 10000.0f;
const float NTC_NOMINAL_C = 25.0f;
const float NTC_BETA = 3950.0f; // Verify with the thermistor datasheet
unsigned long previousEnvMillis = 0;
unsigned long lastTiltChangeMillis = 0;
int lightRaw = 0;
float temperatureC = 0.0f;
bool temperatureValid = false;
int lastTiltRaw = HIGH;
int tiltStable = HIGH;
unsigned int tiltChanges = 0;

//Animatia ochilor
unsigned long previousBlinkMillis = 0;

const unsigned long BLINK_INTERVAL = 3000;
const unsigned long BLINK_DURATION = 150;

bool eyesClosed = false;

// Animatia coditei
unsigned long previousTailMillis = 0;

const unsigned long TAIL_INTERVAL = 350;

int tailFrame = 0;//vom avea 3 cadre

//Stare somnic sau fresh ca Puya
enum CatState {
  AWAKE,
  SLEEPING
};

//Emotiile pisicutei
enum CatMood {
  HAPPY,
  TIRED,
  SAD
};

CatState catState = AWAKE;

unsigned long previousStateMillis = 0;

// Pragurile de energie
const int AUTO_SLEEP_ENERGY = 10;
const int WAKE_UP_ENERGY = 80;

// Durata minima a somnului
const unsigned long MIN_SLEEP_DURATION = 6000;

// Recuperarea energiei in timpul somnului
const unsigned long SLEEP_RECOVERY_INTERVAL = 2000;
const int SLEEP_RECOVERY_AMOUNT = 5;

unsigned long previousSleepRecoveryMillis = 0;

// Reactii emotionale spontane
enum CatReaction {
  NO_REACTION,
  LOVE_REACTION,
  SLEEPY_REACTION,
  HUNGRY_REACTION,
  DARK_REACTION,
  COLD_REACTION,
  HOT_REACTION,
  TILT_REACTION
};

CatReaction currentReaction = NO_REACTION;

unsigned long reactionStartMillis = 0;
unsigned long previousReactionMillis = 0;

const unsigned long REACTION_DURATION = 1500;
const unsigned long REACTION_INTERVAL = 7000;

// Cold shivering animation
const unsigned long SHIVER_INTERVAL = 150;

unsigned long previousShiverMillis = 0;
bool shiverFrame = false;

// Light reaction
const int DARK_THRESHOLD = 300;

bool wasDark = false;
bool darkReactionPending = false;

// Temperature reactions
enum TemperatureZone {
  NORMAL_TEMP,
  COLD_TEMP,
  HOT_TEMP
};

TemperatureZone currentTemperatureZone = NORMAL_TEMP;

bool coldReactionPending = false;
bool hotReactionPending = false;

// Temperature thresholds with hysteresis
const float COLD_ENTER = 22.0f;
const float COLD_EXIT = 23.0f;

const float HOT_ENTER = 25.0f;
const float HOT_EXIT = 24.0f;

// Tilt reaction
const unsigned long TILT_REACTION_COOLDOWN = 3000;

unsigned long previousTiltReactionMillis = 0;

bool tiltReactionPending = false;//a fost detectata o inclinare, reactia asteapta sa fie afisata
bool tiltReactionTriggered = false;//e detectat un eveniment nou, nu schimbam nimic cand mentinem pozitia

enum CatMessage {
  NO_MESSAGE,
  STILL_SLEEPY,
  TOO_TIRED,
  TOO_HUNGRY,
  ALREADY_FULL,
  PURRING,
  CLEAN_CAT
};

CatMessage currentMessage = NO_MESSAGE;

unsigned long messageStartMillis = 0;
const unsigned long MESSAGE_DURATION = 2000;

//Trebuie redesenata sau nu pisicuta: redesenarea la cerere, folosind un indicator de modificare (dirty flag)
bool needsRedraw = true;

//Joystick
bool previousButtonState = HIGH;

enum JoystickDirection {
  CENTER,
  UP,
  DOWN,
  LEFT,
  RIGHT
};

JoystickDirection joystickDirection = CENTER;

//Starile interfetei
enum Screen {
  HOME_SCREEN,
  MAIN_MENU,
  STATS_SCREEN,
  ENVIRONMENT_SCREEN,
  CARE_MENU,
  AWAY_SCREEN
};

Screen currentScreen = HOME_SCREEN;

int selectedMenuItem = 0;
const int MAIN_MENU_ITEMS = 6;
const int AWAY_SLOWDOWN = 5;
const int CARE_MENU_ITEMS = 6;

bool awayMode = false;

//Inimioara
bool showHeart = false;
unsigned long heartStartMillis = 0;
const unsigned long HEART_DURATION = 2000;

// Joaca
bool isPlaying = false;
unsigned long playStartMillis = 0;
const unsigned long PLAY_DURATION = 4000;
const unsigned long PLAY_TAIL_INTERVAL = 120;

// Hranirea
bool showFish = false;
unsigned long fishStartMillis = 0;
const unsigned long FISH_DURATION = 2000;

// Nevoile lui PurrPal
int happiness = 70;
int energy = 50;
int satiety = 40;
int hygiene = 40;
int health = 100;

const int MIN_STAT = 0;
const int MAX_STAT = 100;

// Degradarea nevoilor in timp
unsigned long previousNeedsMillis = 0;

const unsigned long NEEDS_INTERVAL = 1000;//ceas comun
//4 acumulatoare independente
unsigned long happinessElapsed = 0;
unsigned long energyElapsed = 0;
unsigned long satietyElapsed = 0;
unsigned long hygieneElapsed = 0;

const unsigned long HAPPINESS_DECAY = 5000;
const unsigned long ENERGY_DECAY = 8000;
const unsigned long SATIETY_DECAY = 6000;
const unsigned long HYGIENE_DECAY = 30000;

//Sanatatea
unsigned long previousHealthMillis = 0;
unsigned long healthRecoveryElapsed = 0;
unsigned long previousHealthIconMillis = 0;

const unsigned long HEALTH_CHECK_INTERVAL = 10000;
const unsigned long HEALTH_RECOVERY_INTERVAL = 20000;
const unsigned long HEALTH_ICON_INTERVAL = 600;

const int LOW_HEALTH_THRESHOLD = 50;

bool showHealthIcon = true;

// Sound settings
bool soundEnabled = true;

// Buzzer melodies
const int petMelody[] = {
  NOTE_C5, NOTE_E5, NOTE_C5
};
const unsigned int petDurations[] = {
  120, 120, 180
};

const int feedMelody[] = {
  NOTE_E5, NOTE_G5, NOTE_C6
};
const unsigned int feedDurations[] = {
  100, 100, 160
};

const int playMelody[] = {
  NOTE_C5, NOTE_E5, NOTE_G5, NOTE_C6, NOTE_G5
};
const unsigned int playDurations[] = {
  80, 80, 80, 120, 90
};

const int sleepMelody[] = {
  NOTE_G5, NOTE_E5, NOTE_C5
};
const unsigned int sleepDurations[] = {
  150, 180, 270
};

const int wakeMelody[] = {
  NOTE_C5, NOTE_G5, NOTE_C6
};
const unsigned int wakeDurations[] = {
  100, 100, 160
};

const int cleanMelody[] = {
  NOTE_E5, NOTE_G5, NOTE_A5, NOTE_C6
};

const unsigned int cleanDurations[] = {
  90, 90, 90, 180
};

// Current melody state
const int* currentMelody = nullptr;
const unsigned int* currentDurations = nullptr;

byte melodyLength = 0;
byte currentNote = 0;

bool melodyPlaying = false;
unsigned long previousNoteMillis = 0;

void stopMelody() {
  noTone(BUZZER_PIN);
  melodyPlaying = false;
}

void toggleSound() {
  soundEnabled = !soundEnabled;

  if (!soundEnabled) {
    stopMelody();
  }

  needsRedraw = true;
}

void startMelody(const int* notes,
                 const unsigned int* durations,
                 byte length) {
  if (awayMode || !soundEnabled) {
    return;
  }

  stopMelody();

  currentMelody = notes;
  currentDurations = durations;
  melodyLength = length;

  currentNote = 0;
  melodyPlaying = true;
  previousNoteMillis = millis();

  tone(
    BUZZER_PIN,
    currentMelody[currentNote],
    currentDurations[currentNote] * 9UL / 10
  );
}

void updateMelody() {
  if (!melodyPlaying) {
    return;
  }

  unsigned long currentMillis = millis();

  if (currentMillis - previousNoteMillis <
      currentDurations[currentNote]) {
    return;
  }

  currentNote++;

  if (currentNote >= melodyLength) {
    stopMelody();
    return;
  }

  previousNoteMillis = currentMillis;

  tone(
    BUZZER_PIN,
    currentMelody[currentNote],
    currentDurations[currentNote] * 9UL / 10
  );
}

//Functia care schimba ecranul
void changeScreen(Screen newScreen) {
  currentScreen = newScreen;
  selectedMenuItem = 0;

  needsRedraw = true;
}

//Functie care muta selectia pe ecran
void moveMenuSelection(int direction, int itemCount) {
  selectedMenuItem += direction;

  if (selectedMenuItem < 0) {
    selectedMenuItem = itemCount - 1;
  }

  if (selectedMenuItem >= itemCount) {
    selectedMenuItem = 0;
  }

  needsRedraw = true;
}

void drawMainMenu() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(34, 3);
  display.print(F("PURRPAL"));

  int firstItem = (selectedMenuItem / 4) * 4;
  for (int i = firstItem; i < firstItem + 4 && i < MAIN_MENU_ITEMS; i++) {
    display.setCursor(20, 17 + (i - firstItem) * 12);

    if (selectedMenuItem == i) {
      display.print(F("> "));
    } else {
      display.print(F("  "));
    }

    switch (i) {
      case 0:
        display.print(F("Stats"));
        break;

      case 1:
        display.print(F("Environment"));
        break;

      case 2:
        display.print(F("Care"));
        break;

      case 3:
        display.print(F("Sound: "));
        display.print(soundEnabled ? F("ON") : F("OFF"));
        break;

      case 4:
        display.print(F("Away"));
        break;

      case 5:
        display.print(F("Back"));
        break;
    }
  }
}

void drawEnvironmentScreen() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(28, 0);
  display.print(F("ENVIRONMENT"));
  display.drawLine(0, 11, 127, 11, SSD1306_WHITE);

  display.setCursor(3, 17);
  display.print(F("Light: "));
  display.print(lightRaw);
  display.print(F("/1023"));

  display.setCursor(3, 29);
  display.print(F("Temp: "));
  if (temperatureValid) {
    display.print(temperatureC, 1);
    display.print(F(" C"));
  } else {
    display.print(F("N/A"));
  }

  display.setCursor(3, 41);
  display.print(F("Tilt: "));
  display.print(tiltStable == LOW ? F("CLOSED") : F("OPEN"));

  display.setCursor(3, 53);
  display.print(F("Changes: "));
  display.print(tiltChanges);
}

void updateEnvironment() {
  unsigned long now = millis();
  if (now - previousEnvMillis < ENV_READ_INTERVAL) return;
  previousEnvMillis = now;

  int newLight = analogRead(LDR_PIN);
  int ntcRaw = analogRead(NTC_PIN);
  lightRaw = newLight;

  // 5V -> 10k -> A3 -> NTC -> GND
  if (ntcRaw > 0 && ntcRaw < 1023) {
    float ntcOhms = NTC_SERIES_OHMS * ntcRaw / (1023.0f - ntcRaw);
    float invKelvin = 1.0f / (NTC_NOMINAL_C + 273.15f)
                    + log(ntcOhms / NTC_NOMINAL_OHMS) / NTC_BETA;
    temperatureC = 1.0f / invKelvin - 273.15f;
    temperatureValid = true;
  } else {
    temperatureValid = false;
  }
  if (currentScreen == ENVIRONMENT_SCREEN) needsRedraw = true;
}

void updateLightReaction() {
  bool isDark = lightRaw < DARK_THRESHOLD;

  if (isDark && !wasDark) {
    darkReactionPending = true;
  }

  if (!isDark) {
    darkReactionPending = false;
  }

  wasDark = isDark;
}

void updateTemperatureReaction() {
  // Ignore invalid temperature measurements.
  if (!temperatureValid) {
    return;
  }

  TemperatureZone newZone = currentTemperatureZone;

  switch (currentTemperatureZone) {

    case NORMAL_TEMP:
      if (temperatureC < COLD_ENTER) {
        newZone = COLD_TEMP;
      }
      else if (temperatureC > HOT_ENTER) {
        newZone = HOT_TEMP;
      }
      break;

    case COLD_TEMP:
      if (temperatureC > COLD_EXIT) {
        newZone = NORMAL_TEMP;
      }
      break;

    case HOT_TEMP:
      if (temperatureC < HOT_EXIT) {
        newZone = NORMAL_TEMP;
      }
      break;
  }

  // Detect a transition to a new temperature zone.
  if (newZone != currentTemperatureZone) {
    currentTemperatureZone = newZone;

    // Cancel any older temperature event.
    coldReactionPending = false;
    hotReactionPending = false;

    if (newZone == COLD_TEMP) {
      coldReactionPending = true;
    }
    else if (newZone == HOT_TEMP) {
      hotReactionPending = true;
    }
  }
}

void updateTilt() {
  unsigned long now = millis();
  int raw = digitalRead(TILT_PIN);
  if (raw != lastTiltRaw) lastTiltChangeMillis = now;
  if (now - lastTiltChangeMillis >= TILT_DEBOUNCE_MS && raw != tiltStable) {
    tiltStable = raw;
    tiltChanges++;

    if (tiltStable == LOW){
      tiltReactionTriggered = true;
    }

    if (currentScreen == ENVIRONMENT_SCREEN) needsRedraw = true;
  }
  lastTiltRaw = raw;
}

void updateTiltReaction() {
  unsigned long currentMillis = millis();

  if (!tiltReactionTriggered) {
    return;
  }

  // Consumam evenimentul, pentru a nu-l procesa la fiecare loop
  tiltReactionTriggered = false;

  // Verificam daca pisi doarme sau suntem in modul Away
  if (catState == SLEEPING || awayMode) {
    return;
  }

  // Verificam daca au trecut cel putin 3 secunde de la ultima inclinare acceptata
  if (previousTiltReactionMillis != 0 &&
      currentMillis - previousTiltReactionMillis <
          TILT_REACTION_COOLDOWN) {
    return;
  }

  previousTiltReactionMillis = currentMillis;
  tiltReactionPending = true;
}

void drawAwayScreen() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(46, 5);
  display.print(F("AWAY"));

  // Luna
  display.fillCircle(64, 29, 12, SSD1306_WHITE);
  display.fillCircle(70, 24, 11, SSD1306_BLACK);

  display.setCursor(35, 46);
  display.print(F("See you!"));

  display.setCursor(13, 56);
  display.print(F("Press to return"));
}

void enterAwayMode() {
  awayMode = true;

  // Oprim doar animatiile actiunilor curente
  showHeart = false;
  showFish = false;
  isPlaying = false;
  currentMessage = NO_MESSAGE;
  currentReaction = NO_REACTION;
  //Oprim orice melodie
  stopMelody();

  changeScreen(AWAY_SCREEN);
}

void exitAwayMode() {
  awayMode = false;
  changeScreen(HOME_SCREEN);
}

void drawStatsScreen() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(42, 0);
  display.print(F("STATS"));

  display.setCursor(5, 11);
  display.print(F("Happiness: "));
  display.print(happiness);

  display.setCursor(5, 21);
  display.print(F("Energy:    "));
  display.print(energy);

  display.setCursor(5, 31);
  display.print(F("Food:      "));
  display.print(satiety);

  display.setCursor(5, 41);
  display.print(F("Hygiene:   "));
  display.print(hygiene);

  display.setCursor(5, 51);
  display.print(F("Health:    "));
  display.print(health);
}

void drawCareMenu() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(45, 0);
  display.print(F("CARE"));

  const char* options[] = {
    "Feed",
    "Play",
    "Pet",
    "Clean",
    "Sleep",
    "Back"
  };

  // Afisam cate 4 optiuni, cu derulare
  int firstItem = (selectedMenuItem / 4) * 4;

  for (int i = firstItem;
       i < firstItem + 4 && i < CARE_MENU_ITEMS;
       i++) {

    display.setCursor(20, 14 + (i - firstItem) * 12);

    display.print(i == selectedMenuItem ? F("> ") : F("  "));
    display.print(options[i]);
  }
}

CatMood getCatMood() {
  if (energy < 20) {
    return TIRED;
  }

  if (happiness < 30 || satiety < 20) {
    return SAD;
  }

  return HAPPY;
}

void drawEyes(bool closed) {
  // Somnul si clipitul au prioritate
  if (closed) {
    display.drawLine(52, 30, 58, 30, SSD1306_BLACK);
    display.drawLine(71, 30, 77, 30, SSD1306_BLACK);
    return;
  }
  //Daca are loc o inclinare
  if (currentReaction == TILT_REACTION) {
    display.drawCircle(55, 30, 4, SSD1306_BLACK);
    display.drawCircle(74, 30, 4, SSD1306_BLACK);

    display.fillCircle(55, 30, 1, SSD1306_BLACK);
    display.fillCircle(74, 30, 1, SSD1306_BLACK);

    return;
  }
  //Daca ii e frig, isi inchide ochii
  if (currentReaction == COLD_REACTION) {
    display.drawLine(52, 29, 55, 32, SSD1306_BLACK);
    display.drawLine(55, 32, 58, 29, SSD1306_BLACK);

    display.drawLine(71, 29, 74, 32, SSD1306_BLACK);
    display.drawLine(74, 32, 77, 29, SSD1306_BLACK);

    return;
  }
  //Daca ii e cald, ochisorii sunt obositi
  if (currentReaction == HOT_REACTION) {
    display.drawLine(52, 30, 58, 30, SSD1306_BLACK);
    display.drawLine(71, 30, 77, 30, SSD1306_BLACK);

    display.drawPixel(55, 32, SSD1306_BLACK);
    display.drawPixel(74, 32, SSD1306_BLACK);

    return;
  }

  if (health < LOW_HEALTH_THRESHOLD) {
  // Sprancene inclinate
  display.drawLine(52, 27, 58, 29, SSD1306_BLACK);
  display.drawLine(71, 29, 77, 27, SSD1306_BLACK);

  // Ochi obositi
  display.drawLine(52, 32, 58, 32, SSD1306_BLACK);
  display.drawLine(71, 32, 77, 32, SSD1306_BLACK);

  return;
  }

  CatMood mood = getCatMood();

  switch (mood) {
    case HAPPY:
      display.fillCircle(55, 30, 2, SSD1306_BLACK);
      display.fillCircle(74, 30, 2, SSD1306_BLACK);
      break;

    case TIRED:
      // Ochi pe jumatate inchisi
      display.drawLine(52, 30, 58, 30, SSD1306_BLACK);
      display.drawLine(71, 30, 77, 30, SSD1306_BLACK);

      display.drawPixel(55, 31, SSD1306_BLACK);
      display.drawPixel(74, 31, SSD1306_BLACK);
      break;

    case SAD:
      // Sprancene inclinate
      display.drawLine(52, 27, 58, 29, SSD1306_BLACK);
      display.drawLine(71, 29, 77, 27, SSD1306_BLACK);

      display.fillCircle(55, 32, 2, SSD1306_BLACK);
      display.fillCircle(74, 32, 2, SSD1306_BLACK);
      break;
  }
}


void drawTail() {

  if (tailFrame == 0) {
    // Codita inclinata usor spre stanga
    display.drawLine(82, 49, 94, 49, SSD1306_WHITE);
    display.drawLine(94, 49, 98, 43, SSD1306_WHITE);
    display.drawLine(98, 43, 95, 38, SSD1306_WHITE);

    display.drawLine(82, 50, 94, 50, SSD1306_WHITE);
    display.drawLine(94, 50, 99, 44, SSD1306_WHITE);
    display.drawLine(99, 44, 96, 38, SSD1306_WHITE);

  } else if (tailFrame == 1) {
    // Codita in pozitia de mijloc
    display.drawLine(82, 49, 95, 49, SSD1306_WHITE);
    display.drawLine(95, 49, 100, 43, SSD1306_WHITE);
    display.drawLine(100, 43, 98, 38, SSD1306_WHITE);

    display.drawLine(82, 50, 95, 50, SSD1306_WHITE);
    display.drawLine(95, 50, 101, 44, SSD1306_WHITE);
    display.drawLine(101, 44, 99, 38, SSD1306_WHITE);

  } else {
    // Codita inclinata usor spre dreapta
    display.drawLine(82, 49, 97, 49, SSD1306_WHITE);
    display.drawLine(97, 49, 103, 44, SSD1306_WHITE);
    display.drawLine(103, 44, 103, 39, SSD1306_WHITE);

    display.drawLine(82, 50, 97, 50, SSD1306_WHITE);
    display.drawLine(97, 50, 104, 45, SSD1306_WHITE);
    display.drawLine(104, 45, 104, 39, SSD1306_WHITE);
  }
}


void drawMouth() {
  if (catState == SLEEPING) {
    display.drawLine(62, 43, 66, 43, SSD1306_BLACK);
    return;
  }

  if (health < LOW_HEALTH_THRESHOLD) {
    // Gurita trista
    display.drawLine(60, 44, 62, 42, SSD1306_BLACK);
    display.drawLine(62, 42, 66, 42, SSD1306_BLACK);
    display.drawLine(66, 42, 68, 44, SSD1306_BLACK);
    return;
  }
  //Gurita socata
  if (currentReaction == TILT_REACTION) {
    display.drawCircle(64, 43, 3, SSD1306_BLACK);
    return;
  }
  //Expresie pentru frig (:\)
  if (currentReaction == COLD_REACTION) {
    display.drawLine(61, 43, 63, 42, SSD1306_BLACK);
    display.drawLine(63, 42, 65, 44, SSD1306_BLACK);
    display.drawLine(65, 44, 68, 43, SSD1306_BLACK);
    return;
  }
  //Expresie pentru caldura (:D)
  if (currentReaction == HOT_REACTION) {
    //Gurita
    display.drawLine(61, 42, 67, 42, SSD1306_BLACK);
    display.drawLine(61, 42, 63, 45, SSD1306_BLACK);
    display.drawLine(67, 42, 65, 45, SSD1306_BLACK);
    //Limba
    display.fillRoundRect(63, 44, 3, 4, 1, SSD1306_BLACK);
    return;
  }

  CatMood mood = getCatMood();

  switch (mood) {
    case HAPPY:
      // Zambet mic, in forma de W
      display.drawLine(60, 42, 62, 44, SSD1306_BLACK);
      display.drawLine(62, 44, 64, 42, SSD1306_BLACK);
      display.drawLine(64, 42, 66, 44, SSD1306_BLACK);
      display.drawLine(66, 44, 68, 42, SSD1306_BLACK);
      break;

    case TIRED:
      // Gurita neutra
      display.drawLine(61, 43, 67, 43, SSD1306_BLACK);
      break;

    case SAD:
      // Gurita orientata in jos
      display.drawLine(60, 44, 62, 42, SSD1306_BLACK);
      display.drawLine(62, 42, 66, 42, SSD1306_BLACK);
      display.drawLine(66, 42, 68, 44, SSD1306_BLACK);
      break;
  }
}

//Desenarea inimioarei
void drawHeart() {
  display.fillCircle(103, 23, 4, SSD1306_WHITE);
  display.fillCircle(111, 23, 4, SSD1306_WHITE);

  display.fillTriangle(
    99, 24,
    115, 24,
    107, 31,
    SSD1306_WHITE
  );
}

//Desenam pestisorul
void drawFish() {
  // Corpul pestisorului
  display.fillCircle(108, 23, 5, SSD1306_WHITE);

  // Coada
  display.fillTriangle(
    113, 23,
    120, 18,
    120, 28,
    SSD1306_WHITE
  );

  // Ochiul
  display.drawPixel(106, 22, SSD1306_BLACK);
}

void drawDirt() {
  if (hygiene >= 30) {
    return;
  }

  // Pete mici pe corpul pisicutei
  display.fillCircle(55, 48, 2, SSD1306_BLACK);
  display.fillCircle(75, 50, 2, SSD1306_BLACK);

  // O pata mai mica
  display.drawPixel(61, 51, SSD1306_BLACK);
  display.drawPixel(62, 52, SSD1306_BLACK);
}

//Simbol medical
void drawHealthWarning() {
  if (health >= LOW_HEALTH_THRESHOLD || !showHealthIcon) {
    return;
  }

  // Mic simbol medical in partea dreapta
  display.drawLine(107, 24, 117, 24, SSD1306_WHITE);
  display.drawLine(112, 19, 112, 29, SSD1306_WHITE);
}

//Reactii
void drawReaction() {
  if (catState == SLEEPING) {
    return;
  }

  // Reactiile utilizatorului au prioritate
  if (showHeart || showFish || isPlaying ||
    currentMessage != NO_MESSAGE) {
  return;
}

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  switch (currentReaction) {
    case LOVE_REACTION:
      drawHeart();
      break;

    case SLEEPY_REACTION:
      display.setCursor(108, 20);
      display.print("Z");
      break;

    case HUNGRY_REACTION:
      display.setCursor(108, 20);
      display.print("!");
      break;

    case DARK_REACTION:
      display.setCursor(96,25);
      display.print(F("DARK!"));
      break;

    case COLD_REACTION:
      display.setCursor(96, 25);
      display.print(F("BRRR!"));
      break;

  case HOT_REACTION:
    display.setCursor(100, 25);
    display.print(F("HOT!"));
    break;

  case TILT_REACTION:
    display.setCursor(96, 25);
    display.print(F("WHOA!"));
    break;

    case NO_REACTION:
      break;
  }
}

void drawCatMessage() {
  if (currentMessage == NO_MESSAGE) {
    return;
  }

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  switch (currentMessage) {
    case STILL_SLEEPY:
      display.setCursor(96, 18);
      display.print(F("STILL"));
      display.setCursor(96, 28);
      display.print(F("SLEEP"));
      display.setCursor(96, 38);
      display.print(F("Y!"));
      break;

    case TOO_TIRED:
      display.setCursor(96, 22);
      display.print(F("TOO"));
      display.setCursor(96, 32);
      display.print(F("TIRED"));
      break;

    case TOO_HUNGRY:
      display.setCursor(96, 22);
      display.print(F("HUNGR"));
      display.setCursor(96, 32);
      display.print(F("Y!"));
      break;

    case ALREADY_FULL:
      display.setCursor(96, 22);
      display.print(F("I'M"));
      display.setCursor(96, 32);
      display.print(F("FULL!"));
      break;

    case PURRING:
      display.setCursor(96, 22);
      display.print(F("PURR"));
      display.setCursor(96, 32);
      display.print(F("<3"));
      break;

    case CLEAN_CAT:
    display.setCursor(96, 22);
    display.print(F("CLEAN"));

    display.setCursor(102, 34);
    display.print(F("* *"));
    break;

    case NO_MESSAGE:
      break;
  }
}

void drawSoundIcon() {
  const int x = 108;
  const int y = 2;

  // Speaker body
  display.fillRect(x, y + 4, 4, 5, SSD1306_WHITE);

  // Speaker cone
  display.fillTriangle(
    x + 3, y + 4,
    x + 9, y,
    x + 9, y + 13,
    SSD1306_WHITE
  );

  if (soundEnabled) {
    // Sound wave
    display.drawLine(x + 12, y + 3, x + 14, y + 5,
                     SSD1306_WHITE);
    display.drawLine(x + 14, y + 5, x + 14, y + 8,
                     SSD1306_WHITE);
    display.drawLine(x + 14, y + 8, x + 12, y + 10,
                     SSD1306_WHITE);
  }
  else {
    // Crossed-out speaker
    display.drawLine(x + 11, y + 2, x + 16, y + 11,
                     SSD1306_WHITE);
    display.drawLine(x + 16, y + 2, x + 11, y + 11,
                     SSD1306_WHITE);
  }
}

//Tremura pisi
void drawShiver() {
  if (currentReaction != COLD_REACTION || !shiverFrame) {
    return;
  }

  // Left shivering marks
  display.drawLine(33, 27, 36, 30, SSD1306_WHITE);
  display.drawLine(36, 30, 33, 33, SSD1306_WHITE);

  // Right shivering marks
  display.drawLine(94, 27, 97, 30, SSD1306_WHITE);
  display.drawLine(97, 30, 94, 33, SSD1306_WHITE);
}

// Deseneaza pisicuta in pozitie sezand
void drawCat() {

  //Difuzor sunet ON sau OFF
  drawSoundIcon();
  // Acces la meniul principal
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(3, 12);
  display.print(F("MENU"));

  display.setCursor(5, 24);
  display.print(F("<"));

  // 1. Codita
  drawTail();

  // 2. Corpul
  display.fillRoundRect(48, 37, 35, 23, 11, SSD1306_WHITE);

  // 3. Labutele
  display.fillRoundRect(45, 52, 16, 9, 4, SSD1306_WHITE);
  display.fillRoundRect(69, 52, 16, 9, 4, SSD1306_WHITE);

  // Separatia dintre labute
  display.drawLine(65, 54, 65, 60, SSD1306_BLACK);

  // 4. Urechile
  display.fillTriangle(
    43, 20,
    46, 5,
    58, 18,
    SSD1306_WHITE
  );

  display.fillTriangle(
    71, 18,
    83, 5,
    86, 20,
    SSD1306_WHITE
  );

  // 5. Capul
 display.fillRoundRect(41, 17, 47, 31, 15, SSD1306_WHITE);

 //6. Gâtul = mici linii care separa capul de corp
display.drawLine(46, 46, 50, 49, SSD1306_BLACK);
display.drawLine(83, 46, 79, 49, SSD1306_BLACK);

  // 7. Ochii
  drawEyes(catState == SLEEPING || eyesClosed);

  // 8. Nasul
  display.fillTriangle(
    62, 37,
    67, 37,
    64, 40,
    SSD1306_BLACK
  );

  // Gurita pisicutei
  drawMouth();

  // Murdarie pe pisicuta
  drawDirt();
  
  // 9. Mustatile
  display.drawLine(49, 38, 37, 35, SSD1306_WHITE);
  display.drawLine(49, 41, 37, 43, SSD1306_WHITE);

  display.drawLine(80, 38, 92, 35, SSD1306_WHITE);
  display.drawLine(80, 41, 92, 43, SSD1306_WHITE);

  //Tremurat
  drawShiver();

  //Mesaj somnic
  if (catState == SLEEPING) {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(96, 12);
  display.print("Zzz");
  }

    // Zona de comunicare
  if (currentMessage != NO_MESSAGE) {
    drawCatMessage();

  //Inimioara
  } else if (showHeart && catState == AWAKE) {
    drawHeart();
  //Pestisorul
  } else if (showFish && catState == AWAKE) {
    drawFish();
  //Simbol medical
  } else if (health < LOW_HEALTH_THRESHOLD) {
  drawHealthWarning();
  //Reactii spontane
  } else {
    drawReaction();
  }

}

void drawCurrentScreen() {
  display.clearDisplay();

  switch (currentScreen) {
    case HOME_SCREEN:
      drawCat();
      break;

    case MAIN_MENU:
      drawMainMenu();
      break;

    case STATS_SCREEN:
      drawStatsScreen();
      break;

    case ENVIRONMENT_SCREEN:
      drawEnvironmentScreen();
      break;

    case CARE_MENU:
      drawCareMenu();
      break;

    case AWAY_SCREEN:
    drawAwayScreen();
    break;
  }

  display.display();
}

void updateBlink() {
  unsigned long currentMillis = millis();

  //daca ochii sunt deschisi si au trecut 3 secunde, ii inchidem
  if (!eyesClosed &&
      currentMillis - previousBlinkMillis >= BLINK_INTERVAL) {

    eyesClosed = true;
    previousBlinkMillis = currentMillis;
    needsRedraw = true;
  //daca ochii sunt inchisi si au trecut 150 ms ii deschidem
  } else if (eyesClosed &&
         currentMillis - previousBlinkMillis >= BLINK_DURATION) {

    eyesClosed = false;
    previousBlinkMillis = currentMillis;
    needsRedraw = true;
  }
}

void updateTail() {
  unsigned long currentMillis = millis();

  unsigned long currentInterval =
    isPlaying ? PLAY_TAIL_INTERVAL : TAIL_INTERVAL;

  if (currentMillis - previousTailMillis >= currentInterval) {
    previousTailMillis = currentMillis;

    static int direction = 1;//vrem sa isi pastreze valoare intre apelurile de functie
                             //memoreaza daca ne deplasam spre dreapta (1) sau spre stanga (-1)

    tailFrame += direction;
    needsRedraw = true;

    if (tailFrame == 2 || tailFrame == 0) {//codita se leagana de la stanga la dreapta
      direction = -direction;
    }
  }
}

void updateShiver() {
  if (currentReaction != COLD_REACTION) {
    shiverFrame = false;
    return;
  }

  unsigned long currentMillis = millis();

  if (currentMillis - previousShiverMillis >= SHIVER_INTERVAL) {
    previousShiverMillis = currentMillis;
    shiverFrame = !shiverFrame;
    needsRedraw = true;
  }
}

void updateCatState() {
  unsigned long currentMillis = millis();

  if (catState == AWAKE) {

    // Pisicuta adoarme daca este foarte obosita
    if (energy <= AUTO_SLEEP_ENERGY && !isPlaying) {
      putCatToSleep();
    }

  } else if (catState == SLEEPING) {

    // Recuperarea energiei in timpul somnului
    if (currentMillis - previousSleepRecoveryMillis >=
        SLEEP_RECOVERY_INTERVAL) {

      previousSleepRecoveryMillis = currentMillis;

      changeStats(0, SLEEP_RECOVERY_AMOUNT, 0);
      needsRedraw = true;
    }

    // Verificam daca a dormit suficient
    bool minimumSleepCompleted =
      currentMillis - previousStateMillis >= MIN_SLEEP_DURATION;

    // Se trezeste cand are suficienta energie
    if (minimumSleepCompleted && energy >= WAKE_UP_ENERGY) {
      wakeUpCat(true);
    }
  }
}

void updateHeart() {
  if (showHeart &&
      millis() - heartStartMillis >= HEART_DURATION) {

    showHeart = false;
    needsRedraw = true;
  }
}

void updatePlay() {
  if (isPlaying &&
      millis() - playStartMillis >= PLAY_DURATION) {

    isPlaying = false;
    needsRedraw = true;
  }
}

void updateFish() {
  if (showFish &&
      millis() - fishStartMillis >= FISH_DURATION) {

    showFish = false;
    needsRedraw = true;
  }
}

void updateHealthAnimation() {
  if (health >= LOW_HEALTH_THRESHOLD) {
    if (!showHealthIcon) {
      showHealthIcon = true;
      needsRedraw = true;
    }
    return;
  }

  unsigned long currentMillis = millis();

  if (currentMillis - previousHealthIconMillis >=
      HEALTH_ICON_INTERVAL) {

    previousHealthIconMillis = currentMillis;
    showHealthIcon = !showHealthIcon;

    needsRedraw = true;
  }
}

JoystickDirection readJoystickDirection() {
  int x = analogRead(JOYSTICK_X);
  int y = analogRead(JOYSTICK_Y);

  const int LOW_THRESHOLD = 300;
  const int HIGH_THRESHOLD = 700;

  if (x < LOW_THRESHOLD) {
    return LEFT;
  }

  if (x > HIGH_THRESHOLD) {
    return RIGHT;
  }

  if (y < LOW_THRESHOLD) {
    return UP;
  }

  if (y > HIGH_THRESHOLD) {
    return DOWN;
  }

  return CENTER;
}

void petCat() {
  if (catState == SLEEPING) {
    return;
  }

  if (happiness >= MAX_STAT) {
    showCatMessage(PURRING);
    return;
  }

  changeStats(10, 0, 0);

  startMelody(petMelody, petDurations, 3);

  showHeart = true;
  heartStartMillis = millis();

  currentMessage = NO_MESSAGE;

  needsRedraw = true;
}

void putCatToSleep() {
  if (catState == SLEEPING) {
    return;
  }

  catState = SLEEPING;
  previousStateMillis = millis();
  previousSleepRecoveryMillis = millis();

  currentMessage = NO_MESSAGE;
  showHeart = false;
  isPlaying = false;
  showFish = false;

  startMelody(sleepMelody, sleepDurations, 3);

  needsRedraw = true;
}

void wakeUpCat(bool completedSleep) {
  catState = AWAKE;
  previousStateMillis = millis();

  eyesClosed = false;
  previousBlinkMillis = millis();

  currentMessage = NO_MESSAGE;

  startMelody(wakeMelody, wakeDurations, 3);

  needsRedraw = true;
}

void playWithCat() {
  if (catState == SLEEPING || isPlaying) {
    return;
  }

  if (energy < 20) {
    showCatMessage(TOO_TIRED);
    return;
  }

  if (satiety < 20) {
    showCatMessage(TOO_HUNGRY);
    return;
  }

  isPlaying = true;
  playStartMillis = millis();

  changeStats(15, -10, 0);
  changeHygiene(-10);

  startMelody(playMelody, playDurations, 5);

  // Eliminam eventualul mesaj anterior
  currentMessage = NO_MESSAGE;

  needsRedraw = true;
}

void feedCat() {
  if (catState == SLEEPING) {
    return;
  }

  if (satiety >= MAX_STAT) {
    showCatMessage(ALREADY_FULL);
    return;
  }

  changeStats(0, 0, 20);
  
  startMelody(feedMelody, feedDurations, 3);

  showFish = true;
  fishStartMillis = millis();

  showHeart = false;
  currentMessage = NO_MESSAGE;

  needsRedraw = true;
}

void cleanCat() {
  if (catState == SLEEPING) {
    return;
  }

  changeHygiene(30);

  showHeart = false;
  showFish = false;

  startMelody(cleanMelody, cleanDurations, 4);

  showCatMessage(CLEAN_CAT);
}

void selectMenuItem() {
  if (currentScreen == MAIN_MENU) {
    switch (selectedMenuItem) {
      case 0:
        changeScreen(STATS_SCREEN);
        break;

      case 1:
        changeScreen(ENVIRONMENT_SCREEN);
        break;

      case 2:
        changeScreen(CARE_MENU);
        break;

      case 3:
        toggleSound();
        break;

      case 4:
        enterAwayMode();
        break;

      case 5:
        changeScreen(HOME_SCREEN);
        break;
    }
  }

  else if (currentScreen == STATS_SCREEN ||
           currentScreen == ENVIRONMENT_SCREEN) {
    changeScreen(MAIN_MENU);
  }

  else if (currentScreen == CARE_MENU) {
    switch (selectedMenuItem) {
      case 0:
        feedCat();
        break;

      case 1:
        playWithCat();
        break;

      case 2:
        petCat();
        break;

      case 3:
        cleanCat();
        break;

      case 4:
        putCatToSleep();
        break;

      case 5:
        changeScreen(MAIN_MENU);
        return;
    }

    // Dupa o actiune revenim la pisicuta
    changeScreen(HOME_SCREEN);
  }
}

void updateJoystick() {
  bool currentButtonState = digitalRead(JOYSTICK_SW);

  if (previousButtonState == HIGH &&
      currentButtonState == LOW) {

    if (currentScreen == AWAY_SCREEN) {
      exitAwayMode();
    }
    else if (currentScreen != HOME_SCREEN) {
      selectMenuItem();
    }

    else if (catState == SLEEPING) {
      if (energy > AUTO_SLEEP_ENERGY) {
        wakeUpCat(false);
      } else {
        showCatMessage(STILL_SLEEPY);
      }
    }

    else {
      petCat();
    }
  }

  previousButtonState = currentButtonState;
}

void updateJoystickDirection() {
  JoystickDirection newDirection = readJoystickDirection();

  if (newDirection == joystickDirection) {
    return;
  }

  joystickDirection = newDirection;

  // Nu executam actiuni cand joystick-ul revine in centru
  if (joystickDirection == CENTER) {
    return;
  }

  switch (currentScreen) {

    case HOME_SCREEN:
      switch (joystickDirection) {
        case UP:
          playWithCat();
          break;

        case DOWN:
          putCatToSleep();
          break;

        case LEFT:
          changeScreen(MAIN_MENU);
          break;

        case RIGHT:
          feedCat();
          break;

        default:
          break;
      }
      break;

    case MAIN_MENU:
      if (joystickDirection == UP) {
        moveMenuSelection(-1, MAIN_MENU_ITEMS);
      }
      else if (joystickDirection == DOWN) {
        moveMenuSelection(1, MAIN_MENU_ITEMS);
      }
      else if (joystickDirection == LEFT) {
        changeScreen(HOME_SCREEN);
      }
      break;

    case STATS_SCREEN:
    case ENVIRONMENT_SCREEN:
      if (joystickDirection == LEFT) {
        changeScreen(MAIN_MENU);
      }
      break;

    case CARE_MENU:
      if (joystickDirection == UP) {
        moveMenuSelection(-1, CARE_MENU_ITEMS);
      }
      else if (joystickDirection == DOWN) {
        moveMenuSelection(1, CARE_MENU_ITEMS);
      }
      else if (joystickDirection == LEFT) {
        changeScreen(MAIN_MENU);
      }
      break;

    case AWAY_SCREEN:
      // Ignoram directiile joystick-ului.
      // Iesirea se face prin apasarea butonului.
      break;
  }
}

void changeStats(int happinessChange,
                 int energyChange,
                 int satietyChange) {

  happiness = constrain(
    happiness + happinessChange, MIN_STAT, MAX_STAT
  );

  energy = constrain(
    energy + energyChange, MIN_STAT, MAX_STAT
  );

  satiety = constrain(
    satiety + satietyChange, MIN_STAT, MAX_STAT
  );
}

void changeHygiene(int amount) {
  int newHygiene = constrain(
    hygiene + amount,
    MIN_STAT,
    MAX_STAT
  );

  if (newHygiene != hygiene) {
    hygiene = newHygiene;
    needsRedraw = true;
  }
}

void changeHealth(int amount) {
  int newHealth = constrain(
    health + amount,
    MIN_STAT,
    MAX_STAT
  );

  if (newHealth != health) {
    health = newHealth;
    needsRedraw = true;
  }
}

void updateNeeds() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousNeedsMillis < NEEDS_INTERVAL) {
    return;
  }

  unsigned long elapsed = currentMillis - previousNeedsMillis;
  previousNeedsMillis = currentMillis;

  // In Away, nevoile de baza scad mai lent.
  unsigned long needsElapsed = elapsed;

  if (awayMode) {
    needsElapsed = elapsed / AWAY_SLOWDOWN;
  }

  happinessElapsed += needsElapsed;
  satietyElapsed += needsElapsed;
  hygieneElapsed += needsElapsed;

  // Energia si somnul continua normal.
  if (catState == AWAKE) {
    energyElapsed += elapsed;
  }

  bool statsChanged = false;

  while (happinessElapsed >= HAPPINESS_DECAY) {
    happinessElapsed -= HAPPINESS_DECAY;
    if (happiness > MIN_STAT) {
      happiness--;
      statsChanged = true;
    }
  }

  while (satietyElapsed >= SATIETY_DECAY) {
    satietyElapsed -= SATIETY_DECAY;
    if (satiety > MIN_STAT) {
      satiety--;
      statsChanged = true;
    }
  }

  while (energyElapsed >= ENERGY_DECAY) {
    energyElapsed -= ENERGY_DECAY;
    if (energy > MIN_STAT) {
      energy--;
      statsChanged = true;
    }
  }

  while (hygieneElapsed >= HYGIENE_DECAY) {
    hygieneElapsed -= HYGIENE_DECAY;

    if (hygiene > MIN_STAT) {
      hygiene--;
      statsChanged = true;
    }
  }

  if (statsChanged) {
    needsRedraw = true;
  }
}

void updateHealth() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousHealthMillis < HEALTH_CHECK_INTERVAL) {
    return;
  }

  unsigned long elapsed = currentMillis - previousHealthMillis;
  previousHealthMillis = currentMillis;

  bool criticalNeeds =
    satiety < 20 ||
    hygiene < 20 ||
    happiness < 20;

  bool goodNeeds =
    satiety >= 50 &&
    hygiene >= 50 &&
    happiness >= 50;

  if (criticalNeeds) {
    changeHealth(-2);
    healthRecoveryElapsed = 0;
  }
  else if (goodNeeds) {
    healthRecoveryElapsed += elapsed;

    if (healthRecoveryElapsed >= HEALTH_RECOVERY_INTERVAL) {
      changeHealth(1);
      healthRecoveryElapsed -= HEALTH_RECOVERY_INTERVAL;
    }
  }
  else {
    healthRecoveryElapsed = 0;
  }
}

void startReaction(CatReaction reaction) {
  currentReaction = reaction;
  reactionStartMillis = millis();
  needsRedraw = true;
}

//Reactiile cauzate de mediu
void updateEnvironmentalReactions() {

  // Movement has the highest environmental priority.
  if (tiltReactionPending) {
    tiltReactionPending = false;
    startReaction(TILT_REACTION);
  }
  else if (coldReactionPending) {
    coldReactionPending = false;
    startReaction(COLD_REACTION);
  }
  else if (hotReactionPending) {
    hotReactionPending = false;
    startReaction(HOT_REACTION);
  }
  else if (darkReactionPending) {
    darkReactionPending = false;
    startReaction(DARK_REACTION);
  }
}

//Reactiile spontane (limitate la intervalul REACTION_INTERVAL)
void updateSpontaneousReactions() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousReactionMillis <
      REACTION_INTERVAL) {
    return;
  }

  previousReactionMillis = currentMillis;

  if (energy < 20) {
    startReaction(SLEEPY_REACTION);
  }
  else if (satiety < 20) {
    startReaction(HUNGRY_REACTION);
  }
  else if (happiness >= 80) {
    startReaction(LOVE_REACTION);
  }
}

void updateReactions() {
  unsigned long currentMillis = millis();

  // Fara reactii in modurile Sleep sau Away
  if (catState == SLEEPING || awayMode) {
    if (currentReaction != NO_REACTION) {
      currentReaction = NO_REACTION;
      needsRedraw = true;
    }

    // Fara evenimente cauzate de mediu in aceste moduri
    tiltReactionPending = false;
    coldReactionPending = false;
    hotReactionPending = false;
    darkReactionPending = false;

    return;
  }

  // Terminarea reactiei curente inainte de inceperea unei alte reactii
  if (currentReaction != NO_REACTION) {
    if (currentMillis - reactionStartMillis >=
        REACTION_DURATION) {
      currentReaction = NO_REACTION;
      needsRedraw = true;
    } else {
      return;
    }
  }

  // Actiunile utilizatorului au prioritate
  if (showHeart || showFish || isPlaying ||
      currentMessage != NO_MESSAGE) {
    return;
  }

  // Evenimentele declansate de mediu sunt gestionate imediat dupa
  if (tiltReactionPending ||
      coldReactionPending ||
      hotReactionPending ||
      darkReactionPending) {
    updateEnvironmentalReactions();
    return;
  }

  // Reactiile spontane sunt periodice si au cea mai mica prioritate
  updateSpontaneousReactions();
}

void showCatMessage(CatMessage message) {
  currentMessage = message;
  messageStartMillis = millis();

  needsRedraw = true;
}

void updateCatMessage() {
  if (currentMessage != NO_MESSAGE &&
      millis() - messageStartMillis >= MESSAGE_DURATION) {

    currentMessage = NO_MESSAGE;
    needsRedraw = true;
  }
}
void setup() {

  Wire.begin();

  pinMode(JOYSTICK_SW, INPUT_PULLUP);
  pinMode(TILT_PIN, INPUT_PULLUP);
  lastTiltRaw = digitalRead(TILT_PIN);
  tiltStable = lastTiltRaw;
  pinMode(BUZZER_PIN, OUTPUT);
  noTone(BUZZER_PIN);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    while (true);
  }

  previousNeedsMillis = millis();

  previousHealthMillis = millis();

  previousReactionMillis = millis();

  drawCurrentScreen();

  needsRedraw = false;
}

void loop() {

  // Citim senzorii fara delay()
  updateEnvironment();
  updateTilt();//prima data stabilizam semnalul senzorului

  //Detectarea schimbarilor de lumina
  updateLightReaction();
  //Detectarea schimbarilor de temperatura
  updateTemperatureReaction();
  //Detectarea inclinarilor
  updateTiltReaction();//apoi decidem daca trebuie sa declansam o reactie

  // Actualizam nevoile
  updateNeeds();

  //Actualizam sanatatea
  updateHealth();
  updateHealthAnimation();

  // Verificam somnul si trezirea
  updateCatState();

  // Citim comenzile utilizatorului
  updateJoystick();
  updateJoystickDirection();

  //Actualizam melodiile
  updateMelody();

  // Actualizam animatiile actiunilor
  updateHeart();
  updatePlay();
  updateFish();

  // Reactii spontane
  updateReactions();
  //Mesaje de la pisi
  updateCatMessage();

  if (catState == AWAKE) {
    updateBlink();
    updateTail();
    updateShiver();
  }

  // Redesenam doar daca este necesar
  if (needsRedraw) {
  drawCurrentScreen();
  needsRedraw = false;
  }
}
