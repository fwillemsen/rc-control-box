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
#include <arduino.h>
#include "pinmanager.h"
#include "util.h"
#include "exceptions.h"
#include "typedef.h"

CBPinManager CBPinManager::g_instance;

static int INDEX_TO_BOARD_PIN[] = { LED_1_PIN, LED_2_PIN, LED_3_PIN, LED_4_PIN };

void CBPinPowerSequence::parse(const std::string& sequence_string) {
	if (sequence_string.empty())
		throw CBParseException("[CBPinPowerSequence::parse] Empty input");

	m_sequenceSteps.clear();
	output_sequence_step_t sequence_step;

	std::vector<std::string> tokens = Util::tokenize(sequence_string);
	int index = 0;

	if (tokens[index++][0] != '{')
		throw CBParseException("[CBPinPowerSequence::parse] Invalid input. Expected {");
	this->m_operationMode = CB_PM_MONO_ON_OFF;
	while (true) {
		memset(&sequence_step, 0, sizeof(output_sequence_step_t));

		// Begin of sequence step
		if (tokens[index][0] != '{')
			throw CBParseException("[CBPinPowerSequence::parse] Invalid input. Expected {");

		// Did we read an end of the sequence
		if (tokens[index][0] == '}')
			return;  // Yes, done.

		// Time in millisec
		if (++index >= tokens.size())
			throw CBParseException("[CBPinPowerSequence::parse] Unexpected end of sequence");
		sequence_step.duration = atoi(tokens[index].c_str());

		// ','
		if (++index >= tokens.size())
			throw CBParseException("[CBPinPowerSequence::parse] Unexpected end of sequence");
		if (tokens[index][0] != ',')
			throw CBParseException("[CBPinPowerSequence::parse] Invalid input. Expected ,");

		// Level
		if (++index >= tokens.size())
			throw CBParseException("[CBPinPowerSequence::parse] Unexpected end of sequence");
		sequence_step.power = atoi(tokens[index].c_str()) != 0;

		// End of sequence step
		if (++index >= tokens.size())
			throw CBParseException("[CBPinPowerSequence::parse] Unexpected end of sequence");
		if (tokens[index][0] != '}')
			throw CBParseException("[CBPinPowerSequence::parse] Invalid input. Expected }");
		m_sequenceSteps.push_back(sequence_step);

		// Is there another sequence step?
		if (++index >= tokens.size())
			throw CBParseException("[CBPinPowerSequence::parse] Unexpected end of sequence");
		if (tokens[index][0] == '}')  // } is end. If not there is a ','
			return;                     // Done
		// Step over ','
		if (++index >= tokens.size())
			throw CBParseException("[CBPinPowerSequence::parse] Unexpected end of sequence");
	}
}

