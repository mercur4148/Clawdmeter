// double_tap: the gesture that opens the settings menu.
//   pio test -d firmware -e native -f test_double_tap
#include <unity.h>
#include "double_tap.h"

static DoubleTap d;

void setUp(void) { double_tap_clear(&d); }
void tearDown(void) {}

// Keep `pressed` from t0 to t1 in 10 ms steps; count fires.
static int run(bool pressed, uint32_t t0, uint32_t t1, bool enabled = true) {
    int fires = 0;
    for (uint32_t t = t0; t <= t1; t += 10)
        if (double_tap_step(&d, enabled, pressed, t)) fires++;
    return fires;
}

static void test_double_tap_fires_on_second_release(void) {
    TEST_ASSERT_EQUAL(0, run(true, 0, 100));
    TEST_ASSERT_EQUAL(0, run(false, 110, 250));
    TEST_ASSERT_EQUAL(0, run(true, 260, 350));       // nothing while the finger is down
    TEST_ASSERT_EQUAL(1, run(false, 360, 360));      // the release fires
    TEST_ASSERT_EQUAL(0, run(false, 370, 1000));     // once
}

static void test_single_tap_does_nothing(void) {
    TEST_ASSERT_EQUAL(0, run(true, 0, 100));
    TEST_ASSERT_EQUAL(0, run(false, 110, 2000));
}

static void test_slow_second_tap_starts_over(void) {
    run(true, 0, 100);
    run(false, 110, 110 + DOUBLE_TAP_GAP_MAX_MS + 50);
    // Too late: this is a first tap again, so it takes one more.
    TEST_ASSERT_EQUAL(0, run(true, 600, 650));
    TEST_ASSERT_EQUAL(0, run(false, 660, 700));
    TEST_ASSERT_EQUAL(0, run(true, 710, 760));
    TEST_ASSERT_EQUAL(1, run(false, 770, 770));
}

static void test_a_tap_right_after_a_late_one_counts(void) {
    run(true, 0, 100);
    run(false, 110, 600);   // idle again
    // A new press straight after the gap counts as the first of a new pair.
    TEST_ASSERT_EQUAL(0, run(true, 610, 650));
    TEST_ASSERT_EQUAL(0, run(false, 660, 700));
    TEST_ASSERT_EQUAL(0, run(true, 710, 750));
    TEST_ASSERT_EQUAL(1, run(false, 760, 760));
}

static void test_hold_is_not_a_tap(void) {
    // First press held too long (the pairing hold, a drag): never fires.
    TEST_ASSERT_EQUAL(0, run(true, 0, DOUBLE_TAP_PRESS_MAX_MS + 100));
    TEST_ASSERT_EQUAL(0, run(false, 500, 550));
    TEST_ASSERT_EQUAL(0, run(true, 560, 600));
    TEST_ASSERT_EQUAL(0, run(false, 610, 650));   // that was a first tap, not a second
    // Tap then hold: the long second press doesn't fire on its release.
    double_tap_clear(&d);
    run(true, 0, 50);
    run(false, 60, 100);
    TEST_ASSERT_EQUAL(0, run(true, 110, 110 + DOUBLE_TAP_PRESS_MAX_MS + 50));
    TEST_ASSERT_EQUAL(0, run(false, 600, 650));
}

static void test_disabled_never_fires(void) {
    TEST_ASSERT_EQUAL(0, run(true, 0, 50, false));
    TEST_ASSERT_EQUAL(0, run(false, 60, 100, false));
    TEST_ASSERT_EQUAL(0, run(true, 110, 150, false));
    TEST_ASSERT_EQUAL(0, run(false, 160, 200, false));
}

static void test_disabled_midway_spends_the_press(void) {
    run(true, 0, 50);
    run(false, 60, 100);
    // Second press begins, then the gesture stops applying (menu opened,
    // panel asleep): the release mustn't fire, even once it applies again.
    run(true, 110, 120);
    TEST_ASSERT_EQUAL(0, run(true, 130, 140, false));
    TEST_ASSERT_EQUAL(0, run(true, 150, 160));
    TEST_ASSERT_EQUAL(0, run(false, 170, 200));
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_double_tap_fires_on_second_release);
    RUN_TEST(test_single_tap_does_nothing);
    RUN_TEST(test_slow_second_tap_starts_over);
    RUN_TEST(test_a_tap_right_after_a_late_one_counts);
    RUN_TEST(test_hold_is_not_a_tap);
    RUN_TEST(test_disabled_never_fires);
    RUN_TEST(test_disabled_midway_spends_the_press);
    return UNITY_END();
}
