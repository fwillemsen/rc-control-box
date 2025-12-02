/*---------------------------------------------------------------------------------
RC Control Box, add sound and functionality to your project
    Copyright (C) 2025 Frank Willemsen

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
---------------------------------------------------------------------------------*/

/*
ESP32-S3 N8/16
IDE -> Tools:
  USB CDC On Boot: Enabled
  For PSRAM, select OPI PSRAM
  For Flash size select 16Mb (128Mb)
  For Flash Mode select QIO 80

  Programmer: "Esptool" ->  Enable
*/
#include <Arduino.h>
#include <vector>
#include "typedef.h"
#include "filemanager.h"
#include "settings.h"
#include "pinmanager.h"
#include "channelmanager.h"
#include "exceptions.h"
#include "soundmanager.h"

#define PULSE_LOWER_BOUND 1000
#define PULSE_MAX_WIDTH 1000
#define PULSE_UPPER_BOUND PULSE_LOWER_BOUND + PULSE_MAX_WIDTH

#define MEM_HEAP_CAPS_LIMIT 10000
//#define NUM_ANIMATED_OUTPUT_PINS 4

int RC_CHANNEL_PINS[MAX_CHANNELS] = { RC_CHANNEL_1_PIN, RC_CHANNEL_2_PIN, RC_CHANNEL_3_PIN, RC_CHANNEL_4_PIN, RC_CHANNEL_5_PIN, RC_CHANNEL_6_PIN, RC_CHANNEL_7_PIN };
int RC_CHANNEL_IDS[MAX_CHANNELS] = { RC_CHANNEL_1_ID, RC_CHANNEL_2_ID, RC_CHANNEL_3_ID, RC_CHANNEL_4_ID, RC_CHANNEL_5_ID, RC_CHANNEL_6_ID, RC_CHANNEL_7_ID };

enum ControlBoxStatus {
  CBS_NONE,
  CBS_OK,
  CBS_ERROR,
};


static const char* _error = "{{1000, {0,0,0}}, {100, {20,0,0}}}";
static const char* _ok = "{{1000, {0,10,0}}}";
static const char* _busy = "{{1000, {90,20,0}}}";

static bool setupReady = false;
unsigned long rcChannelPulses[MAX_CHANNELS];

static int activeSoundNumber = -1;
static bool playActiveSound = false;

void setup() {
  Serial.begin(115200);
  delay(3000);

  try {
    DEBUG_PRINTLN("========= Setup start =========");

    DEBUG_PRINTLN("Configure extended memory");
    preparePSRAM();

    DEBUG_PRINTLN("Register status led");
    registerStatusLED();

    DEBUG_PRINTLN("Init file system (SD CARD)");
    FileManager::getInstance().setup();
    FileManager::getInstance().validateSDCardPresence();

    DEBUG_PRINTLN("Read settings");
    loadSettings();

    DEBUG_PRINTLN("Load sound files");
    loadSounds();

    DEBUG_PRINTLN("Register sequences");
    registerSequences();

    DEBUG_PRINTLN("Setup receiver channels");
    setupReceiverChannels();

    setupReady = true;
    setStatus(CBS_OK);
    DEBUG_PRINTLN("========= Setup end =========");
  } catch (CBException& ex) {
    DEBUG_PRINTLN(ex.getMessage().c_str());
    setStatus(CBS_ERROR);
  }
}

void preparePSRAM() {
  DEBUG_PRINTLN("Initialize PSRAM");
  heap_caps_malloc_extmem_enable(MEM_HEAP_CAPS_LIMIT);
  if (psramInit() != 0) {
    DEBUG_PRINTLN("PSRAM initialized");
  }
  logMemory();
}

void registerStatusLED() {
  CBPinManager::getInstance().registerColorSequence("error", _error);
  CBPinManager::getInstance().registerColorSequence("ok", _ok);

  CBPinManager::getInstance().addPin(LED_BUILTIN);
  CBPinManager::getInstance().getPin(LED_BUILTIN).switchOff();
}

