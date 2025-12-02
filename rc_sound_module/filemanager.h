#ifndef __FILE_MANAGER_H__
#define __FILE_MANAGER_H__

#include "typedef.h"

#include <cstdint>
#include <string>
#include <vector>

class FileManager {
public:
  static FileManager& getInstance();

  void setup();
  void validateSDCardPresence() const;

  void printSDCardInfo();
  std::vector<uint8_t>  readFile(const std::string& name); 
  
private:
  FileManager() {}

   static FileManager _instance;
};

#endif