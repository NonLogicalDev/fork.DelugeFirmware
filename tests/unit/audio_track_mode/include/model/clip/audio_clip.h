// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
struct AudioOutput;
struct AudioClip { AudioOutput* output; };
extern AudioClip* testAudioClip;
inline AudioClip* getCurrentAudioClip() { return testAudioClip; }