void setStatus(ControlBoxStatus status) {
  switch (status) {
    case CBS_OK:
      CBPinManager::getInstance().setSequence(LED_BUILTIN, "ok");
      break;
    case CBS_ERROR:
      CBPinManager::getInstance().setSequence(LED_BUILTIN, "error");
      break;
    default:
      CBPinManager::getInstance().setSequence(LED_BUILTIN, "error");
      break;
  }
  DEBUG_PRINTLN("SET STATUS ON");
  CBPinManager::getInstance().getPin(LED_BUILTIN).switchOn();
}

void logMemory() {
  DEBUG_PRINT("Total heap: ");
  DEBUG_PRINTLN(ESP.getHeapSize());
  DEBUG_PRINT("Free heap: ");
  DEBUG_PRINTLN(ESP.getFreeHeap());
  DEBUG_PRINT("Total PSRAM: ");
  DEBUG_PRINTLN(ESP.getPsramSize());
  DEBUG_PRINT("Free PSRAM: ");
  DEBUG_PRINTLN(ESP.getFreePsram());
  DEBUG_PRINT("Used PSRAM: ");
  DEBUG_PRINTLN(ESP.getPsramSize() - ESP.getFreePsram());
}

void loadSettings() {
  std::vector<unsigned char> bin_data = FileManager::getInstance().readFile("/settings.ini");
  // Convert to char array instead of unsigned char
  std::vector<char> data(bin_data.begin(), bin_data.end());
  Settings::getInstance().load(data);
  Settings::getInstance().showInfo();
}

void loadSounds() {
  CBSoundManager::getInstance().setup();
  const std::vector<sound_setting_t> soundFiles = Settings::getInstance().getSounds();
  if (soundFiles.size() == 0)
    throw CBInvalidSettingsException("[Main::loadSounds] No sound files found");
  for (const sound_setting_t& soundCfg : soundFiles) {
    DEBUG_PRINT("Load sound file ");
    DEBUG_PRINTLN(soundCfg.fileName.c_str());
    std::vector<uint8_t> soundData = FileManager::getInstance().readFile("/" + soundCfg.fileName);
    CBSoundManager::getInstance().loadSound(soundCfg.key, soundData, soundCfg.loop);
  }
  DEBUG_PRINTLN("Sounds loaded");
}

void registerSequences() {
  const std::vector<sequence_setting_t> sequences = Settings::getInstance().getSequences();
  if (sequences.size() == 0)
    throw CBInvalidSettingsException("[Main::registerSequences] No sequences found");
  for (const sequence_setting_t& sequenceCfg : sequences) {
    DEBUG_PRINT("Register sequence: ");
    DEBUG_PRINTLN(sequenceCfg.key.c_str());
    if (sequenceCfg.type.compare("power") == 0) {
      CBPinManager::getInstance().registerMonoSequence(sequenceCfg.key, sequenceCfg.sequence);
    } else if (sequenceCfg.type.compare("rgb") == 0) {
      CBPinManager::getInstance().registerColorSequence(sequenceCfg.key, sequenceCfg.sequence);
    } else if (sequenceCfg.type.compare("glow") == 0) {
      DEBUG_PRINTLN("REGISTER GLOW");
      CBPinManager::getInstance().registerGlowSequence(sequenceCfg.key, sequenceCfg.sequence);
    }
  }
}

