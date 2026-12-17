#pragma once
#include <vector>
struct Sound;
namespace AudioEngine {
inline bool audioRoutineLocked = false;
inline std::vector<Sound*> sounds;
}
