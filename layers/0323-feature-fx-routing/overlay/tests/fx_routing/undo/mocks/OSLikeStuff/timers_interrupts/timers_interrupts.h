#pragma once
inline int fxUndoCriticalDepth{};
#define ENTER_CRITICAL_SECTION() do { ++fxUndoCriticalDepth; } while (0)
#define EXIT_CRITICAL_SECTION() do { --fxUndoCriticalDepth; } while (0)
