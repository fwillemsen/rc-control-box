#include <cctype>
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
#include "settings.h"
#include "inipp.h"
#include "util.h"
#include "soundmanager.h"
#include "pinmanager.h"
#include "exceptions.h"
#include "typedef.h"
#include "channelmanager.h"

Settings Settings::_instance;


struct membuf : std::streambuf {
	membuf(char* begin, char* end) {
		this->setg(begin, begin, end);
	}
};

void Settings::loadSoundConfig(std::multimap<std::string, std::string>& section) {
	if (section.empty()) {
		DEBUG_PRINTLN("NO SOUND CONFIG");
		return;
	}
	for (std::multimap<std::string, std::string>::iterator it = section.begin(), end = section.end(); it != end; it = section.upper_bound(it->first)) {
		std::string soundName = "sound = " + it->second;
		sound_setting_t setting;
		setting.key = it->first;
		std::string parmString = it->second;
		int pos_option = parmString.find_first_of(':');
		if (pos_option != std::string::npos) {
			DEBUG_PRINT("Found option for sound: ");
			DEBUG_PRINTLN(it->first.c_str());
			setting.fileName = Util::trim_copy(parmString.substr(0, pos_option));
			std::string option = Util::trim_copy(parmString.substr(pos_option + 1));
			if (option.compare("loop") == 0) {
				setting.loop = true;
				DEBUG_PRINTLN("Sound Option: loop");
			}
		} else {
			setting.fileName = it->second;
			setting.loop = false;
		}

		m_soundFiles.push_back(setting);
		DEBUG_PRINT("Added sound to settings: ");
		DEBUG_PRINTLN(setting.fileName.c_str());
	}
}

void Settings::loadSequenceConfig(std::multimap<std::string, std::string>& section, const std::string& sequenceType) {
	sequence_setting_t sequence_info;

	if (section.empty()) {
		DEBUG_PRINTLN("NO OUTPUT SEQUENCE CONFIG");
		return;
	}

	for (std::multimap<std::string, std::string>::iterator it = section.begin(), end = section.end(); it != end; it = section.upper_bound(it->first)) {
		std::string soundName = "sequence = " + it->second;
		sequence_info.type = sequenceType;
		sequence_info.key = it->first;
		sequence_info.sequence = it->second;
		m_sequences.push_back(sequence_info);
		DEBUG_PRINT("Added output sequence settings: ");
		DEBUG_PRINTLN(it->first.c_str());
	}
}


CB_CHANNEL_FUNCTION Settings::getChannelFunction(const std::string& function) const {
	if (function.compare("power") == 0) {
		return SWITCH_POWER;
	}
	if (function.compare("play_sound") == 0) {
		return PLAY_SOUND;
	}
	if (function.compare("select_sound") == 0) {
		return SELECT_SOUND;
	}
	if (function.compare("volume") == 0) {
		return VOLUME;
	}
	if (function.compare("glow") == 0) {
		return GLOW;
	}
	if (function.compare("throttle") == 0) {
		return THROTTLE;
	}
	throw CBInvalidInputException("[Settings::getChannelFunction] Unknown function provided");
}

void Settings::parsePowerParms(const std::string parmString, channel_function_setting_parm_t* parm) const {
	// The parm can be one or more pins with optional the key name of the sequence to use to animate
	// the output
	std::string rawParm = Util::trim_copy(parmString);
	size_t pos = rawParm.find('[');

	if (pos == std::string::npos) {
		if (Util::str_tolower(rawParm).compare("off") == 0) {
			parm->pinNumber = -1;
		} else {
			parm->pinNumber = atoi(rawParm.c_str());
		}
		return;
	}

	parm->pinNumber = atoi(rawParm.substr(0, pos).c_str());
	std::string sequenceKey = rawParm.substr(pos + 1);
	size_t pos2 = sequenceKey.find(']');
	if (pos2 == std::string::npos) {
		throw CBParseException("[Settings::parseCommaSeparatedParms] Expected ]");
	}
	parm->sequenceKeyName = Util::trim_copy(sequenceKey.substr(0, pos2));
}

