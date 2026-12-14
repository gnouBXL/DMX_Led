#include "WebServer.h"
#include "../boards/Board.h"

// Page web incluse dans le firmware (board_build.embed_txtfiles)
extern const uint8_t INDEX_HTML[]     asm("_binary_data_index_html_start");
extern const uint8_t INDEX_HTML_END[] asm("_binary_data_index_html_end");

void WebServer::begin(Config& config, LedController& leds,
                      Effects& effects, Effects& testEffects, WiFiManager& wifi) {
    _config  = &config;
    _leds    = &leds;
    _effects = &effects;
    _testEffects = &testEffects;
    _wifi    = &wifi;

    _setupRoutes();
    _server.begin();
    Serial.println("[WebServer] Démarré sur port 80");
}

void WebServer::loop() {
    if (_rebootAt && (int32_t)(millis() - _rebootAt) >= 0) ESP.restart();
}

void WebServer::_setupRoutes() {
    DefaultHeaders::Instance().addHeader(
        "Access-Control-Allow-Origin", "*");
    DefaultHeaders::Instance().addHeader(
        "Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    DefaultHeaders::Instance().addHeader(
        "Access-Control-Allow-Headers", "Content-Type");
    DefaultHeaders::Instance().addHeader(
        "Access-Control-Allow-Private-Network", "true");

    _server.onNotFound([](AsyncWebServerRequest* req) {
        if (req->method() == HTTP_OPTIONS) req->send(200);
        else req->send(404, "application/json", "{\"error\":\"not found\"}");
    });

    _server.on("/api/status", HTTP_GET,
        [this](AsyncWebServerRequest* req) { _handleGetStatus(req); });

    _server.on("/api/config", HTTP_GET,
        [this](AsyncWebServerRequest* req) { _handleGetConfig(req); });

    _server.addHandler(new AsyncCallbackJsonWebHandler("/api/config",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            _handlePostConfig(req, json); }));

    _server.addHandler(new AsyncCallbackJsonWebHandler("/api/wifi",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            _handlePostWifi(req, json); }));

    _server.addHandler(new AsyncCallbackJsonWebHandler("/api/test",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            _handlePostTest(req, json); }));

    _server.addHandler(new AsyncCallbackJsonWebHandler("/api/effect",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            _handlePostEffect(req, json); }));

    _server.on("/api/reboot", HTTP_POST,
        [this](AsyncWebServerRequest* req) { _handleReboot(req); });

    _server.on("/api/power", HTTP_GET,
        [this](AsyncWebServerRequest* req) { _handleGetPower(req); });

    auto page = [](AsyncWebServerRequest* req) {
        // embed_txtfiles ajoute un zéro final, à ne pas envoyer
        req->send_P(200, "text/html; charset=utf-8", INDEX_HTML, INDEX_HTML_END - INDEX_HTML - 1);
    };
    _server.on("/", HTTP_GET, page);
    _server.on("/index.html", HTTP_GET, page);

    _server.on("/api/wifi/scan", HTTP_GET,
        [this](AsyncWebServerRequest* req) { _handleGetWifiScan(req); });
}

// ─── GET /api/status ──────────────────────────────────────────────────────────
void WebServer::_handleGetStatus(AsyncWebServerRequest* req) {
    JsonDocument doc;
    doc["name"]      = _config->data.deviceName;
    doc["ip"]        = _wifi->getIP();
    doc["rssi"]      = _wifi->getRSSI();
    doc["wifiState"] = (int)_wifi->getState();
    doc["freeHeap"]  = ESP.getFreeHeap();
    doc["uptime"]    = millis() / 1000;
    doc["firmware"]  = FIRMWARE_VERSION;
    doc["stripCount"]= _config->data.stripCount;
    doc["board"]     = BOARD_NAME;
    _writePower(doc["power"].to<JsonObject>());

    String out;
    serializeJson(doc, out);
    req->send(200, "application/json", out);
}

// ─── GET /api/power ───────────────────────────────────────────────────────────
void WebServer::_writePower(JsonObject o) {
    const PowerLimiter& p = _leds->power();
    o["estimatedMa"] = p.estimatedMa();
    o["requestedMa"] = p.requestedMa();
    o["maxTotalMa"]  = _config->data.maxTotalMa;
    o["limited"]     = p.limited();
    o["idleTooHigh"] = p.idleTooHigh();
    o["configured"]  = _config->data.powerConfigured;
    JsonArray outputs = o["outputs"].to<JsonArray>();
    for (uint8_t i = 0; i < MAX_STRIPS; i++) outputs.add(p.outputMa(i));
}

