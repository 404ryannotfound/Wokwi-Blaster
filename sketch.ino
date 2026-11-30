/*
This project is to replicate an E-11 STormtrooper Blaster



Major componens list:
1- ESP32 C6 (seeed)
2- 0.91" OLED display is a compact 128×32-pixel  driven by an SSD1306 controller 
3- TP4056 CHARGING MODULE WITH BATTERY PROTECTION CIRCUIT
4- 10K RESISTORS = 3
5- 4.7L RESISTOR = 1

AUDIO Radial switch:
1 - SAFE
2 - Blaster: 1-7 random
3 - Stun:
4 - Special: 

AUDIO Files:

EFFECTS:
0001_Weapon_Initalising - (Power on 1st sound)
0002_Fully_Operational  - (Power on 3rd sound)
0003_Reload - (On reload button press)
0004_change - (Unused)
0005_Empty - (On trigger pull no ammo)
0025_Button_Select - (On radial switch select)
0026_Start - (Power on 2nd sound)
0027_Radio_Mode_Start - (On select buttton press)
0029_mag_loaded - (On magazine reed connection)
0030_No_Magazine - (On fire button press when no magazine)
0042_Laser_Sight_Activated - (Unused)
0043_Laser_Sight_Deactivated - (Unused)

BUTTON 2:
0007_E-11 (Red single chase)
0008_E-11 (Red single chase)
0009_E-11 (Red single chase)
0010_E-11 (Red single chase)
0011_E-11 (Red single chase)
0012_E-11 (Red single chase)
0013_E-11 (Red single chase)

BUTTON 3:
0014_E11_stun (Blue single chase)

BUTTON 4 selection:
0015_Sterling_SMG_Single (White single flash)
0016_Sterling_SMG_4_Shots (White four flashes)
0017_Boba_Fett_Blaster (Dark Green single chase)
0018_Dl44_Han_Blaster (Red single chase)
0019_Tie_Fighter_Fire (Red single chase)
0020_Flamethrower (Red / Orange / Yellow)
0021_Imperial_March (No lights)
0022_Cantina_Band (Party Mode)
0028_Chatter (No lights)

*/


#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_NeoPixel.h>
//#include <DFRobotDFPlayerMini.h>

// =====================================
// FORWARD DECLARATIONS
// =====================================

struct Button;
struct Weapon;

enum BlasterMode : int {
  SAFE,
  LASER,
  STUN,
  SPECIAL
};

bool buttonPressed(Button &button);
BlasterMode readSelector();
void fireWeapon(Weapon &weapon, int sound, int rounds, uint32_t barrelColour);

void startBarrelChase(uint32_t colour);
void updateBarrelAnimation();
void startFlameAnimation();

// ============================================
// E-11 BLASTER V2 - PHASE 3
// Weapon profiles, ammunition and selection
// ============================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_ADDRESS 0x3C

#define OLED_SDA 6
#define OLED_SCL 7

#define FIRE_BUTTON 2
#define RELOAD_BUTTON 3
#define MODE_POT 4
#define SELECT_BUTTON 5

#define MAGAZINE_SWITCH 12
#define POWER_SWITCH 13

#define DEBOUNCE_MS 35

#define BUZZER_PIN 8
#define FIRE_LED_PIN 9

#define STRIP_PIN 11
#define LED_COUNT 32

Adafruit_NeoPixel strip(
  LED_COUNT,
  STRIP_PIN,
  NEO_GRB + NEO_KHZ800
);

unsigned long fireLedOffAt = 0;

// Barrel animation engine
bool barrelChaseActive = false;
int barrelChasePosition = 0;
uint32_t barrelChaseColour = 0;
unsigned long barrelNextStepAt = 0;
// Sterling single-shot flash
bool barrelFlashActive = false;
unsigned long barrelFlashOffAt = 0;
// Sterling four-shot burst
bool barrelBurstActive = false;
int barrelBurstShotsRemaining = 0;
unsigned long barrelBurstNextAt = 0;

const uint16_t BURST_FLASH_DURATION = 50;
const uint16_t BURST_FLASH_INTERVAL = 145;

// Flamethrower animation
bool barrelFlameActive = false;
unsigned long barrelFlameStartAt = 0;
unsigned long barrelFlameEndAt = 0;
unsigned long barrelFlameNextAt = 0;

// Cantina ambient lighting
bool barrelCantinaActive = false;
unsigned long barrelCantinaNextAt = 0;

