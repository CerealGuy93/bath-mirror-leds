#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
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

const unsigned long AUTO_OFF_MS = 10 * 60 * 1000UL;
unsigned long lastActivity = 0;
bool isOn = false;

Command* currentCommand = NULL;

void setIdleCommand() {
  currentCommand = new IdleCommand();
  currentCommand->OnInit();
}

std::vector<MenuEntry> entries { 
  MenuEntry("nur_licht", "Nur Licht", [] {
    currentCommand = new IdleCommand();
    currentCommand->OnInit();
  }),
  MenuEntry("zaehneputzen", "Zähneputzen", [] {
    currentCommand = new TimerCommand(&setIdleCommand, 60 * 3, CRGB::Green, CRGB::Red);
    currentCommand->OnInit();
  }),
  MenuEntry("chilly_modus", "Chilly-Modus", [] {
    currentCommand = new ChilModeCommand();
    currentCommand->OnInit();
  }),
  MenuEntry("timer_5min", "Timer 5min", [] {
    currentCommand = new TimerCommand(&setIdleCommand, 60 * 5, CRGB::Green, CRGB::Red);
    currentCommand->OnInit();
  }),
  MenuEntry("timer_10min", "Timer 10min", [] {
    currentCommand = new TimerCommand(&setIdleCommand, 60 * 10, CRGB::Green, CRGB::Red);
    currentCommand->OnInit();
  }),
  MenuEntry("timer_15min", "Timer 15min", [] {
    currentCommand = new TimerCommand(&setIdleCommand, 60 * 15, CRGB::Green, CRGB::Red);
    currentCommand->OnInit();
  })
};
Renderer renderer(new U8G2_SSD1306_128X64_NONAME_F_HW_I2C(U8G2_R0, U8X8_PIN_NONE), entries);

ActionQueue actions;
HomeAssistant homeAssistant(actions, entries);

void setBrightness(uint8_t value) {
  currentBrightness = value;
  FastLED.setBrightness(value);
  FastLED.show();

  Serial.printf("Brightness set to %d\n", value);
  homeAssistant.reportBrightness(value);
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
  isOn = false;
  currentCommand = NULL; // also aborts a running timer

  FastLED.clear();
  FastLED.show();
  renderer.setPower(false);

  Serial.println("Off");
  homeAssistant.reportPower(false);
}

void turnOn(int entryIndex = 0) {
  isOn = true;

  renderer.setPower(true);
  renderer.selectEntry(entryIndex);

  Serial.println("On");
  homeAssistant.reportPower(true);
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
  lastActivity = millis();

  // While off, any button press only switches the mirror on
  if (!isOn && isButtonAction(action.type)) {
    turnOn();
    return;
  }

  switch (action.type) {
    case ActionType::NextEntry:
      renderer.nextEntry();
      break;
    case ActionType::SelectEntry:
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
    case ActionType::RunEntry:
      turnOn(action.value);
      break;
  }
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
  setBrightness(currentBrightness);
  turnOff(); // stay off after a power outage

  homeAssistant.setup();
}

void loop() {
  Action action;
  while (actions.pop(action))
    handleAction(action);

  if (!isOn)
    return;

  // A running timer counts as activity, the countdown starts when it is done
  if (currentCommand->KeepsAwake())
    lastActivity = millis();

  currentCommand->Execute();

  if (millis() - lastActivity >= AUTO_OFF_MS)
    turnOff();
}
