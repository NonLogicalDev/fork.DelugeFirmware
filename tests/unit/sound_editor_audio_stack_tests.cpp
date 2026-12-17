#include "CppUTest/TestHarness.h"
#include "gui/ui/sound_editor_model_stack_policy.h"

TEST_GROUP(SoundEditorAudioStack) {};

TEST(SoundEditorAudioStack, OnlyAnExistingAudioClipUsesAudioOutputStack) {
	CHECK(soundEditorUsesAudioClipModelStack(true, true));
	CHECK(!soundEditorUsesAudioClipModelStack(true, false));
	CHECK(!soundEditorUsesAudioClipModelStack(false, false));
	CHECK(!soundEditorUsesAudioClipModelStack(false, true));
}