Adafruit_SSD1306 display(
  SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1
);

// =====================================
// DFPLAYER MINI
// =====================================

#define DF_RX_PIN   21  // ESP32 receives from DFPlayer TX
#define DF_TX_PIN   20  // ESP32 transmits to DFPlayer RX
#define DF_BUSY_PIN 10  // LOW = playing, HIGH = idle

HardwareSerial dfPlayerSerial(1);

bool lastAudioBusy = false;


// =====================================
// AUDIO CONTROLLER
// =====================================

void audioSendCommand(uint8_t command, uint16_t parameter) {

  uint8_t packet[10] = {
    0x7E,
    0xFF,
    0x06,
    command,
    0x00,
    (uint8_t)(parameter >> 8),
    (uint8_t)(parameter & 0xFF),
    0x00,
    0x00,
    0xEF
  };

  uint16_t checksum = 0;

  for (int i = 1; i < 7; i++) {
    checksum += packet[i];
  }

  checksum = 0 - checksum;

  packet[7] = checksum >> 8;
  packet[8] = checksum & 0xFF;

  dfPlayerSerial.write(packet, 10);
}

void audioSetVolume(uint8_t volume) {
  volume = constrain(volume, 0, 30);
  audioSendCommand(0x06, volume);
}

void audioPlayTrack(uint16_t track) {
  if (track == 0) return;

  Serial.print("[AUDIO] Playing track: ");
  Serial.println(track);

  audioSendCommand(0x03, track);
}

void audioStop() {
  audioSendCommand(0x16, 0);
}

bool audioIsPlaying() {
  return digitalRead(DF_BUSY_PIN) == LOW;
}




// ============================================
// RADIAL MODES
// ============================================

const char* modeNames[] = {
  "SAFE", "LASER", "STUN", "SPECIAL"
};

BlasterMode currentMode = SAFE;

// ============================================
// WEAPON PROFILES
// ============================================

struct Weapon {
  const char* name;
  int ammo;
  int capacity;
  int sound;
  int roundsPerShot;
};

// Each physical weapon has its own ammunition.
// Sterling single and burst share one magazine.

Weapon e11       = {"E-11", 25, 25, 0, 1};
Weapon stun      = {"STUN", 25, 25, 14, 1};
Weapon sterling  = {"STERLING", 32, 32, 0, 1};
Weapon boba      = {"BOBA FETT", 25, 25, 17, 1};
Weapon dl44      = {"DL-44", 25, 25, 18, 1};
Weapon tie       = {"TIE FIGHTER", 25, 25, 19, 1};
Weapon flame     = {"FLAMETHROWER", 25, 25, 20, 1};

// ============================================
// SPECIAL SELECTIONS
// ============================================

enum SpecialSelection {
  STERLING_SINGLE,
  STERLING_BURST,
  BOBA_FETT,
  DL44,
  TIE_FIGHTER,
  FLAMETHROWER,
  IMPERIAL_MARCH,
  CANTINA,
  RADIO_CHATTER
};

const char* specialNames[] = {
  "STERLING 1",
  "STERLING 4",
  "BOBA FETT",
  "DL-44",
  "TIE FIGHTER",
  "FLAMETHROWER",
  "IMPERIAL MARCH",
  "CANTINA",
  "RADIO CHATTER"
};

const int specialCount = 9;
int specialIndex = 0;

// ============================================
// BUTTON DEBOUNCE
// ============================================

struct Button {
  int pin;
  bool lastReading;
  bool stableState;
  unsigned long lastChange;
};

Button fireButton   = {FIRE_BUTTON, HIGH, HIGH, 0};
Button reloadButton = {RELOAD_BUTTON, HIGH, HIGH, 0};
Button selectButton = {SELECT_BUTTON, HIGH, HIGH, 0};

// Magazine detection
bool magazinePresent = true;
bool magazineLastReading = HIGH;
bool magazineStableReading = HIGH;
unsigned long magazineLastChange = 0;

// Main power switch (Wokwi simulation)
bool powerSwitchOn = true;
bool powerLastReading = HIGH;
bool powerStableReading = HIGH;
unsigned long powerLastChange = 0;

bool buttonPressed(Button &button) {
  bool reading = digitalRead(button.pin);

  if (reading != button.lastReading) {
    button.lastChange = millis();
    button.lastReading = reading;
  }

  if (millis() - button.lastChange >= DEBOUNCE_MS) {
    if (reading != button.stableState) {
      button.stableState = reading;
      return button.stableState == LOW;
    }
  }

  return false;
}