void CBPinGlowSequence::parse(const std::string& sequence_string) {
	if (sequence_string.empty())
		throw CBParseException("[CBPinGlowSequence::parse] Empty input");

	m_sequenceSteps.clear();
	output_sequence_step_t sequence_step;

	std::vector<std::string> tokens = Util::tokenize(sequence_string);
	int index = 0;

	if (tokens[index++][0] != '{')
		throw CBParseException("[CBPinGlowSequence::parse] Invalid input. Expected {");
	m_operationMode = CB_PM_GLOW;
	while (true) {
		memset(&sequence_step, 0, sizeof(output_sequence_step_t));

		// Begin of sequence step
		if (tokens[index][0] != '{')
			throw CBParseException("[CBPinGlowSequence::parse] 1 Invalid input. Expected {");

		// Did we read an end of the sequence
		if (tokens[index][0] == '}')
			return;  // Yes, done.

		// Time in millisec
		//	if (++index >= tokens.size())
		//		throw CBParseException("[CBPinGlowSequence::parse] Unexpected end of sequence");
		//sequence_step.duration = atoi(tokens[index].c_str());

		// Begin of flow values
		if (++index >= tokens.size())
			throw CBParseException("[CBPinGlowSequence::parse] Unexpected end of sequence");
		if (tokens[index][0] != '{')
			throw CBParseException("[CBPinGlowSequence::parse] 2 Invalid input. Expected {");
		// From
		if (++index >= tokens.size())
			throw CBParseException("[CBPinGlowSequence::parse] Unexpected end of sequence");
		sequence_step.flow[0] = atoi(tokens[index].c_str());
		// ','
		if (++index >= tokens.size())
			throw CBParseException("[CBPinGlowSequence::parse] Unexpected end of sequence");
		if (tokens[index][0] != ',')
			throw CBParseException("[CBPinGlowSequence::parse] 3 Invalid input. Expected ,");
		// To
		if (++index >= tokens.size())
			throw CBParseException("[CBPinGlowSequence::parse] 4 Unexpected end of sequence");
		sequence_step.flow[1] = atoi(tokens[index].c_str());
		// End of flow sequence
		if (++index >= tokens.size())
			throw CBParseException("[CBPinGlowSequence::parse] Unexpected end of sequence");
		if (tokens[index][0] != '}')
			throw CBParseException("[CBPinGlowSequence::parse] 5 Invalid input. Expected }");
		// ','
		if (++index >= tokens.size())
			throw CBParseException("[CBPinGlowSequence::parse] Unexpected end of sequence");
		if (tokens[index][0] != ',')
			throw CBParseException("[CBPinGlowSequence::parse] 6 Invalid input. Expected ,");

		// Duration
		if (++index >= tokens.size())
			throw CBParseException("[CBPinGlowSequence::parse] Unexpected end of sequence");
		sequence_step.duration = atoi(tokens[index].c_str());

		// End of sequence step
		if (++index >= tokens.size())
			throw CBParseException("[CBPinGlowSequence::parse] Unexpected end of sequence");
		if (tokens[index][0] != '}')
			throw CBParseException("[CBPinGlowSequence::parse]7  Invalid input. Expected }");
		m_sequenceSteps.push_back(sequence_step);

		// Is there another sequence step?
		if (++index >= tokens.size())
			throw CBParseException("[CBPinGlowSequence::parse] Unexpected end of sequence");
		if (tokens[index][0] == '}')  // } is end. If not there is a ','
			return;                     // Done
		// Step over ','
		if (++index >= tokens.size())
			throw CBParseException("[CBPinGlowSequence::parse] Unexpected end of sequence");
	}
}

