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
#include <Arduino.h>
#include "channelmanager.h"
#include "exceptions.h"

typedef struct {
  unsigned long pulseInTimeBegin;
  unsigned long pulseInTimeEnd;
  bool newPulseDurationAvailable;
} pulse_time_info_t;

static volatile pulse_time_info_t timings[MAX_CHANNELS];
static int pins[MAX_CHANNELS];

CBChannelManager CBChannelManager::g_instance;


CBChannelFunction::CBChannelFunction(CB_CHANNEL_FUNCTION function) {
  m_function = function;
  m_savedState = -1;
}


CBChannelSoundFunction* CBChannel::addSoundFunction(CB_CHANNEL_FUNCTION functionType) {
  CBChannelSoundFunction* soundFunction = new CBChannelSoundFunction(functionType);
  m_functions.push_back(soundFunction);
  return soundFunction;
}

CBChannelPinOutputFunction* CBChannel::addPowerFunction() {
  CBChannelPinOutputFunction* powerFunction = new CBChannelPinOutputFunction();
  m_functions.push_back(powerFunction);
  return powerFunction;
}


CBChannelFunction* CBChannel::addVolumeFunction() {
  CBChannelFunction* volumeFunction = new CBChannelFunction(VOLUME);
  m_functions.push_back(volumeFunction);
  return volumeFunction;
}

CBChannelThrottleFunction* CBChannel::addThrottleFunction() {
  CBChannelThrottleFunction* throttleFunction = new CBChannelThrottleFunction();
  m_functions.push_back(throttleFunction);
  return throttleFunction;
}

int CBChannel::getPulseIn() const {
  if (m_functions.size() == 0)
    return NO_PULSE;
  if (!timings[m_channelId].newPulseDurationAvailable)
    return NO_PULSE;
  timings[m_channelId].newPulseDurationAvailable = false;
  return timings[m_channelId].pulseInTimeEnd - timings[m_channelId].pulseInTimeBegin;
}

CBChannelManager& CBChannelManager::getInstance() {
  return g_instance;
}

CBChannelManager::CBChannelManager() {
  for (int i = 0; i < MAX_CHANNELS; i++) {
    timings[i].newPulseDurationAvailable = false;
    m_channels[i].setChannelNr(i);
  }
}

CBChannel& CBChannelManager::getChannel(int index) {
  if (index < 0 || index >= MAX_CHANNELS) {
    throw CBInvalidInputException("[CBChannelManager::getChannel] Channel index out of range");
  }
  return m_channels[index];
}

void pinInterrupt1() {
  if (digitalRead(pins[0]) == HIGH) {
    // start measuring
    timings[0].pulseInTimeBegin = micros();
  } else {
    // stop measuring
    timings[0].pulseInTimeEnd = micros();
    timings[0].newPulseDurationAvailable = true;
  }
}


void pinInterrupt2() {
  if (digitalRead(pins[1]) == HIGH) {
    // start measuring
    timings[1].pulseInTimeBegin = micros();
  } else {
    // stop measuring
    timings[1].pulseInTimeEnd = micros();
    timings[1].newPulseDurationAvailable = true;
  }
}


void pinInterrupt3() {
  if (digitalRead(pins[2]) == HIGH) {
    // start measuring
    timings[2].pulseInTimeBegin = micros();
  } else {
    // stop measuring
    timings[2].pulseInTimeEnd = micros();
    timings[2].newPulseDurationAvailable = true;
  }
}


void pinInterrupt4() {
  if (digitalRead(pins[3]) == HIGH) {
    // start measuring
    timings[3].pulseInTimeBegin = micros();
  } else {
    // stop measuring
    timings[3].pulseInTimeEnd = micros();
    timings[3].newPulseDurationAvailable = true;
  }
}


void pinInterrupt5() {
  if (digitalRead(pins[4]) == HIGH) {
    // start measuring
    timings[4].pulseInTimeBegin = micros();
  } else {
    // stop measuring
    timings[4].pulseInTimeEnd = micros();
    timings[4].newPulseDurationAvailable = true;
  }
}


void pinInterrupt6() {
  if (digitalRead(pins[5]) == HIGH) {
    // start measuring
    timings[5].pulseInTimeBegin = micros();
  } else {
    // stop measuring
    timings[5].pulseInTimeEnd = micros();
    timings[5].newPulseDurationAvailable = true;
  }
}


void pinInterrupt7() {
  if (digitalRead(pins[6]) == HIGH) {
    // start measuring
    timings[6].pulseInTimeBegin = micros();
  } else {
    // stop measuring
    timings[6].pulseInTimeEnd = micros();
    timings[6].newPulseDurationAvailable = true;
  }
}

void CBChannelManager::assignChannelToPin(int channel_id, int pin) {
  if (channel_id < 0 || channel_id >= MAX_CHANNELS) {
    return;
  }
  pins[channel_id] = pin;

  pinMode(pins[channel_id], INPUT);

  switch (channel_id) {
    case 0:
      Serial.print("Attach channel ID 0 interrupt to PIN: ");
      Serial.println(pins[channel_id]);
      attachInterrupt(digitalPinToInterrupt(pins[channel_id]),
                      pinInterrupt1,
                      CHANGE);
      break;
    case 1:
      attachInterrupt(digitalPinToInterrupt(pins[channel_id]),
                      pinInterrupt2,
                      CHANGE);
      break;
    case 2:
      attachInterrupt(digitalPinToInterrupt(pins[channel_id]),
                      pinInterrupt3,
                      CHANGE);
      break;
    case 3:
      attachInterrupt(digitalPinToInterrupt(pins[channel_id]),
                      pinInterrupt4,
                      CHANGE);
      break;
    case 4:
      attachInterrupt(digitalPinToInterrupt(pins[channel_id]),
                      pinInterrupt5,
                      CHANGE);
      break;
    case 5:
      attachInterrupt(digitalPinToInterrupt(pins[channel_id]),
                      pinInterrupt6,
                      CHANGE);
      break;
    case 6:
      attachInterrupt(digitalPinToInterrupt(pins[channel_id]),
                      pinInterrupt7,
                      CHANGE);
      break;
  }
}
