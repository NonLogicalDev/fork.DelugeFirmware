#pragma once
#include <cstdint>
enum class Error { NONE, BUG, INSUFFICIENT_RAM };
enum TimeType { BEFORE, AFTER };
class ModelStack {};
class Consequence {
public:
	enum { FX_ROUTING_CHANGE = 5 };
	virtual ~Consequence() = default;
	virtual Error revert(TimeType, ModelStack*) = 0;
	uint8_t type{};
};