// ============================================
// MAGAZINE DETECTION
// ============================================

void updateMagazineSwitch() {

  bool reading = digitalRead(MAGAZINE_SWITCH);

  if (reading != magazineLastReading) {
    magazineLastReading = reading;
    magazineLastChange = millis();
  }

  if (millis() - magazineLastChange >= DEBOUNCE_MS &&
      reading != magazineStableReading) {

    magazineStableReading = reading;
    magazinePresent = (reading == LOW);

    if (magazinePresent) {
      Serial.println("[MAGAZINE] INSERTED");
      audioPlayTrack(29);
    } else {
      Serial.println("[MAGAZINE] REMOVED");
    }

    drawScreen();
  }
}


// ============================================
// MAIN POWER SWITCH (SIMULATION)
// ============================================

void updatePowerSwitch() {

  bool reading = digitalRead(POWER_SWITCH);

  if (reading != powerLastReading) {
    powerLastReading = reading;
    powerLastChange = millis();
  }

  if (millis() - powerLastChange >= DEBOUNCE_MS &&
      reading != powerStableReading) {

    powerStableReading = reading;
    powerSwitchOn = (reading == LOW);

    Serial.println(
      powerSwitchOn
        ? "[POWER] SWITCH ON"
        : "[POWER] SWITCH OFF"
    );
  }
}

// ============================================
// SELECTOR
// ============================================

BlasterMode readSelector() {
  int value = analogRead(MODE_POT);

  if (value < 1024) return SAFE;
  if (value < 2048) return LASER;
  if (value < 3072) return STUN;

  return SPECIAL;
}

// ============================================
// OLED
// ============================================

void drawScreen() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print("E-11 BLASTER");

  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display.setCursor(0, 13);

  if (currentMode == SAFE) {
    display.print("MODE: SAFE");
    display.setCursor(0, 24);
    display.print("FIRING DISABLED");
  }

  else if (currentMode == LASER) {
    display.print("WEAPON: E-11");
    display.setCursor(0, 24);
    display.print("AMMO: ");
    display.print(e11.ammo);
  }

  else if (currentMode == STUN) {
    display.print("WEAPON: STUN");
    display.setCursor(0, 24);
    display.print("AMMO: ");
    display.print(stun.ammo);
  }

  else {
    display.print("SPECIAL: ");
    display.print(specialNames[specialIndex]);

    display.setCursor(0, 24);

    switch (specialIndex) {
      case STERLING_SINGLE:
      case STERLING_BURST:
        display.print("AMMO: ");
        display.print(sterling.ammo);
        break;

      case BOBA_FETT:
        display.print("AMMO: ");
        display.print(boba.ammo);
        break;

      case DL44:
        display.print("AMMO: ");
        display.print(dl44.ammo);
        break;

      case TIE_FIGHTER:
        display.print("AMMO: ");
        display.print(tie.ammo);
        break;

      case FLAMETHROWER:
        display.print("AMMO: ");
        display.print(flame.ammo);
        break;

      case IMPERIAL_MARCH:
      case CANTINA:
      case RADIO_CHATTER:
        display.print("PRESS TRIGGER");
        break;
    }
  }

  display.display();
}


// ============================================
// BARREL LED ANIMATION ENGINE
// ============================================

void startBarrelChase(uint32_t colour) {
  barrelChaseColour = colour;
  barrelChasePosition = 0;
  barrelNextStepAt = 0;
  barrelChaseActive = true;
}

void startBarrelFlash(uint32_t colour, uint16_t durationMs) {

  barrelFlashActive = true;
  barrelFlashOffAt = millis() + durationMs;

  strip.fill(colour, 0, LED_COUNT);
  strip.show();
}

void startFlameAnimation() {

  barrelFlameActive = true;

  barrelFlameStartAt = millis();
  barrelFlameEndAt = millis() + 4500;
  barrelFlameNextAt = 0;
}

void startCantinaAnimation() {

  barrelCantinaActive = true;
  barrelCantinaNextAt = 0;

  Serial.println("[LED] CANTINA LIGHTING STARTED");
}

