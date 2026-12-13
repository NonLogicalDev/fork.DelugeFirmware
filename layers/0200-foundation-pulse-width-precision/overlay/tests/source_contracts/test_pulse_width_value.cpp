#include "gui/menu_item/osc/pulse_width_value.h"
#include <cassert>
#include <cstdint>
using namespace deluge::gui::menu_item::osc;
int main() {
	assert(pulseWidthHundredths(0) == 0);
	assert(pulseWidthHundredths(INT32_MAX) == 5000);
	assert(stepPulseWidth(0, -1, true) == 0);
	assert(stepPulseWidth(INT32_MAX, 1, false) == INT32_MAX);
	assert(stepPulseWidth(123456789, 0, true) == 123456789);
	assert(stepPulseWidth(123456789, 1, true) - 123456789 == 429496);
	assert(stepPulseWidth(123456789, 1, false) - 123456789 == 42949672);
	assert(stepPulseWidth(INT32_MAX - 10, INT32_MAX, false) == INT32_MAX);
	assert(stepPulseWidth(10, INT32_MIN, false) == 0);
}