void CBPinRGBSequence::parse(const std::string& sequence_string) {
	if (sequence_string.empty())
		throw CBParseException("[CBPinRGBSequence::parse] Empty input");

	m_sequenceSteps.clear();
	output_sequence_step_t sequence_step;
	std::vector<std::string> tokens = Util::tokenize(sequence_string);
	int index = 0;

	if (tokens[index++][0] != '{')
		throw CBParseException("[CBPinRGBSequence::parse] Invalid input. Expected {");
	m_operationMode = CB_PM_RGB_ON_OFF;
	while (true) {
		memset(&sequence_step, 0, sizeof(output_sequence_step_t));

		// Begin of sequence step
		if (tokens[index][0] != '{')
			throw CBParseException("[CBPinRGBSequence::parse] Invalid input. Expected {");

		// Did we read an end of the sequence
		if (tokens[index][0] == '}')
			return;  // Yes, done.

		// Time in millisec
		if (++index >= tokens.size())
			throw CBParseException("[CBPinRGBSequence::parse] Unexpected end of sequence");
		sequence_step.duration = atoi(tokens[index].c_str());

		// ','
		if (++index >= tokens.size())
			throw CBParseException("[CBPinRGBSequence::parse] Unexpected end of sequence");
		if (tokens[index][0] != ',')
			throw CBParseException("[CBPinRGBSequence::parse] Invalid input. Expected ,");

		// RGB
		// Begin of RGB values
		if (++index >= tokens.size())
			throw CBParseException("[CBPinRGBSequence::parse] Unexpected end of sequence");
		if (tokens[index][0] != '{')
			throw CBParseException("[CBPinRGBSequence::parse] Invalid input. Expected {");
		// Red
		if (++index >= tokens.size())
			throw CBParseException("[CBPinRGBSequence::parse] Unexpected end of sequence");
		sequence_step.rgb[0] = atoi(tokens[index].c_str());
		// ','
		if (++index >= tokens.size())
			throw CBParseException("[CBPinRGBSequence::parse] Unexpected end of sequence");
		if (tokens[index][0] != ',')
			throw CBParseException("[CBPinRGBSequence::parse] Invalid input. Expected ,");
		// Green
		if (++index >= tokens.size())
			throw CBParseException("[CBPinRGBSequence::parse] Unexpected end of sequence");
		sequence_step.rgb[1] = atoi(tokens[index].c_str());
		// ','
		if (++index >= tokens.size())
			throw CBParseException("[CBPinRGBSequence::parse] Unexpected end of sequence");
		if (tokens[index][0] != ',')
			throw CBParseException("[CBPinRGBSequence::parse] Invalid input. Expected ,");
		// Blue
		if (++index >= tokens.size())
			throw CBParseException("[CBPinRGBSequence::parse] Unexpected end of sequence");
		sequence_step.rgb[2] = atoi(tokens[index].c_str());
		// End of RGB sequence
		if (++index >= tokens.size())
			throw CBParseException("[CBPinRGBSequence::parse] Unexpected end of sequence");
		if (tokens[index][0] != '}')
			throw CBParseException("[CBPinRGBSequence::parse] Invalid input. Expected }");
		// End of sequence step
		if (++index >= tokens.size())
			throw CBParseException("[CBPinRGBSequence::parse] Unexpected end of sequence");
		if (tokens[index][0] != '}')
			throw CBParseException("[CBPinRGBSequence::parse] Invalid input. Expected }");

		if (sequence_step.rgb[0] != 0 || sequence_step.rgb[1] != 0 || sequence_step.rgb[2] != 0) {
			sequence_step.power = true;
		} else {
			sequence_step.power = false;
		}
		m_sequenceSteps.push_back(sequence_step);

		// Is there another sequence step?
		if (++index >= tokens.size())
			throw CBParseException("[CBPinRGBSequence::parse] Unexpected end of sequence");
		if (tokens[index][0] == '}')  // } is end. If not there is a ','
			return;                     // Done
		// Step over ','
		if (++index >= tokens.size())
			throw CBParseException("[CBPinRGBSequence::parse] Unexpected end of sequence");
	}
}

CBPin::CBPin() {
	m_pinType = CB_PT_DIGITAL;
	m_activeSequenceStep = 0;
	m_sequenceStartTime = 0;
	m_pin = 0;
	m_on = false;
	m_activeSequence = NULL;
}

void CBPin::setup(int pin) {
	m_pin = pin;
	pinMode(pin, OUTPUT);
}

void CBPin::setSequence(const CBPinSequence* sequence) {
	m_activeSequence = sequence;
	if (sequence->m_operationMode == CB_PM_GLOW) {
		DEBUG_PRINTLN("SET TO ANALOG!");
		setPinType(CB_PT_ANALOG);
	}
}

void CBPin::switchOff() {
	m_on = false;
	m_powered = false;
	if (this->m_pinType == CB_PT_ANALOG) {
		analogWrite(m_pin, 0);
	} else {
		digitalWrite(m_pin, LOW);
	}
}

void CBPin::switchOn() {
	m_activeSequenceStep = 0;
	m_on = true;
	m_powered = true;
	if (this->m_pinType == CB_PT_ANALOG) {
		analogWrite(m_pin, 255);
	} else {
		digitalWrite(m_pin, HIGH);
	}
	m_sequenceStartTime = millis();
}