void setupReceiverChannels() {
  const std::vector<channel_function_setting_t> channelFunctions = Settings::getInstance().getRCChannelsFunctions();

  if (channelFunctions.size() == 0)
    throw CBInvalidSettingsException("[Main::setupReceiverChannels] No channel configurations found");

  for (const channel_function_setting_t& channelFunctionSetting : channelFunctions) {
    DEBUG_PRINT("Register channel function: ");
    DEBUG_PRINTLN(channelFunctionSetting.rcChannelIndex);

    CBChannel& channel = CBChannelManager::getInstance().getChannel(channelFunctionSetting.rcChannelIndex);

    switch (channelFunctionSetting.function) {
      case GLOW:
      case SWITCH_POWER:
        {

          CBChannelPinOutputFunction* function = channel.addPowerFunction();
          for (auto powerParm : channelFunctionSetting.parms) {
            DEBUG_PRINT("[setupReceiverChannels] Configure PIN ");
            DEBUG_PRINT(powerParm.pinNumber);
            DEBUG_PRINT(" for channel ");
            DEBUG_PRINT(channelFunctionSetting.rcChannelIndex);

            // Add the pin to the PIN manager..
            if (powerParm.pinNumber != -1) {
              CBPinManager::getInstance().addPin(powerParm.pinNumber);
            }
            // And register the pin as used by a rc channel
            int hSequence = -1;
            if (!powerParm.sequenceKeyName.empty()) {
              DEBUG_PRINT(" wit sequence ");
              DEBUG_PRINT(powerParm.sequenceKeyName.c_str());

              hSequence = CBPinManager::getInstance().findSequence(powerParm.sequenceKeyName);
            }
            function->addPin(powerParm.pinNumber, hSequence);
            DEBUG_PRINTLN("");
          }
        }
        break;
      case PLAY_SOUND:
      case SELECT_SOUND:
        {
          CBChannelSoundFunction* function = channel.addSoundFunction(channelFunctionSetting.function);
          for (auto soundParm : channelFunctionSetting.parms) {
            DEBUG_PRINT("Add SELECT_SOUND: ");
            DEBUG_PRINTLN(soundParm.soundKeyName.c_str());
            int index = -1;
            if (!soundParm.soundKeyName.empty()) {
              index = CBSoundManager::getInstance().find(soundParm.soundKeyName);
            }
            function->addSoundNumber(index);
          }
        }
        break;
      case VOLUME:
        {
          CBChannelFunction* function = channel.addVolumeFunction();
        }
        break;
      case THROTTLE:
        {
          CBChannelThrottleFunction* function = channel.addThrottleFunction();
          int index = -1;
          if (channelFunctionSetting.parms.size() != 1)
            throw CBInvalidSettingsException("[Main::setupReceiverChannels] Incorrect amount of parameters for throttle function");
          auto soundParm = channelFunctionSetting.parms[0];
          if (!soundParm.soundKeyName.empty()) {
            index = CBSoundManager::getInstance().find(soundParm.soundKeyName);
          }

          if (index == -1)
            throw CBInvalidSettingsException("[Main::setupReceiverChannels] Sound for throttle function not found");
          function->setSoundNumber(index);
        }
    }
  }

  // Assign the channels to the configured receiver PIN
  for (int i = 0; i < MAX_CHANNELS; i++) {
    if (CBChannelManager::getInstance().getChannel(i).isConfigured()) {
      CBChannelManager::getInstance().assignChannelToPin(RC_CHANNEL_IDS[i], RC_CHANNEL_PINS[i]);
    }
  }
}


int getArrayIndexForPulse(int pulseDuration, int arraySize) {
  int position = (pulseDuration - PULSE_LOWER_BOUND) / (PULSE_MAX_WIDTH / arraySize);
  if (position < 0)
    return 0;
  if (position >= arraySize)
    return arraySize - 1;
  return position;
}

bool checkAndUpdateChannelFunctionState(CBChannelFunction* channelFunction, int pulseDuration, int sensivity) {
  // Check state change. Only act on change of the input
  int delta = channelFunction->getSavedState() - pulseDuration;

  // Allow some fluctuation
  if (delta > -sensivity && delta < sensivity)
    return false;  // State has not (sufficiently) changed

  channelFunction->setSavedState(pulseDuration);

  return true;  // We have a new state and should handle it
}

