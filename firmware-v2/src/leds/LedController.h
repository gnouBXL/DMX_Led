#pragma once
#include <Arduino.h>
#include <FastLED.h>
#include <PowerLimiter.h>
#include "../config/Config.h"

// Une bande LED. On dessine dans `leds` ; rien n'est envoyé avant LedController::show().
class StripController {
public:
    void clear();
    void applyDMX(uint8_t* dmxData, uint16_t dmxLength);

    CRGB*    leds     = nullptr;
    uint16_t ledCount = 0;
    bool     active   = false;   // état au démarrage : changer de sortie demande un redémarrage

private:
    friend class LedController;
    StripConfig* _config = nullptr;

    void _applyFullPixel(uint8_t* data, uint16_t length);
    void _applyGrouped(uint8_t* data, uint16_t length);
    void _applyFullBar(uint8_t* data, uint16_t length);
};

class LedController {
public:
    void begin(DeviceConfig& config);

    // SEUL endroit du firmware qui envoie des données aux LED : tout passe par le limiteur.
    // À appeler uniquement depuis loop().
    void show();

    StripController&    getStrip(uint8_t index) { return _strips[index % MAX_STRIPS]; }
    const PowerLimiter& power() const { return _power; }

private:
    DeviceConfig*   _config = nullptr;
    StripController _strips[MAX_STRIPS];
    PowerLimiter    _power;

    // L'Art-Net arrive d'une autre tâche : on dessine dans _draw, et on envoie _frame.
    // Les valeurs mesurées par le limiteur sont donc exactement celles envoyées.
    CRGB _draw[MAX_STRIPS][MAX_LEDS_PER_STRIP];
    CRGB _frame[MAX_STRIPS][MAX_LEDS_PER_STRIP];
};
