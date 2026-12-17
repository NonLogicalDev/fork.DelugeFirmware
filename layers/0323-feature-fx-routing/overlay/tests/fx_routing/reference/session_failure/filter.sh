#!/bin/sh
set -eu
out=$1
ref=$2
# Drop only the deliberate playback traps replaced by linked production
# Action/ActionLogger methods and the typed root-UI stand-in.
sed -e '/public_fail_13()/d' -e '/public_fail_31()/d' -e '/public_fail_32()/d' -e '/public_fail_35()/d' -e '/public_fail_36()/d' \
  -e '/ClipArray::ensureEnoughSpaceAllocated/d' "$out/editor-clip-traps.cpp" > "$out/real-logger-clip-traps.cpp"
sed -e '/monitor_fail_5()/d' -e '/monitor_fail_6()/d' -e '/monitor_fail_7()/d' -e '/monitor_fail_16()/d' -e '/monitor_fail_19()/d' \
  -e '/monitor_fail_20()/d' -e '/monitor_fail_21()/d' \
  "$out/editor-extra-traps.cpp" > "$out/real-logger-extra-traps.cpp"
sed '/track_fail_2()/d' "$out/editor-l10n-traps.cpp" > "$out/real-logger-l10n-traps.cpp"
sed -e '/fail_service_6()/d' -e '/fail_service_10()/d' -e '/fail_service_11()/d' \
  -e '/fail_service_26()/d' -e '/fail_service_27()/d' -e '/fail_service_28()/d' \
  "$ref/monitor/traps.cpp" > "$out/real-logger-traps.cpp"
# The deterministic reuse hook retains only explicitly named test allocations;
# all other frees and allocations retain the playback fixture's behavior.
sed -e '1i\
extern "C" void fxFixtureDealloc(void*);\
' -e 's/++fx_test_deallocations; std::free(p);/++fx_test_deallocations; fxFixtureDealloc(p);/' \
  "$ref/real_fx/runtime.cpp" > "$out/real-logger-runtime.cpp"
sed -e '1i\
extern void* fxFixtureAlloc(unsigned int);\
' -e 's/? nullptr : std::calloc(1, n)/? nullptr : fxFixtureAlloc(n)/' \
  "$ref/real_fx/mocks/memory/general_memory_allocator.h" > "$out/real-logger-allocator-source.h"
sed \
  -e 's|"$out/editor-clip-traps.cpp"|"$out/real-logger-clip-traps.cpp"|' \
  -e 's|"$out/editor-extra-traps.cpp"|"$out/real-logger-extra-traps.cpp"|' \
  -e 's|"$out/editor-l10n-traps.cpp"|"$out/real-logger-l10n-traps.cpp"|' \
  -e 's|"$ref/monitor/traps.cpp"|"$out/real-logger-traps.cpp"|' \
  -e 's|"$ref/real_fx/runtime.cpp"|"$out/real-logger-runtime.cpp"|' \
  -e 's|"$ref/real_fx/mocks/memory/general_memory_allocator.h"|"$out/real-logger-allocator-source.h"|' \
  -e 's|src/deluge/modulation/params/param_manager.cpp|"$audio/modulation/params/param_manager.cpp"|' \
  "$out/runner.sh" > "$out/real-logger-link.sh"
