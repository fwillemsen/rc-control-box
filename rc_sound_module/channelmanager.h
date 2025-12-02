#ifndef CB_CHANNEL_H
#define CB_CHANNEL_H

#include <vector>
#include <string>

#define MAX_CHANNELS 7  // Don't increase this without adding a PIN interrupt in the Channelmanager source code
#define NO_PULSE  0

enum CB_CHANNEL_FUNCTION {
  SWITCH_POWER = 0,
  VOLUME,
  SELECT_SOUND,
  PLAY_SOUND,
  GLOW,
  THROTTLE,
  UNKNOWN
};


class CBChannelFunction {
public:
  CBChannelFunction(CB_CHANNEL_FUNCTION functionType);

  CB_CHANNEL_FUNCTION getFunction() const {
    return m_function;
  }

  unsigned long getSavedState() const {
    return m_savedState;
  }

  void setSavedState(unsigned long state) {
    m_savedState = state;
  }

private:
  CB_CHANNEL_FUNCTION m_function;
  unsigned long m_savedState;
};

class CBChannelSoundFunction : public CBChannelFunction {
public:
  CBChannelSoundFunction(CB_CHANNEL_FUNCTION function)
    : CBChannelFunction(function) {}
  void addSoundNumber(int handle) {
    m_hSounds.push_back(handle);
  }

  int getSoundHandle(int index) const { return m_hSounds[index]; }
  const std::vector<int>& getSounds() const { return m_hSounds; }
private:
  std::vector<int> m_hSounds;  // Handles into sound manager
};

class CBChannelThrottleFunction : public CBChannelFunction {
public:
  CBChannelThrottleFunction()
    : CBChannelFunction(THROTTLE) {}
  void setSoundNumber(int handle) {
    m_hSound = handle;
  }

  int getSoundHandle() const { return m_hSound; }
private:
  int m_hSound;  
};

typedef struct {
  int hPin;
  int hSequence;
} pin_config_t;

class CBChannelPinOutputFunction : public CBChannelFunction {
public:
  CBChannelPinOutputFunction()
    : CBChannelFunction(SWITCH_POWER) {
  }

  void addPin(int pinNumber, int hSequence) {
    pin_config_t pinCfg{pinNumber, hSequence};
    m_hPins.push_back(pinCfg);
  }

  const std::vector<pin_config_t>& getPins() const { return m_hPins; }
private:
  std::vector<pin_config_t> m_hPins;
};

class CBChannel {
public:
  CBChannel() {
    m_channelId = -1;
  }

  const std::vector<CBChannelFunction*>& getFunctions() const {
    return m_functions;
  }

  CBChannelSoundFunction* addSoundFunction(CB_CHANNEL_FUNCTION functionType);
  CBChannelPinOutputFunction* addPowerFunction();
  CBChannelFunction* addVolumeFunction();
  CBChannelThrottleFunction* addThrottleFunction();

  bool isConfigured() const {
    return m_functions.size() != 0;
  }

  int getPulseIn() const;

  void setChannelNr(int nr) { m_channelId=nr; }
private:
  std::vector<CBChannelFunction*> m_functions;
  int m_channelId;
};

class CBChannelManager {
public:
  static CBChannelManager& getInstance();

  CBChannelManager();

  void assignChannelToPin(int channelId, int pin);

  const CBChannel* getChannels() const {
    return m_channels;
  }

  CBChannel& getChannel(int index);
private:
  CBChannel m_channels[MAX_CHANNELS];
  static CBChannelManager g_instance;
};

#endif
