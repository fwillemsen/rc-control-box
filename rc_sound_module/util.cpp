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
#include "util.h"
#include <algorithm>
#include <cstring>

static const char* delimiters = "{},";

// Trim from the start (in place)
void Util::ltrim(std::string& s) {
	s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](unsigned char ch) {
		        return !std::isspace(ch);
	        }));
}

// Trim from the end (in place)
void Util::rtrim(std::string& s) {
	s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch) {
		        return !std::isspace(ch);
	        }).base(),
	        s.end());
}

// Trim from both ends (in place)
void Util::trim(std::string& s) {
	rtrim(s);
	ltrim(s);
}

// Trim from the start (copying)
std::string Util::ltrim_copy(std::string s) {
	ltrim(s);
	return s;
}

// Trim from the end (copying)
std::string Util::rtrim_copy(std::string s) {
	rtrim(s);
	return s;
}

// Trim from both ends (copying)
std::string Util::trim_copy(std::string s) {
	trim(s);
	return s;
}

std::string Util::str_tolower(const std::string& strIn) {
	std::string data = strIn;
	std::transform(data.begin(), data.end(), data.begin(),
	               [](unsigned char c) {
		               return std::tolower(c);
	               });
	return data;
}

bool Util::isDelimiter(char c) {
	if (strchr(delimiters, c) != NULL)
		return true;
	return false;
}

std::vector<std::string> Util::tokenize(const std::string& strInput, const std::string& strDelims) {
	std::vector<std::string> vS;

	std::string strOne = strInput;
	std::string delimiters = strDelims;

	int startpos = 0;
	int pos = strOne.find_first_of(delimiters, startpos);

	while (std::string::npos != pos || std::string::npos != startpos) {
		std::string token = trim_copy(strOne.substr(startpos, pos - startpos));
		if (!token.empty())
			vS.push_back(token);

		// if delimiter is a new line (\n) then addt new line
		if (strOne.substr(pos, 1) == "\n") {
			vS.push_back("\\n");
		} else {
			// Add delimiter to the token list
			vS.push_back(strOne.substr(pos, 1));
		}

		startpos = pos + 1;

		pos = strOne.find_first_of(delimiters, startpos);
		if (pos == std::string::npos) {
			// set end condition to break out of loop
			startpos = std::string::npos;
		}
	}

	return vS;
}


std::vector<std::string> Util::tokenize(const std::string& strInput) {
	return tokenize(strInput, delimiters);
}