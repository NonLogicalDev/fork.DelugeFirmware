#include <cstdio>
#include <cstdlib>
#include "util/d_string.h"
// Simulate failure while the Song creates the destination Output.
Error String::concatenateInt(int32_t, int32_t) { return Error::INSUFFICIENT_RAM; }
void String::set(String const*) {}
extern "C" [[noreturn]] void unexpectedOutputConsequence() __asm__("__ZN26ConsequenceOutputExistenceC1EP6Output19ExistenceChangeType");
extern "C" [[noreturn]] void unexpectedOutputConsequence() { std::fputs("unexpected recording continuation\n", stderr); std::abort(); }
extern "C" [[noreturn]] void unexpectedRecordConsequence() __asm__("__ZN32ConsequenceClipBeginLinearRecordC1EP4Clip");
extern "C" [[noreturn]] void unexpectedRecordConsequence() { std::fputs("unexpected recording continuation\n", stderr); std::abort(); }
