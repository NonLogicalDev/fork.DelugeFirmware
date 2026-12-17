#pragma once
#include "processing/audio_output.h"
struct Song { Output* firstOutput{}; };
extern Song* currentSong;
