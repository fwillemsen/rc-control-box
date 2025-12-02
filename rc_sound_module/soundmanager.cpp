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
#include "soundmanager.h"
#include "util.h"
#include "typedef.h"
#include "exceptions.h"

CBSoundManager CBSoundManager::_instance;
static AudioInfo audioInfo(44100, 1, 16);  // smaple rate=44100, channel = MONO (1), 16 bits;
static I2SStream i2s;
static VolumeStream volumeStream(i2s);
static InputMixer<int16_t> soundInputMixer;
//static ResampleStream resampleStream(soundInputMixer);
//static StreamCopy copier(volumeStream, resampleStream);
static StreamCopy copier(volumeStream, soundInputMixer);

CBSound::CBSound() {
  playing = false;
  loop = false;
  index = -1;
}

void CBSound::load(const std::string& label, const std::vector<uint8_t>& data) {
  this->name = label;
  DEBUG_PRINT("[CBSound::load] Create sound ");
  DEBUG_PRINT(label.c_str());
  DEBUG_PRINT(" from buffer. Stream data size = ");
  DEBUG_PRINTLN(soundData.size());

  this->soundData = data;
  this->soundDataStream.setValue(&soundData[0], data.size());
  this->soundDataStream.begin();

  auto resampleConfig = resampleStream.defaultConfig();
  resampleConfig.step_size = 0.51;
  resampleConfig.channels = audioInfo.channels;
  this->resampleStream.setStream(soundDataStream);
  resampleStream.begin(resampleConfig);

  playing = false;
  index = -1;
}

void CBSound::setStepSize(float stepSize) {
  // A zero value will cause system instability so prevent the step
  // to go to zero
  if (stepSize < 0.2)
    stepSize = 0.2;
  // Also, 3 times is sufficient so cap
  if (stepSize > 3)
    stepSize = 3;

  resampleStream.setStepSize(stepSize);
}

CBSoundManager& CBSoundManager::getInstance() {
  return _instance;
}

void CBSoundManager::setup() {
  DEBUG_PRINTLN("[CBSoundManager::setup] Configure I2S pins, mixer, volume and resample streams and copier");

  auto config = i2s.defaultConfig(TX_MODE);
  config.pin_data = I2S_DATA_PIN;
  config.pin_bck = I2S_BCLK_PIN;
  config.pin_ws = I2S_LRCK_PIN;
  config.copyFrom(audioInfo);  // Use the variables from info (sample rate, channels)
  i2s.begin(config);

  volumeStream.begin(config);
  soundInputMixer.begin(config);
  volumeStream.setVolume(1);  // 0..1.0
}


void CBSoundManager::play(int effect_idx) {
  if (effect_idx == -1) {
    DEBUG_PRINTLN("[CBSoundManager::play]: -1 provided as index");
    return;
  }
  DEBUG_PRINT("[CBSoundManager::play] Play sound number ");
  DEBUG_PRINT(effect_idx);
  DEBUG_PRINT(" of ");
  DEBUG_PRINTLN(m_sounds.size());

  if (effect_idx < 0 || effect_idx >= m_sounds.size()) {
    throw CBInvalidInputException("[SoundMixer::play] Index out of range");
  }
  play(m_sounds[effect_idx]);
}

void CBSoundManager::play(CBSound* sound) {
  if (sound->isPlaying()) {
    return;
  }
  DEBUG_PRINT("[CBSoundManager::play] Add sound to mixer: ");
  DEBUG_PRINTLN(sound->getName().c_str());
#if 0
  sound->getSoundDataStream().setLoop(sound->getLoop());
  sound->getSoundDataStream().begin();
  sound->setIndex(soundInputMixer.add(sound->getSoundDataStream()));
#else
  sound->getSoundDataStream().setLoop(sound->getLoop());
  sound->getSoundDataStream().begin();

  sound->getResampleStream().begin();
  sound->setIndex(soundInputMixer.add(sound->getResampleStream()));
#endif
  sound->setPlaying(true);
}

