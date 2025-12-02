#ifndef __TYPEDEF_H__
#define __TYPEDEF_H__

#include <Arduino.h>

#define DEBUG

#include "pinconfig.h"

#ifdef DEBUG
#define DEBUG_PRINTLN(...) Serial.println(__VA_ARGS__)
#define DEBUG_PRINT(...) Serial.print(__VA_ARGS__)
//#define DEBUG_PRINTLN(x) Serial.println(x)
//#define DEBUG_PRINT(x) Serial.print(x)
#else
#define DEBUG_PRINTLN(...)
#define DEBUG_PRINT(...)
#endif


#endif