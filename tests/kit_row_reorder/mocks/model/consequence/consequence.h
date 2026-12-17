#pragma once
#include <cstdint>
enum class Error { NONE, BUG };
enum TimeType { BEFORE, AFTER };
class ModelStack;
class Consequence {
public:
	virtual ~Consequence() = default;
	virtual Error revert(TimeType, ModelStack*) = 0;
};