void CBSoundManager::stop(int effect_idx) {
  if (effect_idx == -1) {
    DEBUG_PRINTLN("[CBSoundManager::stop]: -1 provided as index");
    return;
  }

  DEBUG_PRINT("[CBSoundManager::stop] Stop sound number ");
  DEBUG_PRINT(effect_idx);
  DEBUG_PRINT(" of ");
  DEBUG_PRINTLN(m_sounds.size());

  if (effect_idx < 0 || effect_idx >= m_sounds.size()) {
    throw CBInvalidInputException("[SoundMixer::stop] Index out of range");
  }
  stop(m_sounds[effect_idx]);
}

void CBSoundManager::stop(CBSound* sound) {
  if (sound->getIndex() == -1) {
    return;
  }
  DEBUG_PRINT("[CBSoundManager::play] Remove ");
  DEBUG_PRINT(sound->getName().c_str());
  DEBUG_PRINT(" from mixer with index ");
  DEBUG_PRINTLN(sound->getIndex());

  sound->getSoundDataStream().end();
  sound->getResampleStream().end();
  soundInputMixer.remove(sound->getIndex());
  sound->setPlaying(false);
  sound->setIndex(-1);

  int count = soundInputMixer.size();
  DEBUG_PRINT("[CBSoundManager::stop] ");
  DEBUG_PRINT(count);
  DEBUG_PRINTLN(" streams left in InputMixer");
}

void CBSoundManager::stop() {
  for (int i = 0; i < m_sounds.size(); i++) {
    stop(m_sounds[i]);
  }
}

void CBSoundManager::setVolume(int percentage) {
  if (percentage < 0 || percentage > 100)
    return;
  volumeStream.setVolume(percentage / 100.0f);
}

void CBSoundManager::setStepSize(int effect_idx, float stepSize) {
  if (effect_idx == -1) {
    DEBUG_PRINTLN("[CBSoundManager::setStepSize]: -1 provided as index. Ignore");
    return;
  }

  if (effect_idx < 0 || effect_idx >= m_sounds.size()) {
    throw CBInvalidInputException("[CBSoundManager::setStepSize] Index out of range");
  }
  m_sounds[effect_idx]->setStepSize(stepSize);
}

bool CBSoundManager::isPlaying(int effect_idx) const {
  if (effect_idx == -1) {
    DEBUG_PRINTLN("[CBSoundManager::isPlaying]: -1 provided as index. Ignore");
    return false;
  }

  if (effect_idx < 0 || effect_idx >= m_sounds.size()) {
    throw CBInvalidInputException("[SoundMixer::stop] Index out of range");
  }
  return m_sounds[effect_idx]->isPlaying();
}

bool CBSoundManager::isPlayingSomething() {
  for (int i = 0; i < m_sounds.size(); i++) {
    if (m_sounds[i]->isPlaying()) {
      return true;
    }
  }
  return false;
}


void CBSoundManager::loadSound(const std::string& label, const std::vector<uint8_t>& data, bool loop) {
  CBSound* sound = new CBSound;
  sound->load(label, data);
  sound->setLoop(loop);
  DEBUG_PRINTLN("[CBSoundManager::loadSound] Add sound to sound manager");
  m_sounds.push_back(sound);
}

int CBSoundManager::find(const std::string& key) const {
  for (int i = 0; i < m_sounds.size(); i++) {
    if (m_sounds[i]->getName().compare(key) == 0)
      return i;
  }
  throw CBInvalidInputException("[CBSoundManager::find] Sound could not be found");
}



void CBSoundManager::think() {
  // available() is not working like I expected so another function is used to see if sounds are playing
  if (isPlayingSomething()) {
    copier.copy();
    soundInputMixer.remove();
  } else {
    if(soundInputMixer.size()>0) {
      // Probably caused by a bug. Just handle this situation for now
      DEBUG_PRINTLN("[CBSoundManager::think] Panicking! Expected 0 streams. Delete all to restore state");
      soundInputMixer.end();
    }
  }

  for (int i = 0; i < m_sounds.size(); i++) {
    if (m_sounds[i]->isPlaying() == false) {
      continue;
    }
    if (!m_sounds[i]->getSoundDataStream()) {
      m_sounds[i]->setPlaying(false);
    }
  }
}