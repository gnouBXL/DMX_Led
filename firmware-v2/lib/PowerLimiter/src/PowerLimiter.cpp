#include "PowerLimiter.h"
#include <math.h>

uint8_t PowerLimiter::update(const PowerOutput* outputs, size_t count,
                             uint32_t totalLimitMa, uint8_t idleMaPerLed,
                             uint8_t brightness, uint32_t nowMs) {
    if (count > MAX_OUTPUTS) count = MAX_OUTPUTS;

    float idle[MAX_OUTPUTS]    = {0};
    float dynamic[MAX_OUTPUTS] = {0};
    float idleTotal = 0, dynamicTotal = 0, target = 1.0f;
    _idleTooHigh = false;

    // Part du courant encore disponible pour la lumière, une fois le repos payé
    auto applyLimit = [&](float limit, float idleMa, float dynamicMa) {
        const float room = limit - idleMa;
        if (room <= 0) {
            _idleTooHigh = true;
            target = 0;
        } else if (dynamicMa > room) {
            target = fminf(target, room / dynamicMa);
        }
    };

    for (size_t i = 0; i < count; i++) {
        const PowerOutput& o = outputs[i];
        if (o.ledCount == 0) continue;
        const float span = o.maPerLed > idleMaPerLed ? o.maPerLed - idleMaPerLed : 0;
        idle[i]    = (float)o.ledCount * idleMaPerLed;
        dynamic[i] = o.sumRgb / 765.0f * span * brightness / 255.0f;
        idleTotal    += idle[i];
        dynamicTotal += dynamic[i];
        if (o.limitMa > 0) applyLimit(o.limitMa, idle[i], dynamic[i]);
    }
    if (idleTotal > 0) applyLimit(totalLimitMa, idleTotal, dynamicTotal);
    _limited = target < 1.0f;

    uint32_t elapsed = _started ? nowMs - _lastMs : 0;
    if (elapsed > MAX_STEP_MS) elapsed = MAX_STEP_MS;
    _started = true;
    _lastMs  = nowMs;
    _gain = fminf(target, _gain + elapsed / 1000.0f * RELEASE_PER_S);

    // Arrondi vers le bas : jamais au-dessus de la limite
    const uint8_t out = (uint8_t)(brightness * _gain);
    const float applied = brightness ? (float)out / brightness : 0;

    for (size_t i = 0; i < MAX_OUTPUTS; i++)
        _output[i] = (uint32_t)lroundf(idle[i] + dynamic[i] * applied);
    _requested = (uint32_t)lroundf(idleTotal + dynamicTotal);
    _estimated = (uint32_t)lroundf(idleTotal + dynamicTotal * applied);
    return out;
}
