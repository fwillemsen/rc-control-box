#ifndef __SOUND_H__
#define __SOUND_H__

#include <arduino.h>
#include <string>
#include <vector>

#include "AudioTools.h"

/*--------------------------------------------------------------------
The Sound Manager can load sound WAV files (mono) and play them
using I2S output.
Mixing of sounds is automatically supported.
The Sound Mananager is based on the excellent library from 
P. Schatzmann

Maybe a bit ugly, but no resource cleanup is implemented as this is
a singleton and will be destroyed on exit.
--------------------------------------------------------------------*/
class CBSound {
public:
	CBSound();

	void setLoop(bool doLoop) {
		loop = doLoop;
	}

	bool getLoop() const {
		return loop;
	}

	void setPlaying(bool isPlaying) {
		playing = isPlaying;
	}
	bool isPlaying() const {
		return playing;
	}
	const std::string& getName() {
		return name;
	}

	MemoryStream& getSoundDataStream() {
		return soundDataStream;
	}

	ResampleStream& getResampleStream() {
		return resampleStream;
	}

	void setIndex(int idx) {
		index = idx;
	}
	int getIndex() const {
		return index;
	}
	void setStepSize(float stepSize);

	void load(const std::string& label, const std::vector<uint8_t>& data);

private:
	CBSound(const CBSound& copy) = default;
	std::string name;
	std::vector<uint8_t> soundData;
	MemoryStream soundDataStream;
	ResampleStream resampleStream;
	bool playing;
	bool loop;
	int index;  // Index in the mixer
};

class CBSoundManager {
public:
	static CBSoundManager& getInstance();
	void setup();
	void loadSound(const std::string& label, const std::vector<uint8_t>& data, bool loop);
	void play(int effect_idx);
	void stop(int effect_idx);
	void stop();
	void setVolume(int percentage);
	bool isPlaying(int effect_idx) const;
	bool isPlayingSomething();
	void think();
	void setStepSize(int effect_idx, float stepSize);
	int find(const std::string& key) const;
	int numSounds() const {
		return m_sounds.size();
	}

private:
	CBSoundManager() = default;

	void play(CBSound* sound);
	void stop(CBSound* sound);

	std::vector<CBSound*> m_sounds;  // CBSound seems that the memory stream copy constructor does not work as expected. Use pointers to prevent copy
	static CBSoundManager _instance;
};

#endif