void CBPin::updatePinState(const CBPinSequence* pSequence, int stepIndex) {
	if (stepIndex < 0 || stepIndex >= pSequence->getSteps().size())
		throw CBInvalidInputException("[CBPin::updatePinState] step index out of range");

	const output_sequence_step_t* pSequenceStep = &pSequence->getSteps()[stepIndex];

	if (m_powered == pSequenceStep->power && pSequence->m_operationMode != CB_PM_GLOW && m_pin != LED_BUILTIN)
		return;  // Glow needs constant update but no power change and no glow mode so done.
	
	switch (pSequence->m_operationMode) {
		case CB_PM_RGB_ON_OFF:
			if (m_pin == LED_BUILTIN) {
				//DEBUG_PRINTLN("WRITE COLOR LED");
				neopixelWrite(RGB_BUILTIN, pSequenceStep->rgb[0], pSequenceStep->rgb[1], pSequenceStep->rgb[2]);
			}
			// No break. Fall through to set pin state
		case CB_PM_MONO_ON_OFF:
			digitalWrite(m_pin, pSequenceStep->power ? HIGH : LOW);  // turn the LED on or off depending the requested state
			m_powered = pSequenceStep->power;
			break;
		case CB_PM_GLOW:
			//	analogWrite(m_pin, 30);  // turn the LED on or off depending the requested state
			// Use analogwrite
			//DEBUG_PRINTLN(".");
			int passed_time = millis() - this->m_sequenceStartTime;
			float color_delta = pSequenceStep->flow[1] - pSequenceStep->flow[0];
			float step_percentage = (float)passed_time / pSequenceStep->duration;

			float power = pSequenceStep->flow[0] + (color_delta * step_percentage);
			analogWrite(m_pin, power);  // turn the LED on or off depending the requested state
			break;
	}
}

void CBPin::think() {
	if (m_pin == -1 || !m_on || m_activeSequence == NULL || m_activeSequence->getSteps().size() == 0)
		return;



	updatePinState(m_activeSequence, m_activeSequenceStep);

	// Now check if we need to go to the next sequence
	const output_sequence_step_t* pSequenceStep = &m_activeSequence->getSteps()[m_activeSequenceStep];
	if ((millis() - m_sequenceStartTime) > pSequenceStep->duration) {
		// The time of the active sequence passes.
		// Go to the next sequence and wrap back to 0 if exceeds range
		m_activeSequenceStep++;
		m_activeSequenceStep %= m_activeSequence->getSteps().size();
		m_sequenceStartTime = millis();
	}
}

CBPinManager& CBPinManager::getInstance() {
	return g_instance;
}

void CBPinManager::registerMonoSequence(const std::string& key, const std::string& sequenceTxt) {
	CBPinPowerSequence* pSequence = new CBPinPowerSequence(key);
	pSequence->parse(sequenceTxt);
	m_sequences.push_back(pSequence);
}

void CBPinManager::registerColorSequence(const std::string& key, const std::string& sequenceTxt) {
	CBPinRGBSequence* pSequence = new CBPinRGBSequence(key);
	pSequence->parse(sequenceTxt);
	m_sequences.push_back(pSequence);
}

void CBPinManager::registerGlowSequence(const std::string& key, const std::string& sequenceTxt) {
	CBPinGlowSequence* pSequence = new CBPinGlowSequence(key);
	pSequence->parse(sequenceTxt);
	m_sequences.push_back(pSequence);
}

int CBPinManager::findSequence(const std::string& key) const {
	for (int i = 0; i < m_sequences.size(); i++) {
		if (m_sequences[i]->isKey(key))
			return i;
	}
	throw CBInvalidInputException("[CBPinManager::findSequence] Key not found");
}

void CBPinManager::addPin(int pinNumber) {
	CBPin pin;

	if (pinNumber != LED_BUILTIN && (pinNumber < 1 || pinNumber > MAX_OUTPUT_PINS)) {
		DEBUG_PRINT("Add PIN ");
		DEBUG_PRINTLN(pinNumber);
		throw CBInvalidInputException("[CBPinManager::addPin] Pin number out of range");
	}

	int boardIndex;
	if (pinNumber == LED_BUILTIN)
		boardIndex = LED_BUILTIN;
	else
		boardIndex = INDEX_TO_BOARD_PIN[pinNumber - 1];

	pin.setup(boardIndex);
	m_pins[pinNumber] = pin;
}

// Used to set status light. 
void CBPinManager::setSequence(int pin, const std::string& sequenceKey) {
	int sequenceIndex = findSequence(sequenceKey);
	DEBUG_PRINT("set Sequence for pin ");
	DEBUG_PRINT(pin);
	DEBUG_PRINT(" to ");
	DEBUG_PRINTLN(sequenceKey.c_str());
	m_pins[pin].setSequence(m_sequences[sequenceIndex]);
}


void CBPinManager::think() {
	for (auto& pin : m_pins) {
		pin.second.think();
	}
}
