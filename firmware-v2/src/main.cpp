#include <Arduino.h>
#include <FastLED.h>
#include "config/Config.h"
#include "network/WiFiManager.h"
#include "network/ArtNet.h"
#include "leds/LedController.h"
#include "leds/Effects.h"
#include "web/WebServer.h"
#include "network/Discovery.h"

// ─── Instances globales ───────────────────────────────────────────────────────
Config        config;
WiFiManager   wifiManager;
ArtNet        artnet;
LedController leds;
Effects       effects;       // visuel autonome
Effects       testEffects;   // boutons de test de la page web
WebServer     webServer;
Discovery     discovery;

// ─── État Art-Net par bande ───────────────────────────────────────────────────
// Écrit par la tâche réseau, lu par loop()
volatile bool     signalSeen[MAX_STRIPS] = { false };   // au moins un paquet depuis le démarrage
volatile uint32_t lastDmxTime[MAX_STRIPS] = { 0 };

void onArtNetData(uint8_t i, uint8_t* data, uint16_t length) {
    if (i >= MAX_STRIPS) return;
    lastDmxTime[i] = millis();
    signalSeen[i]  = true;
    if (!webServer.isTestMode(i)) leds.getStrip(i).applyDMX(data, length);
}

// Choisit ce que montre une bande : test > Art-Net > perte de signal > visuel autonome
static void renderStrip(uint8_t i) {
    StripController& strip = leds.getStrip(i);
    if (!strip.active) return;

    if (webServer.isTestMode(i)) {
        testEffects.getStrip(i).loop();
        return;
    }
    if (signalSeen[i]) {
        const uint32_t last = lastDmxTime[i];   // lu avant millis() : jamais dans le futur
        if (millis() - last <= config.data.timeoutMs) return;   // image déjà dans le tampon
        if (config.data.signalLoss == SIGNAL_LOSS_HOLD) return;
        if (config.data.signalLoss == SIGNAL_LOSS_BLACKOUT) {
            strip.clear();
            return;
        }
    }
    effects.getStrip(i).loop();
}

// ─── Setup ────────────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.printf("\n=== DMX_Led %s — %s ===\n", FIRMWARE_VERSION, BOARD_NAME);

    config.load();
    config.print();
    leds.begin(config.data);

    CRGB*    buffers[MAX_STRIPS];
    uint16_t counts[MAX_STRIPS];
    for (uint8_t i = 0; i < MAX_STRIPS; i++) {
        buffers[i] = leds.getStrip(i).leds;
        counts[i]  = leds.getStrip(i).ledCount;   // 0 si la bande est inactive
    }
    effects.begin(buffers, counts, MAX_STRIPS);
    testEffects.begin(buffers, counts, MAX_STRIPS);

    wifiManager.begin(config.data);
    discovery.begin(config.data);
    artnet.begin(config.data, onArtNetData);
    webServer.begin(config, leds, effects, testEffects, wifiManager);

    Serial.println("[Main] Démarrage terminé");
}

// ─── Loop ─────────────────────────────────────────────────────────────────────
void loop() {
    wifiManager.loop();
    discovery.loop();
    artnet.loop();
    webServer.loop();

    for (uint8_t i = 0; i < MAX_STRIPS; i++) renderStrip(i);
    leds.show();   // attend si besoin pour respecter fpsMax

    delay(1);
}
