#ifndef __SETTINGS_H__
#define __SETTINGS_H__

#include <string>
#include <list>
#include <map>
#include <vector>
#include "channelmanager.h"

#define MAX_OUTPUT_CHANNELS 4
#define MAX_SEQUENCES 10

typedef struct sound_setting_s {
  std::string key;
  std::string fileName;
  bool loop;
} sound_setting_t;

typedef struct sequence_setting_s {
  std::string type;
  std::string key;
  std::string sequence;
} sequence_setting_t;

typedef struct channel_function_setting_parm_s {
    std::string soundKeyName;
    std::string sequenceKeyName;
    int pinNumber;
} channel_function_setting_parm_t;

typedef struct channel_function_setting_s {
  CB_CHANNEL_FUNCTION function;
  int rcChannelIndex;           // Value is 1 to 6,  connected to whatever channel on the receiver  
  std::vector<channel_function_setting_parm_t> parms;
} channel_function_setting_t;

class Settings {
public:
  static Settings& getInstance() {
    return _instance;
  }

  void load(const std::vector<char>& data);

  int getVolume() const {
    return m_volume;
  }

  const std::vector<sound_setting_t>& getSounds() const {
    return m_soundFiles;
  }

  const std::vector<sequence_setting_t>& getSequences() const {
    return m_sequences;
  }

  const std::vector<channel_function_setting_t>& getRCChannelsFunctions() const {
    return m_channelFunctions;
  }

  void showInfo() const;
private:
  Settings() {
    m_volume = 100;
  };

  void loadSoundConfig(std::multimap<std::string, std::string>& section);
  void loadSequenceConfig(std::multimap<std::string, std::string>& section, const std::string& sequenceType);
  void loadChannelFunctionConfig(std::multimap<std::string, std::string>& section);
  CB_CHANNEL_FUNCTION getChannelFunction(const std::string& function) const;
  void parsePowerParms(const std::string parmString, channel_function_setting_parm_t* parm) const;
  void parseCommaSeparatedParms(const std::string& function, const std::string& parmString, std::vector<channel_function_setting_parm_t>& parms) const;
  void parseChannelFunction(const std::string &value, channel_function_setting_s* pConfig);

  static Settings _instance;

  int m_volume;

  std::vector<sound_setting_t> m_soundFiles;
  std::vector<sequence_setting_t> m_sequences;
  std::vector<channel_function_setting_s> m_channelFunctions;
};

#endif
