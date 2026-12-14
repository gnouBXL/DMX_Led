#include <unity.h>
#include "PowerLimiter.h"

void setUp() {}
void tearDown() {}

static PowerOutput strip(uint16_t leds, uint8_t level, uint16_t ma = 60, uint32_t limit = 0) {
    PowerOutput o;
    o.ledCount = leds;
    o.sumRgb   = (uint32_t)leds * level * 3;
    o.maPerLed = ma;
    o.limitMa  = limit;
    return o;
}

// Laisse passer le démarrage progressif
static uint8_t settle(PowerLimiter& p, const PowerOutput* o, size_t n, uint32_t limit,
                      uint8_t brightness = 255, uint8_t idle = 1) {
    uint8_t out = 0;
    for (uint32_t t = 0; t <= 2000; t += 25) out = p.update(o, n, limit, idle, brightness, t);
    return out;
}

void test_under_limit_is_untouched() {
    PowerLimiter p;
    PowerOutput o[] = {strip(10, 255)};
    TEST_ASSERT_EQUAL_UINT8(255, settle(p, o, 1, 2000));
    TEST_ASSERT_EQUAL_UINT32(600, p.estimatedMa());
    TEST_ASSERT_FALSE(p.limited());
}

void test_total_never_exceeded() {
    for (uint32_t limit = 400; limit <= 20000; limit += 137) {
        for (int level = 5; level <= 255; level += 50) {
            PowerLimiter p;
            PowerOutput o[] = {strip(300, level), strip(0, 0), strip(50, 255)};
            settle(p, o, 3, limit);
            TEST_ASSERT_LESS_OR_EQUAL_UINT32(limit, p.estimatedMa());
        }
    }
}

void test_output_limit_applies_to_all() {
    PowerLimiter p;
    PowerOutput o[] = {strip(100, 255, 60, 1000), strip(10, 255)};
    const uint8_t out = settle(p, o, 2, 20000);
    TEST_ASSERT_LESS_THAN_UINT8(255, out);
    TEST_ASSERT_TRUE(p.limited());
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(1000, p.outputMa(0));
    TEST_ASSERT_LESS_THAN_UINT32(600, p.outputMa(1));  // même facteur partout
}

void test_soft_start() {
    PowerLimiter p;
    PowerOutput o[] = {strip(10, 255)};
    TEST_ASSERT_EQUAL_UINT8(0, p.update(o, 1, 2000, 1, 255, 5000));
    TEST_ASSERT_UINT8_WITHIN(2, 25, p.update(o, 1, 2000, 1, 255, 5100));
}

void test_drop_is_immediate_and_release_is_slow() {
    PowerLimiter p;
    PowerOutput dark[]  = {strip(100, 10)};
    PowerOutput white[] = {strip(100, 255)};
    TEST_ASSERT_EQUAL_UINT8(255, settle(p, dark, 1, 1000));
    const uint8_t low = p.update(white, 1, 1000, 1, 255, 2025);
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(1000, p.estimatedMa());
    const uint8_t next = p.update(dark, 1, 1000, 1, 255, 2050);
    TEST_ASSERT_GREATER_THAN_UINT8(low, next);
    TEST_ASSERT_LESS_THAN_UINT8(low + 10, next);
}

void test_idle_over_limit_goes_dark() {
    PowerLimiter p;
    PowerOutput o[] = {strip(600, 255)};
    TEST_ASSERT_EQUAL_UINT8(0, settle(p, o, 1, 500));
    TEST_ASSERT_TRUE(p.idleTooHigh());
    TEST_ASSERT_EQUAL_UINT32(600, p.estimatedMa());
}

void test_user_brightness_counts() {
    PowerLimiter p;
    PowerOutput o[] = {strip(100, 255)};
    TEST_ASSERT_EQUAL_UINT8(51, settle(p, o, 1, 2000, 51));
    TEST_ASSERT_UINT32_WITHIN(2, 1280, p.estimatedMa());
}

void test_no_output_and_clock_wrap() {
    PowerLimiter p;
    settle(p, nullptr, 0, 500);
    TEST_ASSERT_EQUAL_UINT32(0, p.estimatedMa());
    PowerLimiter w;
    PowerOutput o[] = {strip(10, 255)};
    w.update(o, 1, 2000, 1, 255, 0xFFFFFFF0u);
    TEST_ASSERT_UINT8_WITHIN(2, 8, w.update(o, 1, 2000, 1, 255, 0x10u));  // 32 ms plus tard
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_under_limit_is_untouched);
    RUN_TEST(test_total_never_exceeded);
    RUN_TEST(test_output_limit_applies_to_all);
    RUN_TEST(test_soft_start);
    RUN_TEST(test_drop_is_immediate_and_release_is_slow);
    RUN_TEST(test_idle_over_limit_goes_dark);
    RUN_TEST(test_user_brightness_counts);
    RUN_TEST(test_no_output_and_clock_wrap);
    return UNITY_END();
}
