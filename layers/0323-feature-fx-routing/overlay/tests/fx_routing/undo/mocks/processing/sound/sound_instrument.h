#pragma once
#include "processing/audio_output.h"
#include "processing/sound/sound.h"
struct SoundInstrument : Sound, Output { SoundInstrument() { type = OutputType::SYNTH; } };
