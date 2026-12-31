#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <Preferences.h>
#include <memory>
#include <vector>
#include <Button.h>
#include <Command.h>
#include <IdleCommand.h>
#include <Renderer.h>
#include <TimerCommand.h>
#include <ChilModeCommand.h>
#include <Actions.h>
#include <HomeAssistant.h>

const uint8_t brightnessLevels[] = { 32, 64, 128, 196, 255 };
uint8_t currentBrightness = 196;
uint8_t autoOffMinutes = 10;
uint32_t lightColor = CRGB::Orange; // used by "Nur Licht"

const unsigned long WARNING_MS = 30 * 1000UL; // dimmed before switching off automatically
const unsigned long FADE_MS = 800;            // from dark to full brightness
const unsigned long MENU_MS = 5000;           // menu stays open during a timer
const unsigned long FRAME_MS = 125;           // display animation
const unsigned long SAVE_DELAY_MS = 5000;     // spares the flash while a slider is moved

unsigned long lastActivity = 0;
bool isOn = false;
int activeEntry = 0;
float fadeLevel = 0; // brightness that is currently shown
bool isFading = false;

bool timerShown = false; // the display shows the timer instead of the menu
bool menuOpen = false;   // the menu was opened by a button during a timer
unsigned long menuUsedAt = 0;

Preferences preferences;
bool settingsChanged = false;
unsigned long settingsChangedAt = 0;

std::unique_ptr<Command> currentCommand;
std::unique_ptr<Command> nextCommand;

// The switch itself happens in loop(), because a finishing command calls this
// and must not be deleted while it is still running.
void switchTo(Command *command) {
  nextCommand.reset(command);
}

void setIdleCommand() {
  activeEntry = 0;
  switchTo(new IdleCommand(CRGB(lightColor)));
}

std::vector<MenuEntry> entries {
  MenuEntry("nur_licht", "Nur Licht", [] { setIdleCommand(); }),
  MenuEntry("zaehneputzen", "Zähneputzen", [] { switchTo(new TimerCommand(&setIdleCommand, 60 * 3, CRGB::Green, CRGB::Red)); }, TimerAnimation::Toothbrush),
  MenuEntry("chilly_modus", "Chilly-Modus", [] { switchTo(new ChilModeCommand()); }),
  MenuEntry("timer_5min", "Timer 5min", [] { switchTo(new TimerCommand(&setIdleCommand, 60 * 5, CRGB::Green, CRGB::Red)); }),
  MenuEntry("timer_10min", "Timer 10min", [] { switchTo(new TimerCommand(&setIdleCommand, 60 * 10, CRGB::Green, CRGB::Red)); }),
  MenuEntry("timer_15min", "Timer 15min", [] { switchTo(new TimerCommand(&setIdleCommand, 60 * 15, CRGB::Green, CRGB::Red)); })
};
Renderer renderer(new U8G2_SSD1306_128X64_NONAME_F_HW_I2C(U8G2_R0, U8X8_PIN_NONE), entries);

ActionQueue actions;
HomeAssistant homeAssistant(actions, entries);

void markSettingsChanged() {
  settingsChanged = true;
  settingsChangedAt = millis();
}

void saveSettings() {
  if (!settingsChanged || millis() - settingsChangedAt < SAVE_DELAY_MS)
    return;

  settingsChanged = false;
  preferences.putUChar("brightness", currentBrightness);
  preferences.putUChar("autoOff", autoOffMinutes);
  preferences.putUInt("color", lightColor);
}

bool isWarning() {
  return isOn && millis() - lastActivity >= autoOffMinutes * 60000UL - WARNING_MS;
}

// Moves the shown brightness smoothly towards its target
void updateFade() {
  static unsigned long lastUpdate = 0;
  auto step = 255.0f * (millis() - lastUpdate) / FADE_MS;
  lastUpdate = millis();

  float target = 0;
  if (isOn)
    target = isWarning() ? max(currentBrightness * 0.3f, 1.0f) : currentBrightness;

  if (fadeLevel < target)
    fadeLevel = min(fadeLevel + step, target);
  else
    fadeLevel = max(fadeLevel - step, target);

  isFading = fadeLevel != target;

  uint8_t level = fadeLevel;
  if (level != FastLED.getBrightness()) {
    FastLED.setBrightness(level);
    FastLED.show();
  }

  if (!isOn && level == 0 && currentCommand) {
    currentCommand.reset();
    FastLED.clear();
    FastLED.show();
  }
}

// Shows the timer while one is running, otherwise the menu
void updateDisplay() {
  static unsigned long lastFrame = 0;
  static unsigned int frame = 0;

  if (!isOn) {
    timerShown = false;
    return;
  }

  if (menuOpen && millis() - menuUsedAt >= MENU_MS)
    menuOpen = false;

  int total = currentCommand->TotalSeconds();
  if (total == 0 || menuOpen) {
    if (timerShown) {
      timerShown = false;
      renderer.render();
    }
    return;
  }

  // Sending a frame takes ~25ms, so do not disturb the fading of the LEDs
  if (timerShown && (isFading || millis() - lastFrame < FRAME_MS))
    return;

  timerShown = true;
  lastFrame = millis();
  renderer.renderTimer(activeEntry, currentCommand->RemainingSeconds(), total, frame++);
}

void setBrightness(uint8_t value) {
  currentBrightness = value;
  markSettingsChanged();

  Serial.printf("Brightness set to %d\n", value);
}

