#include "Config.h"

void Config::sanitize() {
    data.fpsMax       = constrain(data.fpsMax, 1, 60);
    data.timeoutMs    = constrain(data.timeoutMs, 500, 3600000);
    data.stripCount   = constrain(data.stripCount, 1, MAX_STRIPS);
    data.signalLoss   = min(data.signalLoss, (uint8_t)SIGNAL_LOSS_AUTONOMOUS);
    data.maxTotalMa   = max(data.maxTotalMa, (uint16_t)100);
    data.idleMaPerLed = min(data.idleMaPerLed, (uint8_t)4);

    for (uint8_t i = 0; i < MAX_STRIPS; i++) {
        StripConfig& s = data.strips[i];
        bool pinOk = false;
        for (uint8_t p : VALID_PINS) pinOk |= (s.pin == p);
        if (!pinOk) s.pin = VALID_PINS[i];   // ex. config venant d'une autre carte
        s.ledCount          = constrain(s.ledCount, 1, MAX_LEDS_PER_STRIP);
        s.dmxStartChannel   = constrain(s.dmxStartChannel, 1, 512);
        s.universe2StartCh  = constrain(s.universe2StartCh, 1, 512);
        s.universe2LedStart = min(s.universe2LedStart, s.ledCount);
        s.dmxGroupSize      = max(s.dmxGroupSize, (uint8_t)1);
        s.maPerLed          = constrain(s.maPerLed, 5, 100);
    }
}

void Config::load() {
    _prefs.begin("ledcfg", false);

    // ── Config globale ─────────────────────────────────────────────────────────
    _prefs.getString("name",   data.deviceName,  sizeof(data.deviceName));
    _prefs.getString("ssid",   data.wifiSSID,    sizeof(data.wifiSSID));
    _prefs.getString("pass",   data.wifiPassword,sizeof(data.wifiPassword));
    data.brightness  = _prefs.getUChar("bright",  DEFAULT_BRIGHTNESS);
    data.fpsMax      = _prefs.getUChar("fps",     DEFAULT_FPS_MAX);
    data.timeoutMs   = _prefs.getULong("timeout", DEFAULT_TIMEOUT_MS);
    data.stripCount  = _prefs.getUChar("strips",  1);

    if (strlen(data.deviceName) == 0)
        strlcpy(data.deviceName, DEFAULT_DEVICE_NAME, sizeof(data.deviceName));

    data.signalLoss      = _prefs.getUChar("loss",    SIGNAL_LOSS_AUTONOMOUS);
    data.maxTotalMa      = _prefs.getUShort("maTot",  DEFAULT_MAX_TOTAL_MA);
    data.idleMaPerLed    = _prefs.getUChar("maIdle",  DEFAULT_IDLE_MA);
    data.powerConfigured = _prefs.getBool("maSet",    false);

    // ── Config de chaque bande ─────────────────────────────────────────────────
    for (uint8_t i = 0; i < MAX_STRIPS; i++) {
        char key[24];

        snprintf(key, sizeof(key), "s%d_en",    i);
        data.strips[i].enabled = _prefs.getBool(key, i == 0);

        snprintf(key, sizeof(key), "s%d_pin",   i);
        data.strips[i].pin = _prefs.getUChar(key, VALID_PINS[i]);

        snprintf(key, sizeof(key), "s%d_name",  i);
        _prefs.getString(key, data.strips[i].name, sizeof(data.strips[i].name));
        if (strlen(data.strips[i].name) == 0)
            snprintf(data.strips[i].name, sizeof(data.strips[i].name), "bande-%d", i+1);

        snprintf(key, sizeof(key), "s%d_leds",  i);
        data.strips[i].ledCount = _prefs.getUShort(key, 100);

        snprintf(key, sizeof(key), "s%d_univ",  i);
        data.strips[i].dmxUniverse = _prefs.getUChar(key, 1);

        snprintf(key, sizeof(key), "s%d_ch",    i);
        data.strips[i].dmxStartChannel = _prefs.getUShort(key, 1);

        snprintf(key, sizeof(key), "s%d_mode",  i);
        data.strips[i].dmxMode = _prefs.getUChar(key, DMX_MODE_FULL_PIXEL);

        snprintf(key, sizeof(key), "s%d_grp",   i);
        data.strips[i].dmxGroupSize = _prefs.getUChar(key, 5);

        snprintf(key, sizeof(key), "s%d_u2",    i);
        data.strips[i].universe2 = _prefs.getUChar(key, 0);

        snprintf(key, sizeof(key), "s%d_u2ch",  i);
        data.strips[i].universe2StartCh = _prefs.getUShort(key, 1);

        snprintf(key, sizeof(key), "s%d_u2ls",  i);
        data.strips[i].universe2LedStart = _prefs.getUShort(key, 0);

        snprintf(key, sizeof(key), "s%d_umode", i);
        data.strips[i].universeMode = _prefs.getUChar(key, UNIVERSE_MODE_MANUAL);

        snprintf(key, sizeof(key), "s%d_ma",    i);
        data.strips[i].maPerLed = _prefs.getUChar(key, DEFAULT_MA_PER_LED);

        snprintf(key, sizeof(key), "s%d_mamax", i);
        data.strips[i].maxMa = _prefs.getUShort(key, 0);
    }

    _prefs.end();
    sanitize();
}

