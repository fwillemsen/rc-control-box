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
#include "filemanager.h"
#include <cstddef>
#include <SD.h>
#include <FS.h>  // File system
#include <SPI.h>
#include "exceptions.h"

FileManager FileManager::_instance;

FileManager& FileManager::getInstance() {
  return _instance;
}

void FileManager::setup() {
  SPI.begin(SD_SCLK, SD_MISO, SD_MOSI, SD_CS);
  if (!SD.begin(SD_CS)) {
    throw CBHardwareException("[FileManager::setup] SD Card Mount failure");
  }
}

void FileManager::validateSDCardPresence() const {
  unsigned char cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    throw CBHardwareException("[FileManager::setup] No SD card inserted");
  }
}

void FileManager::printSDCardInfo() {
  uint32_t cardSize = SD.cardSize() / (1024 * 1024);
  String str = "SDCard Size: " + String(cardSize) + "MB";
  DEBUG_PRINTLN(str);
  unsigned char cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    throw CBHardwareException("[FileManager::setup] No SD card inserted");
  }

  DEBUG_PRINT("SD Card Type: ");
  switch (cardType) {
    case CARD_MMC:
      DEBUG_PRINTLN("MMC");
      break;
    case CARD_SD:
      DEBUG_PRINTLN("SDSC");
      break;
    case CARD_SDHC:
      DEBUG_PRINTLN("SDHC");
      break;
    default:
      DEBUG_PRINTLN("UNKNOWN");
      break;
  }
}

std::vector<uint8_t> FileManager::readFile(const std::string& name) {
  // Open the file for reading.
  File myFile = SD.open(name.c_str());
  if (!myFile) {
    std::string msg = "[FileManager::readFile] Oops: Failed to open file ";
    throw CBFileNotFoundException(msg + name);
  }

  size_t size = myFile.size();
  
  std::vector<uint8_t> fileContent;
  fileContent.resize(size);
 
  myFile.readBytes((char*)&fileContent[0], size);
  myFile.close();
  
  DEBUG_PRINTLN("File read completed!");
  return fileContent;
}