void WebServer::_handleGetPower(AsyncWebServerRequest* req) {
    JsonDocument doc;
    _writePower(doc.to<JsonObject>());
    String out;
    serializeJson(doc, out);
    req->send(200, "application/json", out);
}

// ─── GET /api/config ──────────────────────────────────────────────────────────
void WebServer::_handleGetConfig(AsyncWebServerRequest* req) {
    JsonDocument doc;

    doc["deviceName"] = _config->data.deviceName;
    doc["brightness"] = _config->data.brightness;
    doc["fpsMax"]     = _config->data.fpsMax;
    doc["timeoutMs"]  = _config->data.timeoutMs;
    doc["stripCount"] = _config->data.stripCount;
    doc["signalLoss"]      = _config->data.signalLoss;
    doc["maxTotalMa"]      = _config->data.maxTotalMa;
    doc["idleMaPerLed"]    = _config->data.idleMaPerLed;
    doc["powerConfigured"] = _config->data.powerConfigured;
    doc["board"]           = BOARD_NAME;
    JsonArray pins = doc["pins"].to<JsonArray>();
    for (uint8_t p : VALID_PINS) pins.add(p);

    JsonArray strips = doc["strips"].to<JsonArray>();

    for (uint8_t i = 0; i < MAX_STRIPS; i++) {
        StripConfig& s = _config->data.strips[i];
        JsonObject   o = strips.add<JsonObject>();

        o["index"]           = i;
        o["enabled"]         = s.enabled;
        o["pin"]             = s.pin;
        o["name"]            = s.name;
        o["ledCount"]        = s.ledCount;
        o["dmxUniverse"]     = s.dmxUniverse;
        o["dmxStartChannel"] = s.dmxStartChannel;
        o["dmxMode"]         = s.dmxMode;
        o["dmxGroupSize"]    = s.dmxGroupSize;
        o["universe2"]       = s.universe2;
        o["universe2StartCh"]= s.universe2StartCh;
        o["universe2LedStart"]=s.universe2LedStart;
        o["universeMode"]    = s.universeMode;
        o["maPerLed"]        = s.maPerLed;
        o["maxMa"]           = s.maxMa;

        // Calculs automatiques
        o["totalChannels"]   = s.totalChannels();
        o["lastChannel"]     = s.lastChannel();
        o["u2LedStartCalc"]  = s.calcUniverse2LedStart();
        o["u1Skip"]          = s.calcUniverse1Skip();
    }

    String out;
    serializeJson(doc, out);
    req->send(200, "application/json", out);
}

// ─── POST /api/config ─────────────────────────────────────────────────────────
void WebServer::_handlePostConfig(AsyncWebServerRequest* req,
                                   JsonVariant& json) {
    // Config globale
    if (json["deviceName"].is<const char*>())
        strlcpy(_config->data.deviceName,
                json["deviceName"], sizeof(_config->data.deviceName));
    if (json["brightness"].is<int>())
        _config->data.brightness = constrain((int)json["brightness"], 0, 255);
    if (json["fpsMax"].is<int>())
        _config->data.fpsMax = constrain((int)json["fpsMax"], 1, 60);
    if (json["timeoutMs"].is<int>())
        _config->data.timeoutMs = json["timeoutMs"];
    if (json["stripCount"].is<int>())
        _config->data.stripCount = constrain(
            (int)json["stripCount"], 1, MAX_STRIPS);

    if (json["signalLoss"].is<int>())
        _config->data.signalLoss = constrain((int)json["signalLoss"], 0, 2);
    if (json["idleMaPerLed"].is<int>())
        _config->data.idleMaPerLed = constrain((int)json["idleMaPerLed"], 0, 4);
    if (json["maxTotalMa"].is<int>()) {
        _config->data.maxTotalMa = constrain((int)json["maxTotalMa"], 100, 65535);
        _config->data.powerConfigured = true;
    }

    // Config des bandes
    if (json["strips"].is<JsonArray>()) {
        for (JsonVariant sv : json["strips"].as<JsonArray>()) {
            int idx = sv["index"] | -1;
            if (idx < 0 || idx >= MAX_STRIPS) continue;

            StripConfig& s = _config->data.strips[idx];

            if (sv["enabled"].is<bool>())
                s.enabled = sv["enabled"];
            if (sv["pin"].is<int>())
                s.pin = sv["pin"];
            if (sv["name"].is<const char*>())
                strlcpy(s.name, sv["name"], sizeof(s.name));
            if (sv["ledCount"].is<int>())
                s.ledCount = constrain((int)sv["ledCount"], 1, MAX_LEDS_PER_STRIP);
            if (sv["dmxUniverse"].is<int>())
                s.dmxUniverse = sv["dmxUniverse"];
            if (sv["dmxStartChannel"].is<int>())
                s.dmxStartChannel = sv["dmxStartChannel"];
            if (sv["dmxMode"].is<int>())
                s.dmxMode = sv["dmxMode"];
            if (sv["dmxGroupSize"].is<int>())
                s.dmxGroupSize = sv["dmxGroupSize"];
            if (sv["universe2"].is<int>())
                s.universe2 = sv["universe2"];
            if (sv["universe2StartCh"].is<int>())
                s.universe2StartCh = sv["universe2StartCh"];
            if (sv["universe2LedStart"].is<int>())
                s.universe2LedStart = sv["universe2LedStart"];
            if (sv["universeMode"].is<int>())
                s.universeMode = sv["universeMode"];
            if (sv["maPerLed"].is<int>())
                s.maPerLed = constrain((int)sv["maPerLed"], 5, 100);
            if (sv["maxMa"].is<int>())
                s.maxMa = constrain((int)sv["maxMa"], 0, 65535);
        }
    }

    _config->sanitize();
    _config->save();
    req->send(200, "application/json", "{\"ok\":true}");
}