void Config::save() {
    _prefs.begin("ledcfg", false);

    _prefs.putString("name",   data.deviceName);
    _prefs.putString("ssid",   data.wifiSSID);
    _prefs.putString("pass",   data.wifiPassword);
    _prefs.putUChar("bright",  data.brightness);
    _prefs.putUChar("fps",     data.fpsMax);
    _prefs.putULong("timeout", data.timeoutMs);
    _prefs.putUChar("strips",  data.stripCount);
    _prefs.putUChar("loss",    data.signalLoss);
    _prefs.putUShort("maTot",  data.maxTotalMa);
    _prefs.putUChar("maIdle",  data.idleMaPerLed);
    _prefs.putBool("maSet",    data.powerConfigured);

    for (uint8_t i = 0; i < MAX_STRIPS; i++) {
        char key[24];

        snprintf(key, sizeof(key), "s%d_en",    i); _prefs.putBool(key,    data.strips[i].enabled);
        snprintf(key, sizeof(key), "s%d_pin",   i); _prefs.putUChar(key,   data.strips[i].pin);
        snprintf(key, sizeof(key), "s%d_name",  i); _prefs.putString(key,  data.strips[i].name);
        snprintf(key, sizeof(key), "s%d_leds",  i); _prefs.putUShort(key,  data.strips[i].ledCount);
        snprintf(key, sizeof(key), "s%d_univ",  i); _prefs.putUChar(key,   data.strips[i].dmxUniverse);
        snprintf(key, sizeof(key), "s%d_ch",    i); _prefs.putUShort(key,  data.strips[i].dmxStartChannel);
        snprintf(key, sizeof(key), "s%d_mode",  i); _prefs.putUChar(key,   data.strips[i].dmxMode);
        snprintf(key, sizeof(key), "s%d_grp",   i); _prefs.putUChar(key,   data.strips[i].dmxGroupSize);
        snprintf(key, sizeof(key), "s%d_u2",    i); _prefs.putUChar(key,   data.strips[i].universe2);
        snprintf(key, sizeof(key), "s%d_u2ch",  i); _prefs.putUShort(key,  data.strips[i].universe2StartCh);
        snprintf(key, sizeof(key), "s%d_u2ls",  i); _prefs.putUShort(key,  data.strips[i].universe2LedStart);
        snprintf(key, sizeof(key), "s%d_umode", i); _prefs.putUChar(key,   data.strips[i].universeMode);
        snprintf(key, sizeof(key), "s%d_ma",    i); _prefs.putUChar(key,   data.strips[i].maPerLed);
        snprintf(key, sizeof(key), "s%d_mamax", i); _prefs.putUShort(key,  data.strips[i].maxMa);
    }

    _prefs.end();
}

void Config::reset() {
    _prefs.begin("ledcfg", false);
    _prefs.clear();
    _prefs.end();
    load();
}

void Config::print() {
    Serial.printf("\n=== %s ===\n", data.deviceName);
    Serial.printf("Wi-Fi : %s\n", data.wifiSSID);
    Serial.printf("Bandes actives : %d\n", data.stripCount);
    Serial.printf("Limite de courant : %d mA%s\n", data.maxTotalMa,
                  data.powerConfigured ? "" : " (valeur de sécurité, à régler)");

    for (uint8_t i = 0; i < MAX_STRIPS; i++) {
        StripConfig& s = data.strips[i];
        if (!s.enabled) continue;
        Serial.printf("\nBande %d — %s (GPIO %d)\n", i+1, s.name, s.pin);
        Serial.printf("  LEDs       : %d\n", s.ledCount);
        Serial.printf("  Univers 1  : %d · ch %d→%d\n",
                      s.dmxUniverse, s.dmxStartChannel,
                      min((uint16_t)512, (uint16_t)(s.dmxStartChannel + s.totalChannels() - 1)));
        if (s.universe2 > 0) {
            Serial.printf("  Univers 2  : %d · ch %d→%d\n",
                          s.universe2, s.universe2StartCh, s.lastChannel());
        }
        Serial.printf("  Canaux tot : %d\n", s.totalChannels());
    }
    Serial.println("==================");
}