void startBarrelBurst() {

  barrelBurstActive = true;
  barrelBurstShotsRemaining = 3;

  // First flash happens immediately
  startBarrelFlash(
    strip.Color(255, 255, 255),
    BURST_FLASH_DURATION
  );

  barrelBurstNextAt = millis() + BURST_FLASH_INTERVAL;
}

void updateBarrelAnimation() {

  // Handle short full-barrel flash
  if (barrelFlashActive) {

    if ((long)(millis() - barrelFlashOffAt) >= 0) {
      strip.clear();
      strip.show();
      barrelFlashActive = false;
    }

    return;
  }

  // Handle remaining Sterling burst flashes
  if (barrelBurstActive) {

    if (barrelBurstShotsRemaining > 0 &&
        (long)(millis() - barrelBurstNextAt) >= 0) {

      startBarrelFlash(
        strip.Color(255, 255, 255),
        BURST_FLASH_DURATION
      );

      barrelBurstShotsRemaining--;
      barrelBurstNextAt = millis() + BURST_FLASH_INTERVAL;
    }

    if (barrelBurstShotsRemaining == 0 && !barrelFlashActive) {
      barrelBurstActive = false;
    }

    return;
  }

  // Handle flamethrower flame effect
  if (barrelFlameActive) {

    if ((long)(millis() - barrelFlameEndAt) >= 0) {
      strip.clear();
      strip.show();
      barrelFlameActive = false;
      return;
    }

    if ((long)(millis() - barrelFlameNextAt) < 0) return;

    // Calculate flame intensity
unsigned long elapsed = millis() - barrelFlameStartAt;

uint8_t intensity = 255;

// Begin fading after 3 seconds
if (elapsed > 3000) {

  intensity = map(
    elapsed,
    3000,
    4500,
    255,
    45
  );

  intensity = constrain(intensity, 45, 255);
}

for (int i = 0; i < LED_COUNT; i++) {

  uint8_t red = random(170, 256);
  uint8_t green = random(20, 150);

  // Scale both colours together
  red = (red * intensity) / 255;
  green = (green * intensity) / 255;

  strip.setPixelColor(
    i,
    strip.Color(red, green, 0)
  );
}

    strip.show();

    // New flame frame every 35ms
    barrelFlameNextAt = millis() + 35;

    return;
  }


  // Handle Cantina ambient lighting
  if (barrelCantinaActive) {

    // Wait for the next animation frame
    if ((long)(millis() - barrelCantinaNextAt) < 0) return;

    // Smooth, slow pulse
    float pulse = (sin(millis() / 450.0) + 1.0) / 2.0;

    // Warm amber brightness, never completely dark
    uint8_t brightness = 45 + (pulse * 110);

    for (int i = 0; i < LED_COUNT; i++) {

      // Small variation between pixels
      uint8_t variation = random(85, 116);

      uint8_t red = (brightness * variation) / 100;
      uint8_t green = (brightness * 65 * variation) / 25500;

      strip.setPixelColor(
        i,
        strip.Color(red, green, 0)
      );
    }

    strip.show();

    // Update every 35ms
    barrelCantinaNextAt = millis() + 35;

    return;
  }


  if (!barrelChaseActive) return;

  if ((long)(millis() - barrelNextStepAt) < 0) return;

  // Extract RGB values from the selected colour
  uint8_t red   = (barrelChaseColour >> 16) & 0xFF;
  uint8_t green = (barrelChaseColour >> 8) & 0xFF;
  uint8_t blue  = barrelChaseColour & 0xFF;

  // Clear previous animation frame
  strip.clear();

  // Bright head with fading tail
  const uint8_t tailBrightness[] = {255, 90, 30, 8};

  for (int tail = 0; tail < 4; tail++) {

    int pixel = barrelChasePosition - tail;

    if (pixel >= 0 && pixel < LED_COUNT) {

      uint8_t level = tailBrightness[tail];

      strip.setPixelColor(
        pixel,
        strip.Color(
          (red * level) / 255,
          (green * level) / 255,
          (blue * level) / 255
        )
      );
    }
  }

  strip.show();

  // Move the chase forward
  barrelChasePosition++;

  // 8 milliseconds between frames
  barrelNextStepAt = millis() + 8;

  // Finish after the tail has left the barrel
  if (barrelChasePosition >= LED_COUNT + 4) {
    strip.clear();
    strip.show();
    barrelChaseActive = false;
  }
}

// ============================================
// AMMUNITION / FIRING
// ============================================

