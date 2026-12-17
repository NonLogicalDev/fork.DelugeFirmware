// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <string_view>
#include <vector>
namespace deluge {
template<typename T> using vector = std::vector<T>;
namespace gui::menu_item {
class Selection {
public:
	enum class OptType { FULL, SHORT };
	virtual ~Selection() = default;
	virtual void readCurrentValue() = 0;
	virtual void writeCurrentValue() = 0;
	virtual vector<std::string_view> getOptions(OptType) = 0;
	void setValue(int32_t v) { value_ = v; }
	int32_t getValue() const { return value_; }
private:
	int32_t value_{};
};
}}
