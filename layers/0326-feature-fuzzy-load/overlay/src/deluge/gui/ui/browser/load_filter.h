#pragma once

#include <string_view>

class LoadFilter {
public:
	bool empty() const { return size_ == 0; }
	void clear() { text_[size_ = 0] = 0; }
	const char* text() const { return text_; }

	bool edit(char key) {
		if (!key) {
			clear();
		}
		else if (key == '\b') {
			if (empty()) {
				return false;
			}
			text_[--size_] = 0;
		}
		else {
			if (size_ == sizeof(text_) - 1) {
				return false;
			}
			text_[size_++] = key;
			text_[size_] = 0;
		}
		return true;
	}

	bool matches(std::string_view name, bool hasExtension) const {
		if (empty()) {
			return true;
		}
		if (hasExtension) {
			name = name.substr(0, name.rfind('.'));
		}
		unsigned pos = 0;
		for (char c : name) {
			if (upper(c) == upper(text_[pos]) && ++pos == size_) {
				return true;
			}
		}
		return false;
	}

private:
	static char upper(char c) { return c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c; }
	unsigned size_ = 0;
	char text_[33]{};
};
