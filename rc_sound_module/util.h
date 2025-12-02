#ifndef __UTIL_H__
#define __UTIL_H__

#include <string>
#include <vector>

class Util {
public:
  static void ltrim(std::string& s);
  static void rtrim(std::string& s);
  static void trim(std::string& s);
  static std::string ltrim_copy(std::string s);
  static std::string rtrim_copy(std::string s);
  static std::string trim_copy(std::string s);
  static std::string str_tolower(const std::string& strIn);
  static bool isDelimiter(char c);
  static std::vector<std::string> tokenize(const std::string& strInput, const std::string& strDelims);
  static std::vector<std::string> tokenize(const std::string& strInput);
private:
};

#endif
