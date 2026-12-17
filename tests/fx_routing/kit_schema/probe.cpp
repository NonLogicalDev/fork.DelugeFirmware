// SPDX-License-Identifier: GPL-3.0-or-later
// Exercise the current Kit aggregation method with bounded Drum stand-ins.
#include "model/song/project_compatibility.h"
#include "storage/local_schema_choke.h"
#include <cstdint>
#include <cstdio>

using deluge::project_compatibility::LocalSaveSchema;
enum class DrumType { SOUND, MIDI, GATE };
struct Drum {
	DrumType type;
	Drum* next{};
};
struct SoundDrum : Drum {
	uint8_t chokeGroup{};
	LocalSaveSchema schema{LocalSaveSchema::NONE};
	LocalSaveSchema requiredSoundSaveSchema() const { return schema; }
};
struct Kit {
	Drum* firstDrum{};
	LocalSaveSchema requiredSaveSchema() const;
};

#include "kit-schema.inc"

int main() {
	Kit kit{};
	if (kit.requiredSaveSchema() != LocalSaveSchema::NONE) return 1;
	SoundDrum normal{{DrumType::SOUND}, 1, LocalSaveSchema::NONE};
	SoundDrum grouped{{DrumType::SOUND}, 2, LocalSaveSchema::NONE};
	SoundDrum routed{{DrumType::SOUND}, 1, LocalSaveSchema::SOUND_FX_ROUTING};
	Drum midi{DrumType::MIDI}, gate{DrumType::GATE};
	kit.firstDrum = &normal;
	if (kit.requiredSaveSchema() != LocalSaveSchema::NONE) return 2;
	normal.next = &grouped;
	if (kit.requiredSaveSchema() != LocalSaveSchema::CHOKE_GROUPS) return 3;
	grouped.next = &midi;
	midi.next = &routed;
	routed.next = &gate;
	if (kit.requiredSaveSchema() != LocalSaveSchema::SOUND_FX_ROUTING) {
		std::puts("Kit lost its Sound row routing schema");
		return 4;
	}
	// Moving a non-Sound row or changing the first Sound row must not hide the maximum requirement.
	kit.firstDrum = &midi;
	gate.next = &normal;
	normal.next = &grouped;
	grouped.next = nullptr;
	if (kit.requiredSaveSchema() != LocalSaveSchema::SOUND_FX_ROUTING) return 5;
	routed.schema = LocalSaveSchema::NONE;
	if (kit.requiredSaveSchema() != LocalSaveSchema::CHOKE_GROUPS) return 6;
	grouped.chokeGroup = 1;
	if (kit.requiredSaveSchema() != LocalSaveSchema::NONE) return 7;
	std::puts("Kit schema: Sound rows aggregate routing and choke requirements; MIDI/Gate rows are ignored");
}
