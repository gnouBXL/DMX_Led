#pragma once
// Une carte = un bloc ici + un environnement dans platformio.ini.
// LED_PINS : les GPIO proposés pour les sorties LED (4 au maximum).

#define FIRMWARE_VERSION "v2-0.1.0"

#if defined(BOARD_S3_DEVKITC)
  #define BOARD_NAME "ESP32-S3 DevKitC-1"
  #define LED_PINS(X) X(4) X(5) X(6) X(7)

#elif defined(BOARD_ESP32_DEV)
  // GPIO 16 et 17 évités : réservés à la PSRAM sur les modules WROVER
  #define BOARD_NAME "ESP32 DevKit"
  #define LED_PINS(X) X(18) X(19) X(21) X(22)

#else
  #error "Carte inconnue : ajoute-la dans src/boards/Board.h et platformio.ini"
#endif