// Next higher level, also when Home Assistant has set a value in between
void cycleBrightness() {
  for (auto level : brightnessLevels) {
    if (level > currentBrightness) {
      setBrightness(level);
      return;
    }
  }

  setBrightness(brightnessLevels[0]);
}

void turnOff() {
  isOn = false; // updateFade() fades out and drops the command
  nextCommand.reset();
  renderer.setPower(false);

  Serial.println("Off");
}

void turnOn(int entryIndex = 0) {
  isOn = true;
  menuOpen = false;
  activeEntry = entryIndex;

  renderer.setPower(true);
  renderer.selectEntry(entryIndex);

  Serial.println("On");
}

void onRedSinglePress(void *button_handle, void *usr_data) {
  actions.push(ActionType::SelectEntry);
}

void onRedLongPress(void *button_handle, void *usr_data) {
  actions.push(ActionType::TogglePower);
}

// Gestures without a function of their own, they only switch the mirror on
void onWakePress(void *button_handle, void *usr_data) {
  actions.push(ActionType::Wake);
}

void onBlackSinglePress(void *button_handle, void *usr_data) {
  actions.push(ActionType::NextEntry);
}

void onBlackDoublePress(void *button_handle, void *usr_data) {
  actions.push(ActionType::CycleBrightness);
}

bool isButtonAction(ActionType type) {
  return type == ActionType::NextEntry || type == ActionType::SelectEntry ||
         type == ActionType::CycleBrightness || type == ActionType::TogglePower ||
         type == ActionType::Wake;
}

void handleAction(const Action &action) {
  bool wasWarning = isWarning();
  lastActivity = millis();

  // While off, any button press only switches the mirror on
  if (!isOn && isButtonAction(action.type)) {
    turnOn();
    return;
  }

  // During the warning, a button press only extends the time (long red still switches off)
  if (wasWarning && isButtonAction(action.type) && action.type != ActionType::TogglePower)
    return;

  // The menu is hidden during a timer, so the first press only opens it
  if (action.type == ActionType::NextEntry || action.type == ActionType::SelectEntry) {
    menuUsedAt = millis();

    if (timerShown && !menuOpen) {
      menuOpen = true;
      return;
    }
  }

  switch (action.type) {
    case ActionType::NextEntry:
      renderer.nextEntry();
      break;
    case ActionType::SelectEntry:
      menuOpen = false;
      activeEntry = renderer.getSelected();
      renderer.select();
      break;
    case ActionType::CycleBrightness:
      cycleBrightness();
      break;
    case ActionType::TogglePower:
    case ActionType::TurnOff:
      turnOff();
      break;
    case ActionType::Wake:
      break;
    case ActionType::TurnOn:
      // Home Assistant also sends this with every brightness change
      if (!isOn)
        turnOn();
      break;
    case ActionType::SetBrightness:
      setBrightness(action.value);
      break;
    case ActionType::SetAutoOff:
      autoOffMinutes = action.value;
      markSettingsChanged();
      break;
    case ActionType::SetColor:
      lightColor = action.value;
      markSettingsChanged();

      // Other modes keep running, the color is used the next time
      if (isOn && activeEntry == 0)
        setIdleCommand();
      break;
    case ActionType::RunEntry:
      turnOn(action.value);
      break;
  }
}

void reportState() {
  homeAssistant.reportPower(isOn);
  homeAssistant.reportBrightness(currentBrightness);
  homeAssistant.reportColor(lightColor);
  homeAssistant.reportMode(isOn ? activeEntry : -1);
  homeAssistant.reportRemaining(isOn && currentCommand ? currentCommand->RemainingSeconds() : 0);
  homeAssistant.reportAutoOff(autoOffMinutes);
}

void setup() {
  Serial.begin(9600);

  actions.setup();

  Button *redButton = new Button(GPIO_NUM_4, false);
  redButton->attachSingleClickEventCb(&onRedSinglePress, NULL);
  redButton->attachDoubleClickEventCb(&onWakePress, NULL);
  redButton->attachLongPressStartEventCb(&onRedLongPress, NULL);

  Button *blackButton = new Button(GPIO_NUM_15, false);
  blackButton->attachSingleClickEventCb(&onBlackSinglePress, NULL);
  blackButton->attachDoubleClickEventCb(&onBlackDoublePress, NULL);
  blackButton->attachLongPressStartEventCb(&onWakePress, NULL);
  
  renderer.setup();

  FastLED.addLeds<WS2815, DATA_PIN, RGB>(leds, NUM_LEDS);
  FastLED.setDither(DISABLE_DITHER); // would flicker, as frames are only sent on changes
  FastLED.setBrightness(0);
  FastLED.clear();
  FastLED.show();
  renderer.setPower(false); // stay off after a power outage

  preferences.begin("mirror");
  currentBrightness = preferences.getUChar("brightness", currentBrightness);
  autoOffMinutes = preferences.getUChar("autoOff", autoOffMinutes);
  lightColor = preferences.getUInt("color", lightColor);
  reportState();

  homeAssistant.setup();
}

void loop() {
  Action action;
  while (actions.pop(action))
    handleAction(action);

  if (isOn) {
    if (nextCommand) {
      currentCommand = std::move(nextCommand);
      currentCommand->OnInit();
    }

    // A running timer counts as activity, the countdown starts when it is done
    if (currentCommand->KeepsAwake())
      lastActivity = millis();

    currentCommand->Execute();

    if (millis() - lastActivity >= autoOffMinutes * 60000UL)
      turnOff();
  }

  updateFade();
  updateDisplay();
  reportState();
  saveSettings();

  delay(5); // lets the CPU idle
}
