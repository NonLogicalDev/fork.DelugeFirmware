#pragma once
#include "model/instrument/kit.h"
#include "processing/sound/sound.h"
struct SoundDrum : Drum, Sound { SoundDrum() { type = DrumType::SOUND; } };