void handlePinControlChannel(CBChannelPinOutputFunction* channelFunction, int pulseDuration) {
  if (!checkAndUpdateChannelFunctionState(channelFunction, pulseDuration, 50))
    return;  // Nothing to do

  // We are going to distribute the number of pins evenly over the number of switch positions
  // or turn knop position. If the amount of configured pins exceed the amount of switch positions
  // the behavior is undefined
  int numPinVariations = channelFunction->getPins().size();

  if (numPinVariations < 2) {
    DEBUG_PRINTLN(channelFunction->getFunction());
    DEBUG_PRINTLN(numPinVariations);
    //return;
    throw CBInvalidSettingsException("[HandlePinControlChannel] Expected at least 2 PIN configurations [OFF],[pin]");
  }

  // Calculate position as nr mapped to number of pins (0 - n-1)
  int position = getArrayIndexForPulse(pulseDuration, numPinVariations);
  pin_config_t positionPinCfg = channelFunction->getPins()[position];

  DEBUG_PRINT("Switch Position is: ");
  DEBUG_PRINTLN(position);
  DEBUG_PRINT("Configured pin on Switch Position: ");
  DEBUG_PRINTLN(positionPinCfg.hPin);

  if (positionPinCfg.hPin != -1) {
    DEBUG_PRINT("Switch on ");
    DEBUG_PRINTLN(positionPinCfg.hPin);
    CBPinManager::getInstance().getPin(positionPinCfg.hPin).switchOn();
    if (positionPinCfg.hSequence != -1) {
      DEBUG_PRINT("Activate sequence ");
      DEBUG_PRINTLN(positionPinCfg.hSequence);
      CBPinManager::getInstance().getPin(positionPinCfg.hPin).setSequence(CBPinManager::getInstance().getSequence(positionPinCfg.hSequence));
    }
  }

  for (auto pinCfg : channelFunction->getPins()) {
    if (pinCfg.hPin == -1)  // PIN -1 could never be ON
      continue;

    if (pinCfg.hPin == positionPinCfg.hPin)
      continue;  // We already handled this pin

    // Not the target pin and not same pin as target pin
    // Switch it off
    if (CBPinManager::getInstance().getPin(pinCfg.hPin).isOn()) {
      DEBUG_PRINT("Switch off ");
      DEBUG_PRINTLN(pinCfg.hPin);
      CBPinManager::getInstance().getPin(pinCfg.hPin).switchOff();
    }
  }
}

void handlePlayActiveSound(int targetSound, int pulseDuration) {
  if (pulseDuration < 1500) {
    // Switch on upper position. Switch off
    if (activeSoundNumber != -1 && CBSoundManager::getInstance().isPlaying(activeSoundNumber)) {
      CBSoundManager::getInstance().stop(activeSoundNumber);
    }
    if (targetSound != -1 && CBSoundManager::getInstance().isPlaying(targetSound)) {
      CBSoundManager::getInstance().stop(targetSound);
    }
  } else {
    if (activeSoundNumber != -1 && targetSound != activeSoundNumber && CBSoundManager::getInstance().isPlaying(activeSoundNumber)) {
      DEBUG_PRINTLN("Stop active sound");
      CBSoundManager::getInstance().stop(activeSoundNumber);
    }
    // Switch on upper position. Switch on
    if (targetSound != -1 && !CBSoundManager::getInstance().isPlaying(targetSound)) {
      CBSoundManager::getInstance().play(targetSound);
    }
  }
}

void handlePlaySoundChannel(CBChannelSoundFunction* channelFunction, int pulseDuration) {
  if (!checkAndUpdateChannelFunctionState(channelFunction, pulseDuration, 50))
    return;  // Nothing to do

  if (CBSoundManager::getInstance().numSounds() == 0)
    return;

  // Retrieve the configured sounds for the channel
  int numChannelSounds = channelFunction->getSounds().size();
  if (numChannelSounds == 0) {
    playActiveSound = pulseDuration > 1500;
    handlePlayActiveSound(activeSoundNumber, pulseDuration);
  } else {
    // play configured sound
    Serial.println("HandlePlaySoundChannel:Play specific sound");
    int position = getArrayIndexForPulse(pulseDuration, numChannelSounds);
    int hSelectedSound = channelFunction->getSoundHandle(position);
    CBSoundManager::getInstance().play(hSelectedSound);

    for (auto hSound : channelFunction->getSounds()) {
      if (hSound == -1)  // -1 is nothing plays
        continue;

      if (hSound == hSelectedSound)
        continue;  // We already handled this sound

      DEBUG_PRINT("Handle Stop Sound ");
      DEBUG_PRINTLN(hSound);

      // Not the target sound so stop if playing
      // Switch it off
      if (CBSoundManager::getInstance().isPlaying(hSound)) {
        DEBUG_PRINT("Stop Sound ");
        DEBUG_PRINTLN(hSound);
        CBSoundManager::getInstance().stop(hSound);
      }
    }
  }
}


