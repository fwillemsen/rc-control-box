#ifndef LED_H
#define LED_H

#include <string>
#include <vector>
#include <map>

enum CB_PIN_MODE {
  CB_PM_RGB_ON_OFF,
  CB_PM_MONO_ON_OFF,
  CB_PM_GLOW
};

enum CB_PIN_TYPE {
  CB_PT_ANALOG,
  CB_PT_DIGITAL,
};

typedef struct output_sequence_step_s {
  int duration;
  bool power;             // off = PIN LOW, on = PIN HIGH
  unsigned char rgb[3];   // 0 is off, 255 is max
  unsigned char flow[2];  // Flow from-to values
} output_sequence_step_t;

class CBPinSequence {
public:
  CBPinSequence(const std::string& key) {
    m_key = key;
  }

  //virtual void think() = 0;

  bool isKey(const std::string& key) const {
    return m_key.compare(key) == 0;
  }
  const std::vector<output_sequence_step_t>& getSteps() const {
    return m_sequenceSteps;
  }
public:
  std::vector<output_sequence_step_t> m_sequenceSteps;
  std::string m_key;
  CB_PIN_MODE m_operationMode;
};

class CBPinPowerSequence : public CBPinSequence {
public:
  CBPinPowerSequence(const std::string& key)
    : CBPinSequence(key) {}

  void parse(const std::string& sequence_string);

private:
};

class CBPinRGBSequence : public CBPinSequence {
public:
  CBPinRGBSequence(const std::string& key)
    : CBPinSequence(key) {}

  void parse(const std::string& sequence_string);

private:
};

class CBPinGlowSequence : public CBPinSequence {
public:
  CBPinGlowSequence(const std::string& key)
    : CBPinSequence(key) {}

  void parse(const std::string& sequence_string);

private:
};


class CBPin {
public:
  CBPin();
  void setup(int pin);
  void switchOn();
  void switchOff();
  void setSequence(const CBPinSequence* sequence);
  void think();
  bool isOn() const {
    return m_on;
  }

  void setPinType(CB_PIN_TYPE pinType) {
    m_pinType = pinType;
  }

private:
  void updatePinState(const CBPinSequence* pSequence, int stepIndex);

  const CBPinSequence* m_activeSequence;
  int m_activeSequenceStep;
  unsigned long m_sequenceStartTime;
  int m_pin;
  CB_PIN_TYPE m_pinType;
  int m_powered;  // This is the real PIN status (sequence can modify this)
  bool m_on;      // This is the status of the overall pin object (pin can be low depending on sequence step while object is on)
};

class CBPinManager {
public:
  static CBPinManager& getInstance();

  void think();
   void registerMonoSequence(const std::string& key, const std::string& sequence);
  void registerColorSequence(const std::string& key, const std::string& sequence);
   void registerGlowSequence(const std::string& key, const std::string& sequence);
  void addPin(int pinNumber);

  CBPin& getPin(int number) {
    return m_pins[number];
  }

  const CBPinSequence* getSequence(int index) const {
    return m_sequences[index];
  }

  void setSequence(int pin, const std::string& sequenceKey);
  int findSequence(const std::string& key) const;
private:
  static CBPinManager g_instance;

  std::map<int, CBPin> m_pins;
  std::vector<CBPinSequence*> m_sequences;
};

#endif