void Settings::parseCommaSeparatedParms(const std::string& function, const std::string& parmString, std::vector<channel_function_setting_parm_t>& parms) const {
	std::stringstream parmStringStream(parmString);
	std::vector<std::string> result;
	while (parmStringStream.good()) {
		channel_function_setting_parm_t parm;
		parm.pinNumber = -1;
		parm.sequenceKeyName = "";
		parm.soundKeyName = "";

		std::string substr;
		getline(parmStringStream, substr, ',');
		if (function.compare("play_sound") == 0 || function.compare("select_sound") == 0 || function.compare("throttle")==0) {
			// The parm is the name of the key from the sounds section. For select_sound it can be more than one
			parm.soundKeyName = Util::trim_copy(substr);
		} else if (function.compare("power") == 0 || function.compare("glow") == 0) {
			if (function.compare("glow")) {
				DEBUG_PRINTLN("parseCommaSeparatedParms: GLOW");
			}
			parsePowerParms(substr, &parm);
		}
		parms.push_back(parm);
	}
}

void Settings::parseChannelFunction(const std::string& value, channel_function_setting_s* pConfig) {
	size_t pos_option = value.find_first_of(':');
	if (pos_option != std::string::npos) {
		std::string function = Util::trim_copy(value.substr(0, pos_option));
		std::string parms = Util::trim_copy(value.substr(pos_option + 1));
		parseCommaSeparatedParms(function, parms, pConfig->parms);
		pConfig->function = getChannelFunction(function);
	} else {
		pConfig->function = getChannelFunction(Util::trim_copy(value));
	}
}

void Settings::loadChannelFunctionConfig(std::multimap<std::string, std::string>& section) {
	if (section.empty()) {
		DEBUG_PRINTLN("NO CHANNEL FUNCTION CONFIG");
		return;
	}

	std::multimap<std::string, std::string>::iterator it_keys;
	char label[128];  // Fixed buf, it will never overflow because of pre-defined use
	channel_function_setting_s channelConfig;

	// Walk all possible keys. Don't iterate beacuse you can find
	// multiple entries for multi-value keys
	for (int i = 0; i < MAX_CHANNELS; i++) {
		// For every key, check if if is a channel label
		sprintf(label, "channel_%d", i + 1);
		// Get the key
		auto range = section.equal_range(label);
		// Walk all values attached to the key
		for (auto it = range.first; it != range.second; ++it) {
			memset(&channelConfig, 0, sizeof(channel_function_setting_s));
			channelConfig.rcChannelIndex = i;
			parseChannelFunction(it->second, &channelConfig);
			m_channelFunctions.push_back(channelConfig);
		}
	}
}

void Settings::load(const std::vector<char>& data) {
	membuf sbuf((char*)&data[0], (char*)&data[data.size() - 1]);

	inipp::Ini<char> ini;
	std::istream is(&sbuf);
	ini.parse(is);
	inipp::get_value(ini.sections["default"], "volume", m_volume);

	loadSoundConfig(ini.sections["sound"]);
	loadSequenceConfig(ini.sections["power_sequence"], "power");
	loadSequenceConfig(ini.sections["rgb_sequence"], "rgb");
	loadSequenceConfig(ini.sections["glow_sequence"], "glow");
	loadChannelFunctionConfig(ini.sections["channel_function"]);

	// If only 1 parm was provided to the channel pin config or sound config then add
	// a switch off, or sound off as first pin config
	// So, SWITCH_POWER: 3 will become SWITCH_POWER: -1, 3
	// So, PLAY_SOUND: "trumpet" will become PLAY_SOUND: -1, "trumpet"

	for (int i = 0; i < MAX_CHANNELS; i++) {
		channel_function_setting_s& function = m_channelFunctions[i];
		switch (function.function) {
			case SWITCH_POWER:
			case GLOW:
			case SELECT_SOUND:
			case PLAY_SOUND:
				if (function.parms.size() == 1) {
					DEBUG_PRINT("[Settings::load] Add dummy pin (=OFF) to channel ");
					DEBUG_PRINTLN(function.rcChannelIndex);
					channel_function_setting_parm_t dummy;
					dummy.pinNumber = -1;
					dummy.soundKeyName = "";
					function.parms.push_back(dummy);
					// Move dummy to first position
					std::rotate(function.parms.rbegin(), function.parms.rbegin() + 1, function.parms.rend());
				}
				break;
		}
	}
}

void Settings::showInfo() const {
	DEBUG_PRINTLN("============ SETTINGS ===========");
	DEBUG_PRINT("Volume: ");
	DEBUG_PRINTLN(getVolume());
	DEBUG_PRINT("Number of sound files: ");
	DEBUG_PRINTLN(this->getSounds().size());
	DEBUG_PRINT("Number of output sequences: ");
	DEBUG_PRINTLN(this->getSequences().size());
	DEBUG_PRINT("Number of channel functions: ");
	DEBUG_PRINTLN(this->getRCChannelsFunctions().size());
	DEBUG_PRINTLN("=================================");
}
