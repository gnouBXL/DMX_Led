#include "LedController.h"
#include "../boards/Board.h"

// ─── StripController ──────────────────────────────────────────────────────────

void StripController::clear() {
    if (active) fill_solid(leds, ledCount, CRGB::Black);
}

void StripController::applyDMX(uint8_t* dmxData, uint16_t dmxLength) {
    if (!active || leds == nullptr) return;
    switch (_config->dmxMode) {
        case DMX_MODE_FULL_PIXEL: _applyFullPixel(dmxData, dmxLength); break;
        case DMX_MODE_GROUPED:    _applyGrouped(dmxData, dmxLength);   break;
        case DMX_MODE_FULL_BAR:   _applyFullBar(dmxData, dmxLength);   break;
    }
}

void StripController::_applyFullPixel(uint8_t* data, uint16_t length) {
    for (uint16_t i = 0; i < ledCount; i++) {
        uint16_t ch = i * 3;
        if (ch + 2 >= length) break;
        leds[i] = CRGB(data[ch], data[ch+1], data[ch+2]);
    }
}

void StripController::_applyGrouped(uint8_t* data, uint16_t length) {
    uint8_t  gs  = max((uint8_t)1, _config->dmxGroupSize);
    uint16_t num = (ledCount + gs - 1) / gs;
    for (uint16_t g = 0; g < num; g++) {
        uint16_t ch = g * 3;
        if (ch + 2 >= length) break;
        CRGB color = CRGB(data[ch], data[ch+1], data[ch+2]);
        for (uint8_t j = 0; j < gs; j++) {
            uint16_t idx = g * gs + j;
            if (idx >= ledCount) break;
            leds[idx] = color;
        }
    }
}

void StripController::_applyFullBar(uint8_t* data, uint16_t length) {
    if (length < 3) return;
    fill_solid(leds, ledCount, CRGB(data[0], data[1], data[2]));
}

// ─── LedController ────────────────────────────────────────────────────────────

// FastLED veut le GPIO à la compilation : un « case » par GPIO de la carte
static bool addOutput(uint8_t pin, CRGB* leds, uint16_t count) {
    switch (pin) {
        #define X(p) case p: FastLED.addLeds<WS2812B, p, GRB>(leds, count); return true;
        LED_PINS(X)
        #undef X
        default: return false;
    }
}

void LedController::begin(DeviceConfig& config) {
    _config = &config;

    for (uint8_t i = 0; i < MAX_STRIPS; i++) {
        StripController& s  = _strips[i];
        StripConfig&     sc = config.strips[i];
        s._config = &sc;
        s.leds    = _draw[i];
        if (!sc.enabled) continue;

        bool pinUsed = false;
        for (uint8_t j = 0; j < i; j++)
            if (_strips[j].active && config.strips[j].pin == sc.pin) pinUsed = true;
        if (pinUsed || !addOutput(sc.pin, _frame[i], sc.ledCount)) {
            Serial.printf("[LED] Bande %d ignorée : GPIO %d %s\n", i + 1, sc.pin,
                          pinUsed ? "déjà utilisé" : "non supporté");
            continue;
        }
        s.ledCount = sc.ledCount;
        s.active   = true;
        s.clear();
        Serial.printf("[LED] Bande '%s' : %d LED sur GPIO%d\n", sc.name, s.ledCount, sc.pin);
    }

    FastLED.setDither(DISABLE_DITHER);
    FastLED.setMaxRefreshRate(config.fpsMax);
}

void LedController::show() {
    PowerOutput out[MAX_STRIPS];
    for (uint8_t i = 0; i < MAX_STRIPS; i++) {
        StripController& s = _strips[i];
        if (!s.active) continue;
        memcpy(_frame[i], _draw[i], s.ledCount * sizeof(CRGB));
        for (uint16_t n = 0; n < s.ledCount; n++)
            out[i].sumRgb += _frame[i][n].r + _frame[i][n].g + _frame[i][n].b;
        out[i].ledCount = s.ledCount;
        out[i].maPerLed = s._config->maPerLed;
        out[i].limitMa  = s._config->maxMa;
    }
    FastLED.show(_power.update(out, MAX_STRIPS, _config->maxTotalMa, _config->idleMaPerLed,
                               _config->brightness, millis()));
}
