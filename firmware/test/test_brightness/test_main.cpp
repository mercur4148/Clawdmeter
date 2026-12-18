// brightness.h's pure helpers: the cycle's steps and the menu's percent.
//   pio test -d firmware -e native -f test_brightness
#include <unity.h>
#include "brightness.h"

void setUp(void) {}
void tearDown(void) {}

static void test_cycle_walks_the_steps(void) {
    TEST_ASSERT_EQUAL_UINT8(128, brightness_next_step(64));
    TEST_ASSERT_EQUAL_UINT8(200, brightness_next_step(128));
    TEST_ASSERT_EQUAL_UINT8(255, brightness_next_step(200));
    TEST_ASSERT_EQUAL_UINT8(64, brightness_next_step(255));   // wraps
}

static void test_cycle_from_a_menu_level(void) {
    TEST_ASSERT_EQUAL_UINT8(200, brightness_next_step(150));   // the next step up
    TEST_ASSERT_EQUAL_UINT8(64, brightness_next_step(13));
    TEST_ASSERT_EQUAL_UINT8(255, brightness_next_step(254));
}

static void test_percent_round_trips(void) {
    for (int pct = BRIGHTNESS_MIN_PCT; pct <= 100; pct++)
        TEST_ASSERT_EQUAL_INT(pct, brightness_pct_of_level(brightness_level_of_pct(pct)));
    TEST_ASSERT_EQUAL_UINT8(255, brightness_level_of_pct(100));
}

static void test_never_darker_than_the_floor(void) {
    TEST_ASSERT_EQUAL_UINT8(brightness_level_of_pct(BRIGHTNESS_MIN_PCT), brightness_level_of_pct(0));
    TEST_ASSERT_EQUAL_INT(BRIGHTNESS_MIN_PCT, brightness_pct_of_level(0));
    TEST_ASSERT_TRUE(brightness_level_of_pct(BRIGHTNESS_MIN_PCT) > 0);
    TEST_ASSERT_EQUAL_UINT8(255, brightness_level_of_pct(250));
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_cycle_walks_the_steps);
    RUN_TEST(test_cycle_from_a_menu_level);
    RUN_TEST(test_percent_round_trips);
    RUN_TEST(test_never_darker_than_the_floor);
    return UNITY_END();
}
