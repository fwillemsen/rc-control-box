#ifndef __PIN_CONFIG_H__
#define __PIN_CONFIG_H__

#if ARDUINO_ESP32S3_DEV

// ESP32 S3 PINS
// Safe:  1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, (17 DAC1), 18
//        21, 22, 23, 24, 25, 38,46
//
// Possibly safe: 33,34,
//                39, 40, 41, 42 (JTAG debugging), Safe if not burnt eFuses
//              43, 44
//
// Careful:     19, 20  (USB pins)
//              35,36,37, (Avoid if board has 8MB PSRAM, can crash code)
// Do NOT use:  0 (chip boot mode),
//              3 (JTAG signal source),

//              26, 27, 28, 29, 30, 31, 32
//              45, 46, (strapping pins)
//              EN

// AMPLIFIER/I2S
#define I2S_DATA_PIN 15
#define I2S_BCLK_PIN 16
#define I2S_LRCK_PIN 18  // WS



// SD CARD
#define SD_CS 7
#define SD_MOSI 6
#define SD_SCLK 5
#define SD_MISO 4

// OUTPUT (ANIMATED)
#define MAX_OUTPUT_PINS 4
#define LED_1_PIN 9   // DEBUG YELLOW
#define LED_2_PIN 10  // DEBUG BLUE
#define LED_3_PIN 11  // DEBUG RED
#define LED_4_PIN 12  // DEBUG GREEN
#define LED_5_PIN 13  // DEBUG WHITE
#define LED_6_PIN 14  // DEBUG WHITE

// RC RECEIVER
#define RC_CHANNEL_1_PIN 38
#define RC_CHANNEL_1_ID 0

#define RC_CHANNEL_2_PIN 39
#define RC_CHANNEL_2_ID 1

#define RC_CHANNEL_3_PIN 40
#define RC_CHANNEL_3_ID 2

#define RC_CHANNEL_4_PIN 41
#define RC_CHANNEL_4_ID 3

#define RC_CHANNEL_5_PIN 42
#define RC_CHANNEL_5_ID 4

#define RC_CHANNEL_6_PIN 2
#define RC_CHANNEL_6_ID 5

#define RC_CHANNEL_7_PIN -1
#define RC_CHANNEL_7_ID 6

#else
// Use verbose output (File->Preferences) and look for -D[board]
#error Target CONFIG_IDF_TARGET is not supported
#endif



#endif