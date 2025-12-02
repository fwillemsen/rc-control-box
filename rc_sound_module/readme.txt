Hardware
------------------
ESP32			(I2S/internal DAC)
ESP32-S3		(I2S, no DAC)
PAM8406 amplifier board (Analog input, no DAC on board)
SD card reader

Dependencies
------------------
* Install the arduino-audio-tools library as zip (Tools-> Manage libraries -> add as zip)

Configuration
------------------
* Make sure PSRAM is set to enabled (Arduino IDE -> Tools menu)
* 


Notes
------------------
The ESP32 has (very)limited memory on board. To be able to read some sounds, PSRAM is used.
This is slow memory but fast enough for the music streams.