void handleSelectSoundChannel(CBChannelSoundFunction* channelFunction, int pulseDuration) {
  if (!checkAndUpdateChannelFunctionState(channelFunction, pulseDuration, 50))
    return;  // Nothing to do

  int numSounds = CBSoundManager::getInstance().numSounds();

  if (numSounds == 0)
    return;

  int selected_nr = (pulseDuration - PULSE_LOWER_BOUND) / (PULSE_LOWER_BOUND / numSounds);

  if (selected_nr >= numSounds)
    selected_nr = numSounds - 1;

  DEBUG_PRINT("[Main::handleSelectSoundChannel] Changed to sound number ");
  DEBUG_PRINTLN(selected_nr);
  // Play the sound
  handlePlayActiveSound(selected_nr, playActiveSound ? PULSE_UPPER_BOUND : PULSE_LOWER_BOUND);
  activeSoundNumber = selected_nr;
}

void handleVolumeChannel(CBChannelFunction* channelFunction, int pulseDuration) {
  if (!checkAndUpdateChannelFunctionState(channelFunction, pulseDuration, 5))
    return;  // Nothing to do

  // 0-100
  int volume_percentage = (pulseDuration - PULSE_LOWER_BOUND) / 10;
  CBSoundManager::getInstance().setVolume(volume_percentage);
}

void handleThrottleChannel(CBChannelThrottleFunction* channelFunction, int pulseDuration) {
  if (!checkAndUpdateChannelFunctionState(channelFunction, pulseDuration, 5))
    return;  // Nothing to do

 if (!CBSoundManager::getInstance().isPlaying(channelFunction->getSoundHandle())) {
        CBSoundManager::getInstance().play(channelFunction->getSoundHandle());
      }

  // get percentage
  int throttle_percentage = (pulseDuration - PULSE_LOWER_BOUND) / 10;
  // Map between 0 to 2.0
  float stepValue = throttle_percentage / 50.0;
  CBSoundManager::getInstance().setStepSize(channelFunction->getSoundHandle(), stepValue);
}

void handleChannelFunction(CBChannelFunction* rcChannelInfo, int pulseDuration) {
  switch (rcChannelInfo->getFunction()) {
    case GLOW:
    case SWITCH_POWER:
      handlePinControlChannel((CBChannelPinOutputFunction*)rcChannelInfo, pulseDuration);
      break;
    case VOLUME:
      handleVolumeChannel(rcChannelInfo, pulseDuration);
      break;
    case PLAY_SOUND:
      handlePlaySoundChannel((CBChannelSoundFunction*)rcChannelInfo, pulseDuration);
      break;
    case SELECT_SOUND:
      handleSelectSoundChannel((CBChannelSoundFunction*)rcChannelInfo, pulseDuration);
      break;
    case THROTTLE:
      handleThrottleChannel((CBChannelThrottleFunction*)rcChannelInfo, pulseDuration);
      break;
  }
}

int getPulseDuration(int channel_id) {
  int pulseDuration = CBChannelManager::getInstance().getChannel(channel_id).getPulseIn();

  // Ignore invalid pulses (pulse needs to be between 1000 and 2000)
  if (pulseDuration < PULSE_LOWER_BOUND - 100 || pulseDuration > PULSE_UPPER_BOUND + 100)
    return NO_PULSE;

  if (pulseDuration > PULSE_UPPER_BOUND)
    pulseDuration = PULSE_UPPER_BOUND;
  if (pulseDuration < PULSE_LOWER_BOUND)
    pulseDuration = PULSE_LOWER_BOUND;

  return pulseDuration;
}


void loop() {
  try {
    CBPinManager::getInstance().think();

    if (!setupReady)
      return;

    // Collect pulses
    for (int i = 0; i < MAX_CHANNELS; i++) {
      rcChannelPulses[i] = getPulseDuration(i);
    }

    CBSoundManager::getInstance().think();

    // Now for every function connected to a channel (1 or more) handle the pulse
    for (int i = 0; i < MAX_CHANNELS; i++) {
      CBChannel& channel = CBChannelManager::getInstance().getChannel(i);
      if (!channel.isConfigured())
        continue;

      int pulseDuration = rcChannelPulses[i];
      if (pulseDuration == NO_PULSE)
        continue;

      for (auto* channelFunction : channel.getFunctions()) {
        handleChannelFunction(channelFunction, pulseDuration);
      }
    }
  } catch (CBException& ex) {
    DEBUG_PRINTLN(ex.getMessage().c_str());
    setStatus(CBS_ERROR);
    setupReady = false;
  } catch (...) {
    DEBUG_PRINTLN("Unknown Error");
    setupReady = false;
  }
}
