#pragma once
// Limiteur de courant par estimation. C++ pur, sans Arduino : testé sur ordinateur.
//
// Modèle pour chaque sortie :
//   courant = nb LED x repos + somme(R+G+B) / 765 x (max par LED - repos) x luminosité
//
// C'est une ESTIMATION : elle ne remplace ni un fusible ni une alimentation adaptée.
#include <stddef.h>
#include <stdint.h>

struct PowerOutput {
    uint32_t sumRgb   = 0;   // somme des R+G+B de toutes les LED de la sortie
    uint16_t ledCount = 0;   // 0 = sortie inactive
    uint16_t maPerLed = 60;  // une LED en blanc, pleine puissance
    uint32_t limitMa  = 0;   // limite propre à la sortie, 0 = aucune
};

class PowerLimiter {
public:
    static const size_t MAX_OUTPUTS = 8;

    // Luminosité (0-255) à appliquer à TOUTES les sorties pour cette image.
    // Baisse immédiate, remontée progressive. Le gain part de 0 : démarrage en douceur.
    uint8_t update(const PowerOutput* outputs, size_t count,
                   uint32_t totalLimitMa, uint8_t idleMaPerLed,
                   uint8_t brightness, uint32_t nowMs);

    uint32_t requestedMa() const { return _requested; }  // sans limiteur
    uint32_t estimatedMa() const { return _estimated; }  // réellement envoyé
    uint32_t outputMa(size_t i) const { return i < MAX_OUTPUTS ? _output[i] : 0; }
    bool     limited() const { return _limited; }        // une limite est dépassée
    bool     idleTooHigh() const { return _idleTooHigh; } // le repos seul dépasse une limite

private:
    static constexpr float RELEASE_PER_S = 1.0f;  // de 0 à 100 % en 1 s
    static const uint32_t  MAX_STEP_MS   = 100;

    float    _gain        = 0.0f;
    uint32_t _lastMs      = 0;
    bool     _started     = false;
    uint32_t _requested   = 0;
    uint32_t _estimated   = 0;
    uint32_t _output[MAX_OUTPUTS] = {0};
    bool     _limited     = false;
    bool     _idleTooHigh = false;
};
