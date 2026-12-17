// SPDX-License-Identifier: GPL-3.0-or-later
// Run with: c++ -std=c++20 -Isrc/deluge tests/live_recording/lifecycle.cpp -o live-record-test
#include "gui/note_input_recording.h"
#include <cassert>

using deluge::gui::note_input::RecordingLifecycle;
using deluge::gui::note_input::RecordingTransition;

int main() {
	RecordingLifecycle<8> notes;
	// A normal pad held before Record may become a recorded note without a second note-on gesture.
	assert(notes.noteOn(1, false) == RecordingTransition::NOTE_ON);
	assert(notes.isActive(1) && !notes.hasRecordedNoteOn(1));
	assert(notes.needsRecordingBoundary(1, true));
	assert(!notes.needsRecordingBoundary(1, false));
	notes.noteOnRecordingResult(1, true);
	assert(!notes.needsRecordingBoundary(1, true));
	assert(notes.needsRecordingBoundary(1, false));
	assert(notes.noteOff(1) == RecordingTransition::NOTE_OFF);

	// Stopping recording finalizes the recorded note without ending the physical gesture.
	notes.noteOn(2, false);
	notes.noteOnRecordingResult(2, true);
	notes.clearRecordedNoteOn(2);
	assert(notes.isActive(2));
	assert(notes.needsRecordingBoundary(2, true));
	notes.noteOnRecordingResult(2, true); // Record can be started again while the same pad stays down.
	assert(notes.noteOff(2) == RecordingTransition::NOTE_OFF);
	notes.noteOn(2, false);
	notes.noteOnRecordingResult(2, true);
	notes.clearRecordedNoteOn(2);
	assert(notes.noteOff(2) == RecordingTransition::SUPPRESS);

	// Preview-only notes can never acquire a recorded note, even across Record presses.
	notes.noteOn(3, true);
	assert(!notes.needsRecordingBoundary(3, true));
	assert(!notes.needsRecordingBoundary(3, false));
	notes.noteOnRecordingResult(3, true);
	assert(notes.isPreviewOnly(3) && !notes.hasRecordedNoteOn(3));
	assert(notes.noteOff(3) == RecordingTransition::SUPPRESS);
	// A rejected insertion must not claim the matching release or end an existing note.
	notes.noteOn(6, false);
	notes.noteOnRecordingResult(6, false);
	assert(!notes.needsRecordingBoundary(6, false));
	assert(notes.noteOff(6) == RecordingTransition::SUPPRESS);

	// Independent notes retain their own state across the recording boundary.
	notes.noteOn(4, false);
	notes.noteOn(5, false);
	assert(!notes.needsRecordingBoundary(7, true));
	notes.noteOnRecordingResult(4, true);
	assert(notes.noteOff(5) == RecordingTransition::SUPPRESS);
	assert(notes.noteOff(4) == RecordingTransition::NOTE_OFF);
}
