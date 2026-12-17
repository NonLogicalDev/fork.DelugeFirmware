#include "CppUTest/TestHarness.h"
#include "gui/ui/scale_menu_policy.h"

TEST_GROUP(ScaleMenu){};

TEST(ScaleMenu, ExcludedPressAndReleasePassThrough) {
	ScaleMenuGesture gesture;
	CHECK(gesture.handle(true, false, false) == ScaleMenuGesture::Result::PASS);
	CHECK(gesture.handle(false, true, false) == ScaleMenuGesture::Result::PASS);
}

TEST(ScaleMenu, OwnsReleaseAfterShiftReleaseOrMenuClosure) {
	ScaleMenuGesture gesture;
	CHECK(gesture.handle(true, true, false) == ScaleMenuGesture::Result::OPEN);
	// Eligibility is now false because Shift was released or the originating view changed.
	CHECK(gesture.handle(false, false, false) == ScaleMenuGesture::Result::CONSUME);
	CHECK(gesture.handle(false, false, false) == ScaleMenuGesture::Result::PASS);
	CHECK(gesture.handle(true, true, false) == ScaleMenuGesture::Result::OPEN);
}

TEST(ScaleMenu, RepeatedDownDoesNotReopenMenu) {
	ScaleMenuGesture gesture;
	CHECK(gesture.handle(true, true, false) == ScaleMenuGesture::Result::OPEN);
	CHECK(gesture.handle(true, true, false) == ScaleMenuGesture::Result::CONSUME);
	CHECK(gesture.handle(false, true, false) == ScaleMenuGesture::Result::CONSUME);
}

TEST(ScaleMenu, CardRoutineDefersBeforeTakingOwnership) {
	ScaleMenuGesture gesture;
	CHECK(gesture.handle(true, true, true) == ScaleMenuGesture::Result::DEFER);
	CHECK(gesture.handle(true, true, false) == ScaleMenuGesture::Result::OPEN);
	CHECK(gesture.handle(false, false, true) == ScaleMenuGesture::Result::CONSUME);
}

TEST(ScaleMenu, UnavailableModesAreSkippedInBothDirections) {
	std::bitset<NUM_ALL_SCALES> available;
	available[MAJOR_SCALE] = true;
	available[DORIAN_SCALE] = true;
	available[USER_SCALE] = true;
	CHECK_EQUAL(DORIAN_SCALE, stepScaleMenuMode(MAJOR_SCALE, 1, available));
	CHECK_EQUAL(USER_SCALE, stepScaleMenuMode(MAJOR_SCALE, -1, available));
	CHECK_EQUAL(MAJOR_SCALE, stepScaleMenuMode(USER_SCALE, 1, available));
	CHECK_EQUAL(USER_SCALE, stepScaleMenuMode(MAJOR_SCALE, 2, available));
}

TEST(ScaleMenu, NoAvailableModeAndZeroMovementPreserveCurrentState) {
	std::bitset<NUM_ALL_SCALES> available;
	CHECK_EQUAL(USER_SCALE, stepScaleMenuMode(USER_SCALE, 10, available));
	available[MAJOR_SCALE] = true;
	CHECK_EQUAL(USER_SCALE, stepScaleMenuMode(USER_SCALE, 0, available));
	CHECK_EQUAL(MAJOR_SCALE, stepScaleMenuMode(MAJOR_SCALE, -128, available));
}

TEST(ScaleMenu, UnlistedCustomModeEntersAvailableListPredictably) {
	std::bitset<NUM_ALL_SCALES> available;
	available[MAJOR_SCALE] = true;
	available[DORIAN_SCALE] = true;
	CHECK_EQUAL(MAJOR_SCALE, stepScaleMenuMode(NO_SCALE, 1, available));
	CHECK_EQUAL(DORIAN_SCALE, stepScaleMenuMode(NO_SCALE, -1, available));
}

TEST(ScaleMenu, MajorModesIncludeMajorMinorAndEveryDiatonicMode) {
	for (Scale scale :
	     {MAJOR_SCALE, MINOR_SCALE, DORIAN_SCALE, PHRYGIAN_SCALE, LYDIAN_SCALE, MIXOLYDIAN_SCALE, LOCRIAN_SCALE}) {
		CHECK(scaleMenuFilterIncludes(ScaleMenuFilter::MODES, scale));
	}
	CHECK_FALSE(scaleMenuFilterIncludes(ScaleMenuFilter::MODES, MELODIC_MINOR_SCALE));
	CHECK_FALSE(scaleMenuFilterIncludes(ScaleMenuFilter::MODES, USER_SCALE));
}

TEST(ScaleMenu, FiltersPartitionPresetScalesAndKeepUserSeparate) {
	for (int i = 0; i < NUM_PRESET_SCALES; ++i) {
		const auto scale = static_cast<Scale>(i);
		int groups = 0;
		for (auto filter : {ScaleMenuFilter::MODES, ScaleMenuFilter::OTHER_SEVEN, ScaleMenuFilter::SIX_NOTE,
		                    ScaleMenuFilter::FIVE_NOTE, ScaleMenuFilter::USER}) {
			groups += scaleMenuFilterIncludes(filter, scale);
		}
		CHECK_EQUAL(1, groups);
		CHECK(scaleMenuFilterIncludes(ScaleMenuFilter::ALL, scale));
	}
	CHECK(scaleMenuFilterIncludes(ScaleMenuFilter::USER, USER_SCALE));
	CHECK(scaleMenuFilterIncludes(ScaleMenuFilter::ALL, USER_SCALE));
	CHECK_FALSE(scaleMenuFilterIncludes(ScaleMenuFilter::ALL, NO_SCALE));
}

TEST(ScaleMenu, FilteredCandidatesRespectDisabledScalesAndEmptyFilters) {
	std::bitset<NUM_ALL_SCALES> enabled;
	enabled[MAJOR_SCALE] = true;
	enabled[MINOR_SCALE] = true;
	enabled[HARMONIC_MINOR_SCALE] = true;
	std::bitset<NUM_ALL_SCALES> modes;
	for (int i = 0; i < NUM_ALL_SCALES; ++i) {
		modes[i] = enabled[i] && scaleMenuFilterIncludes(ScaleMenuFilter::MODES, static_cast<Scale>(i));
	}
	CHECK_EQUAL(MINOR_SCALE, stepScaleMenuMode(MAJOR_SCALE, 1, modes));
	CHECK_EQUAL(MAJOR_SCALE, stepScaleMenuMode(MINOR_SCALE, 1, modes));
	modes.reset();
	CHECK_EQUAL(HARMONIC_MINOR_SCALE, stepScaleMenuMode(HARMONIC_MINOR_SCALE, 1, modes));
}

TEST(ScaleMenu, FilterWrapsAndDoesNotRequireReleasingPads) {
	CHECK(stepScaleMenuFilter(ScaleMenuFilter::ALL, -1) == ScaleMenuFilter::USER);
	CHECK(stepScaleMenuFilter(ScaleMenuFilter::USER, 1) == ScaleMenuFilter::ALL);
	CHECK(stepScaleMenuFilter(ScaleMenuFilter::ALL, -128) == ScaleMenuFilter::FIVE_NOTE);
	CHECK(scaleMenuNeedsReleasedPads(0));
	CHECK(scaleMenuNeedsReleasedPads(1));
	CHECK_FALSE(scaleMenuNeedsReleasedPads(2));
}