void fireWeapon(Weapon &weapon, int sound, int rounds, uint32_t barrelColour) {

  (void)barrelColour; // Reserved for weapon-specific barrel effects

  if (weapon.ammo < rounds) {
    Serial.println("AMMO EMPTY");
    return;
  }

  weapon.ammo -= rounds;
  audioPlayTrack(sound);

  // Temporary firing feedback
  tone(BUZZER_PIN, 1400, 90);

  digitalWrite(FIRE_LED_PIN, HIGH);
  fireLedOffAt = millis() + 90;


  Serial.print(weapon.name);
  Serial.print(" FIRE | SOUND: ");
  Serial.print(sound);
  Serial.print(" | ROUNDS USED: ");
  Serial.print(rounds);
  Serial.print(" | REMAINING: ");
  Serial.println(weapon.ammo);
}

void fireCurrentWeapon() {

  if (currentMode == SAFE) {
    Serial.println("FIRING DISABLED - SAFE");
    return;
  }

    // Magazine safety interlock
  if (!magazinePresent) {
    Serial.println("[FIRING] BLOCKED - NO MAGAZINE");
    audioPlayTrack(30);
    return;
  }

  if (currentMode == LASER) {
    int sound = random(7, 14);
    // LASER - RED CHASE
    fireWeapon(e11, sound, 1, strip.Color(255, 0, 0));
    startBarrelChase(strip.Color(255, 0, 0));
    return;
  }

  if (currentMode == STUN) {
    // STUN - BLUE
    fireWeapon(stun, 14, 1, strip.Color(0, 0, 255));
    startBarrelChase(strip.Color(0, 0, 255));
    return;
  }

  switch (specialIndex) {

    case STERLING_SINGLE:
      fireWeapon(sterling, 15, 1, strip.Color(255, 255, 255));
      startBarrelFlash(strip.Color(255, 255, 255), 70);
      break;

    case STERLING_BURST:

      if (sterling.ammo >= 4) {
        fireWeapon(sterling, 16, 4, strip.Color(255, 255, 255));
        startBarrelBurst();
      } else {
        fireWeapon(sterling, 16, 4, strip.Color(255, 255, 255));
      }

      break;

    case BOBA_FETT:
      fireWeapon(boba, 17, 1, strip.Color(18, 107, 0));
      startBarrelChase(strip.Color(18, 107, 0));
      break;

    case DL44:
      fireWeapon(dl44, 18, 1, strip.Color(255, 0, 0));
      startBarrelChase(strip.Color(255, 0, 0));
      break;

    case TIE_FIGHTER:
      fireWeapon(tie, 19, 1, strip.Color(31, 186, 0));
      startBarrelChase(strip.Color(31, 186, 0));
      break;

    case FLAMETHROWER:
      if (flame.ammo > 0) {
        fireWeapon(flame, 20, 1, strip.Color(255, 0, 0));
        startFlameAnimation();
      } else {
        fireWeapon(flame, 20, 1, strip.Color(255, 0, 0));
      }
      break;

    case IMPERIAL_MARCH:
    Serial.println("IMPERIAL MARCH - PLAY ONCE");
    audioPlayTrack(21);
      break;

    case CANTINA:
      Serial.println("CANTINA - PLAY ONCE");
      audioPlayTrack(22);
      startCantinaAnimation();
      break;

    case RADIO_CHATTER:
    Serial.println("RADIO CHATTER - PLAY ONCE");
      audioPlayTrack(28);
      break;
  }
}

// ============================================
// RELOAD CURRENT WEAPON
// ============================================

void reloadCurrentWeapon() {

  if (currentMode == LASER) {
    e11.ammo = e11.capacity;
    Serial.println("E-11 RELOADED");
  }

  else if (currentMode == STUN) {
    stun.ammo = stun.capacity;
    Serial.println("STUN RELOADED");
  }

  else if (currentMode == SPECIAL) {

    switch (specialIndex) {

      case STERLING_SINGLE:
      case STERLING_BURST:
        sterling.ammo = sterling.capacity;
        Serial.println("STERLING RELOADED");
        break;

      case BOBA_FETT:
        boba.ammo = boba.capacity;
        Serial.println("BOBA FETT RELOADED");
        break;

      case DL44:
        dl44.ammo = dl44.capacity;
        Serial.println("DL-44 RELOADED");
        break;

      case TIE_FIGHTER:
        tie.ammo = tie.capacity;
        Serial.println("TIE FIGHTER RELOADED");
        break;

      case FLAMETHROWER:
        flame.ammo = flame.capacity;
        Serial.println("FLAMETHROWER RELOADED");
        break;

      default:
        Serial.println("NO AMMO TO RELOAD");
        break;
    }
  }

  else {
    Serial.println("SELECT A WEAPON TO RELOAD");
  }

  drawScreen();
}

