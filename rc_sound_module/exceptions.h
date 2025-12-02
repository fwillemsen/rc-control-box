#ifndef __CB_EXCEPTION_H__
#define __CB_EXCEPTION_H__

#include <string>

// Control Box base exception
class CBException {
public:
  CBException(const std::string& message) {
    m_msg = message;
  };
  const std::string& getMessage() const {
    return m_msg;
  }
private:
  std::string m_msg;
};

class CBFileNotFoundException : public CBException {
public:
  CBFileNotFoundException(const std::string& message)
    : CBException(message){};
};

class CBInvalidSettingsException : public CBException {
public:
  CBInvalidSettingsException(const std::string& message)
    : CBException(message){};
};

class CBHardwareException : public CBException {
public:
  CBHardwareException(const std::string& message)
    : CBException(message){};
};

class CBProgramFlowException : public CBException {
public:
  CBProgramFlowException(const std::string& message)
    : CBException(message){};
};

class CBMemoryException : public CBException {
public:
  CBMemoryException(const std::string& message)
    : CBException(message){};
};

class CBParseException : public CBException {
public:
  CBParseException(const std::string& message)
    : CBException(message){};
};

class CBInvalidInputException : public CBException {
public:
  CBInvalidInputException(const std::string& message)
    : CBException(message){};
};

#endif