// ─── POST /api/wifi ───────────────────────────────────────────────────────────
void WebServer::_handlePostWifi(AsyncWebServerRequest* req,
                                 JsonVariant& json) {
    if (!json["ssid"].is<const char*>()) {
        req->send(400, "application/json", "{\"error\":\"ssid requis\"}");
        return;
    }
    strlcpy(_config->data.wifiSSID,
            json["ssid"], sizeof(_config->data.wifiSSID));
    if (json["password"].is<const char*>())
        strlcpy(_config->data.wifiPassword,
                json["password"], sizeof(_config->data.wifiPassword));
    _config->save();
    req->send(200, "application/json", "{\"ok\":true,\"reboot\":true}");
    _scheduleReboot();
}

// ─── POST /api/test ───────────────────────────────────────────────────────────
void WebServer::_handlePostTest(AsyncWebServerRequest* req, JsonVariant& json) {
    int    stripIdx = json["strip"] | 0;
    String mode     = json["mode"]  | "color";

    if (stripIdx < 0 || stripIdx >= MAX_STRIPS) {
        req->send(400, "application/json", "{\"error\":\"strip invalide\"}");
        return;
    }

    // Les tests ont leurs propres effets : le visuel autonome n'est pas modifié.
    // Rien n'est envoyé aux LED ici, loop() s'en charge à travers le limiteur.
    if (mode == "color") {
        _testEffects->setColor(stripIdx, json["r"] | 255, json["g"] | 0, json["b"] | 0);
        _testEffects->setEffect(stripIdx, EFFECT_SOLID);
    } else if (mode == "rainbow") {
        _testEffects->setEffect(stripIdx, EFFECT_RAINBOW);
    }
    _testModePersistent[stripIdx] = (mode == "rainbow");
    _testModeTime[stripIdx]       = millis();
    _testMode[stripIdx]           = (mode == "color" || mode == "rainbow");

    req->send(200, "application/json", "{\"ok\":true}");
}

// ─── POST /api/effect ─────────────────────────────────────────────────────────
void WebServer::_handlePostEffect(AsyncWebServerRequest* req,
                                   JsonVariant& json) {
    int stripIdx = json["strip"] | 0;
    int type     = json["type"]  | 1;

    if (stripIdx >= 0 && stripIdx < MAX_STRIPS) {
        _effects->setEffect(stripIdx, (EffectType)type);
        if (json["r"].is<int>())
            _effects->setColor(stripIdx, json["r"], json["g"], json["b"]);
        if (json["speed"].is<int>())
            _effects->setSpeed(stripIdx, json["speed"]);
    }

    req->send(200, "application/json", "{\"ok\":true}");
}

// ─── POST /api/reboot ─────────────────────────────────────────────────────────
void WebServer::_handleReboot(AsyncWebServerRequest* req) {
    req->send(200, "application/json", "{\"ok\":true}");
    _scheduleReboot();
}

void WebServer::_handleGetWifiScan(AsyncWebServerRequest* req) {
    int n = WiFi.scanNetworks();
    JsonDocument doc;
    JsonArray networks = doc.to<JsonArray>();

    for (int i = 0; i < n; i++) {
        JsonObject net = networks.add<JsonObject>();
        net["ssid"]    = WiFi.SSID(i);
        net["rssi"]    = WiFi.RSSI(i);
        net["secure"]  = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
    }

    String out;
    serializeJson(doc, out);
    req->send(200, "application/json", out);

    WiFi.scanDelete();
}