// ============================================
// SETUP
// ============================================

void setup() {
  Serial.begin(115200);

  // DFPlayer UART
dfPlayerSerial.begin(
  9600,
  SERIAL_8N1,
  DF_RX_PIN,
  DF_TX_PIN
);

pinMode(DF_BUSY_PIN, INPUT_PULLUP);

delay(300);

audioSetVolume(20);

delay(100);

Serial.println("[AUDIO] DFPlayer initialised");

// Startup Placeholder


// RGB Strip
strip.begin();
strip.setBrightness(180);
strip.clear();
strip.show();


  pinMode(FIRE_BUTTON, INPUT_PULLUP);
  pinMode(RELOAD_BUTTON, INPUT_PULLUP);
  pinMode(SELECT_BUTTON, INPUT_PULLUP);
  pinMode(MAGAZINE_SWITCH, INPUT_PULLUP);

  pinMode(POWER_SWITCH, INPUT_PULLUP);

  powerLastReading = digitalRead(POWER_SWITCH);
  powerStableReading = powerLastReading;
  powerSwitchOn = (powerStableReading == LOW);
  powerLastChange = millis();

  Serial.println(
    powerSwitchOn
      ? "[POWER] SWITCH ON AT STARTUP"
      : "[POWER] SWITCH OFF AT STARTUP"
  );

  magazineLastReading = digitalRead(MAGAZINE_SWITCH);
  magazineStableReading = magazineLastReading;
  magazinePresent = (magazineStableReading == LOW);
  magazineLastChange = millis();

  Serial.println(
    magazinePresent
      ? "[MAGAZINE] INSERTED AT STARTUP"
      : "[MAGAZINE] ABSENT AT STARTUP"
  );
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(FIRE_LED_PIN, OUTPUT);

  digitalWrite(FIRE_LED_PIN, LOW);

  analogReadResolution(12);

  randomSeed(analogRead(MODE_POT));

  Wire.begin(OLED_SDA, OLED_SCL);

  if (!display.begin(
        SSD1306_SWITCHCAPVCC,
        OLED_ADDRESS
      )) {
    Serial.println("OLED INITIALISATION FAILED");
    while (true) delay(100);
  }

  currentMode = readSelector();

  drawScreen();

  Serial.println("E-11 V2 READY");

}


// ============================================
// MONITOR PLAYBACK
// ============================================
void audioUpdate() {

  bool playing = audioIsPlaying();

  if (playing != lastAudioBusy) {

    lastAudioBusy = playing;

    if (playing) {
      Serial.println("[AUDIO] Playback started");
        } else {
      Serial.println("[AUDIO] Playback finished");

      if (barrelCantinaActive) {
        barrelCantinaActive = false;
        strip.clear();
        strip.show();

        Serial.println("[LED] CANTINA LIGHTING STOPPED");
      }
    }
  }
}



// ============================================
// MAIN LOOP
// ============================================

void loop() {

  BlasterMode newMode = readSelector();
  updateMagazineSwitch();
  updatePowerSwitch();

  audioUpdate();

  if (fireLedOffAt != 0 &&
    (long)(millis() - fireLedOffAt) >= 0) {

  digitalWrite(FIRE_LED_PIN, LOW);
  fireLedOffAt = 0;
  }

  // Update barrel LED animation
  updateBarrelAnimation();

  if (newMode != currentMode) {
    currentMode = newMode;

    Serial.print("RADIAL MODE: ");
    Serial.println(modeNames[currentMode]);

    drawScreen();
  }

  if (buttonPressed(selectButton)) {

    if (currentMode == SPECIAL) {
      specialIndex++;

      if (specialIndex >= specialCount) {
        specialIndex = 0;
      }

      Serial.print("SPECIAL SELECTED: ");
      Serial.println(specialNames[specialIndex]);

      drawScreen();
    }
  }

  if (buttonPressed(fireButton)) {
    fireCurrentWeapon();
    drawScreen();
  }

  if (buttonPressed(reloadButton)) {
    reloadCurrentWeapon();
  }

  delay(5);
}
