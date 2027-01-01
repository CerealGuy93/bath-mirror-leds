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
#include <BrushCommand.h>
#include <ChilModeCommand.h>
#include <RainbowCommand.h>
#include <OceanCommand.h>
#include <StarsCommand.h>
#include <Clock.h>
#include <Actions.h>
#include <OtaUpdate.h>
#include <HomeAssistant.h>

const uint8_t brightnessLevels[] = { 32, 64, 128, 196, 255 };
uint8_t currentBrightness = 196;
uint8_t autoOffMinutes = 10;
uint32_t lightColor = CRGB::Orange; // used by "Nur Licht"

const unsigned long WARNING_MS = 30 * 1000UL; // dimmed before switching off automatically
const unsigned long FADE_MS = 800;            // from dark to full brightness
const unsigned long MENU_MS = 10000;          // then the display returns to the running mode
const unsigned long FRAME_MS = 125;           // display animation
const unsigned long CLOCK_FRAME_MS = 500;     // blinking colon
const unsigned long RELAY_SETTLE_MS = 150;    // until the LED strip is powered and accepts data
const unsigned long SAVE_DELAY_MS = 5000;     // spares the flash while a slider is moved

unsigned long lastActivity = 0;
bool isOn = false;
int activeEntry = 0;
float fadeLevel = 0; // brightness that is currently shown
bool isFading = false;

bool relayOn = false;
unsigned long relaySwitchedAt = 0;

enum class View { Menu, Brushing, Clock };
View shownView = View::Menu;
bool menuOpen = false; // the menu is being used, it may show another mode than the running one
unsigned long menuUsedAt = 0;

enum class UpdateState { None, Running, Failed };
UpdateState updateState = UpdateState::None;
unsigned long updateFailedAt = 0;
const unsigned long UPDATE_FAILED_MS = 5000; // how long the error is shown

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
  MenuEntry("nur_licht", "Nur Licht", [] { setIdleCommand(); }, Icon::Light),
  MenuEntry("zaehneputzen", "Zähneputzen", [] { switchTo(new BrushCommand(&setIdleCommand)); }, Icon::Toothbrush),
  MenuEntry("chilly_modus", "Chilly-Modus", [] { switchTo(new ChilModeCommand()); }, Icon::Sunglasses),
  MenuEntry("regenbogen", "Regenbogen", [] { switchTo(new RainbowCommand()); }, Icon::Rainbow),
  MenuEntry("unterwasser", "Unterwasser", [] { switchTo(new OceanCommand()); }, Icon::Fish),
  MenuEntry("sternenhimmel", "Sternenhimmel", [] { switchTo(new StarsCommand()); }, Icon::Night)
};
Renderer renderer(new U8G2_SSD1306_128X64_NONAME_F_HW_I2C(U8G2_R0, U8X8_PIN_NONE), entries);

ActionQueue actions;
OtaUpdate ota(actions);
HomeAssistant homeAssistant(actions, entries, ota);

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

void setRelay(bool on) {
  if (on == relayOn)
    return;

  relayOn = on;
  relaySwitchedAt = millis();
  digitalWrite(RELAY_PIN, on ? HIGH : LOW);
}

// No data may be sent to the strip while it has no power
bool ledsReady() {
  return relayOn && millis() - relaySwitchedAt >= RELAY_SETTLE_MS;
}

bool isWarning() {
  return isOn && millis() - lastActivity >= autoOffMinutes * 60000UL - WARNING_MS;
}

// Moves the shown brightness smoothly towards its target
void updateFade() {
  static unsigned long lastUpdate = 0;
  auto step = 255.0f * (millis() - lastUpdate) / FADE_MS;
  lastUpdate = millis();

  if (isOn && !ledsReady())
    return;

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

  if (!isOn && level == 0 && relayOn) {
    currentCommand.reset();
    FastLED.clear();
    FastLED.show();
    setRelay(false);
  }
}

// Returns true while the display belongs to the firmware update
bool updateUpdateScreen() {
  static int shownPercent = -1;

  if (updateState == UpdateState::Running) {
    int percent = ota.getProgress();
    if (percent != shownPercent) {
      shownPercent = percent;
      renderer.renderUpdate(percent);
    }
    return true;
  }

  shownPercent = -1;
  if (updateState == UpdateState::Failed && millis() - updateFailedAt >= UPDATE_FAILED_MS) {
    updateState = UpdateState::None;
    renderer.setPower(false);
  }

  return updateState == UpdateState::Failed;
}

// Shows the menu page of the running mode, or the brushing guide or clock instead
void updateDisplay() {
  static unsigned long lastFrame = 0;
  static unsigned int frame = 0;
  static int shownEntry = -1;

  if (updateUpdateScreen())
    return;

  if (!isOn) {
    shownView = View::Menu;
    return;
  }

  if (!currentCommand) // still waiting for the relay
    return;

  if (menuOpen && millis() - menuUsedAt >= MENU_MS)
    menuOpen = false;

  if (!menuOpen)
    renderer.showEntry(activeEntry);

  int hour, minute;
  View view = View::Menu;
  if (!menuOpen) {
    if (currentCommand->TotalSeconds() > 0)
      view = View::Brushing;
    else if (activeEntry == 0 && Clock::read(hour, minute))
      view = View::Clock;
  }

  bool changed = view != shownView || (view == View::Menu && renderer.getSelected() != shownEntry);

  // Sending a frame takes ~25ms, so do not disturb the fading of the LEDs
  if (!changed && (isFading || millis() - lastFrame < (view == View::Clock ? CLOCK_FRAME_MS : FRAME_MS)))
    return;

  shownView = view;
  shownEntry = renderer.getSelected();
  lastFrame = millis();
  frame++;

  switch (view) {
    case View::Brushing:
      renderer.renderBrushing(currentCommand->RemainingSeconds(), currentCommand->TotalSeconds(), frame);
      break;
    case View::Clock:
      renderer.renderClock(hour, minute, frame % 2 == 0);
      break;
    case View::Menu:
      renderer.render(activeEntry, frame);
      break;
  }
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
  isOn = false; // updateFade() fades out, drops the command and switches the relay off
  nextCommand.reset();
  renderer.setPower(false);

  Serial.println("Off");
}

void turnOn(int entryIndex = 0) {
  isOn = true;
  updateState = UpdateState::None;
  setRelay(true);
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
  // The mirror restarts after an update, so nothing else may happen until then
  if (updateState == UpdateState::Running && action.type != ActionType::UpdateFailed)
    return;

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

  // The menu is hidden while brushing, so the first press only opens it
  if (action.type == ActionType::NextEntry || action.type == ActionType::SelectEntry) {
    menuUsedAt = millis();

    if (shownView == View::Brushing && !menuOpen) {
      menuOpen = true;
      return;
    }
  }

  switch (action.type) {
    case ActionType::NextEntry:
      menuOpen = true;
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
    case ActionType::UpdateStarted:
      turnOff();
      updateState = UpdateState::Running;
      renderer.setPower(true);
      break;
    case ActionType::UpdateFailed:
      if (updateState != UpdateState::Running) // e.g. wrong password
        break;
      updateState = UpdateState::Failed;
      updateFailedAt = millis();
      renderer.renderUpdate(-1);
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
  digitalWrite(RELAY_PIN, LOW);
  pinMode(RELAY_PIN, OUTPUT);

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

  if (isOn && ledsReady()) {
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
