// SPDX-License-Identifier: GPL-3.0-or-later
// Compile the unmodified production acceptance method against bounded host stand-ins.
#include <cstdint>
#include <cstdio>

enum class PatchCableAcceptance { ALLOWED, EDITABLE, DISALLOWED };
enum class PatchSource : uint8_t { NOT_AVAILABLE, NOTE, VELOCITY, ENVELOPE_0, ENVELOPE_3, SIDECHAIN, X, LOCAL };
constexpr PatchSource kFirstLocalSource = PatchSource::LOCAL;
enum class SynthMode { SUBTRACTIVE, RINGMOD, FM };
enum class OscType { SINE, DR1 };
enum class FilterMode { OFF, ON };
constexpr bool isDrumOsc(OscType type) { return type == OscType::DR1; }
constexpr int SYNC_LEVEL_NONE = 0, LFO1_ID = 0, LFO3_ID = 1;
namespace params {
enum : uint8_t { LOCAL_VOLUME, LOCAL_OSC_A_PHASE_WIDTH, LOCAL_OSC_A_VOLUME, LOCAL_OSC_A_PITCH_ADJUST,
	LOCAL_CARRIER_0_FEEDBACK, LOCAL_OSC_B_PHASE_WIDTH, LOCAL_OSC_B_VOLUME, LOCAL_OSC_B_PITCH_ADJUST,
	LOCAL_CARRIER_1_FEEDBACK, LOCAL_NOISE_VOLUME, LOCAL_LPF_FREQ, LOCAL_LPF_MORPH, LOCAL_LPF_RESONANCE,
	LOCAL_HPF_FREQ, LOCAL_HPF_MORPH, LOCAL_HPF_RESONANCE, LOCAL_MODULATOR_0_VOLUME, LOCAL_MODULATOR_0_PITCH_ADJUST,
	LOCAL_MODULATOR_0_FEEDBACK, LOCAL_MODULATOR_1_VOLUME, LOCAL_MODULATOR_1_PITCH_ADJUST, LOCAL_MODULATOR_1_FEEDBACK,
	LOCAL_PITCH_ADJUST, FIRST_GLOBAL, GLOBAL_LFO_FREQ_1, GLOBAL_LFO_FREQ_2, GLOBAL_VOLUME_POST_FX,
	GLOBAL_VOLUME_POST_REVERB_SEND, GLOBAL_NONE };
}
struct Param { bool present = false; bool containsSomething(int32_t) const { return present; } };
struct PatchedParamSet { Param params[64]{}; };
struct ParamManager { PatchedParamSet patched{}; PatchedParamSet* getPatchedParamSet() { return &patched; } };
struct Source { OscType oscType = OscType::SINE; };
struct Sound {
	SynthMode synthMode = SynthMode::SUBTRACTIVE;
	Source sources[2]{};
	FilterMode lpfMode = FilterMode::ON, hpfMode = FilterMode::ON;
	struct { int syncLevel = SYNC_LEVEL_NONE; } lfoConfig[2];
	bool active = true, drum = false;
	bool isDrum() const { return drum; }
	SynthMode getSynthMode() const { return synthMode; }
	bool isSourceActiveEver(int, ParamManager*) const { return active; }
	bool isSourceActiveEverDisregardingMissingSample(int, ParamManager*) const { return active; }
	PatchCableAcceptance maySourcePatchToParam(PatchSource, uint8_t, ParamManager*);
};

#include "acceptance.inc"

int main() {
	Sound sound;
	ParamManager params;
	auto acceptance = [&] { return sound.maySourcePatchToParam(PatchSource::VELOCITY, params::LOCAL_CARRIER_0_FEEDBACK, &params); };
	sound.sources[0].oscType = OscType::DR1;
	if (acceptance() != PatchCableAcceptance::ALLOWED) { std::puts("active DR1 rejected"); return 2; }
	sound.drum = true;
	if (acceptance() != PatchCableAcceptance::ALLOWED
	    || sound.maySourcePatchToParam(PatchSource::NOTE, params::LOCAL_CARRIER_0_FEEDBACK, &params)
	           != PatchCableAcceptance::DISALLOWED) return 8;
	sound.drum = false;
	sound.active = false;
	if (acceptance() != PatchCableAcceptance::EDITABLE) return 3;
	sound.sources[0].oscType = OscType::SINE;
	if (acceptance() != PatchCableAcceptance::DISALLOWED) return 4;
	sound.sources[0].oscType = OscType::DR1;
	sound.synthMode = SynthMode::RINGMOD;
	if (acceptance() != PatchCableAcceptance::DISALLOWED) return 5;
	sound.synthMode = SynthMode::FM;
	sound.active = true;
	params.patched.params[params::LOCAL_CARRIER_0_FEEDBACK].present = true;
	if (acceptance() != PatchCableAcceptance::ALLOWED) return 6;
	params.patched.params[params::LOCAL_CARRIER_0_FEEDBACK].present = false;
	if (acceptance() != PatchCableAcceptance::EDITABLE) return 7;
	std::puts("DR1 Color acceptance: active, inactive, non-DR1, ringmod and FM pass");
}
