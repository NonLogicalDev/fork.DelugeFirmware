// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace deluge::gui::fx_routing {

// A second tap is eligible only after the first pad has been released. Page and
// physical pad position form the identity, so a page change cannot edit the
// unrelated pad at the same coordinates.
class PadSelection {
public:
	enum class Press { Select, Edit, Held };
	Press press(uint8_t page, uint8_t x, uint8_t row, uint16_t module) {
		if (held_) return Press::Held;
		const bool repeat = selected_ && repeatEligible_ && page == page_ && x == x_ && row == row_ && module == module_;
		page_ = page; x_ = x; row_ = row; module_ = module;
		heldX_ = x; heldRow_ = row;
		selected_ = held_ = repeatEligible_ = true;
		return repeat ? Press::Edit : Press::Select;
	}
	void release(uint8_t page, uint8_t x, uint8_t row) {
		if (held_ && page == page_ && x == heldX_ && row == heldRow_) held_ = false;
	}
	void clear() { selected_ = held_ = repeatEligible_ = false; }
	// The visual selection follows the module. The physical release stays at
	// the pressed coordinates, and the first touch after movement selects only.
	void moved(int32_t dx, int32_t dy) {
		x_ = static_cast<uint8_t>(static_cast<int32_t>(x_) + dx);
		row_ = static_cast<uint8_t>(static_cast<int32_t>(row_) + dy);
		repeatEligible_ = false;
	}
	bool held() const { return held_; }
	uint16_t heldModule() const { return module_; }
	bool selected(uint8_t page, uint8_t x, uint8_t row) const {
		return selected_ && page_ == page && x_ == x && row_ == row;
	}

private:
	uint16_t module_{};
	uint8_t page_{}, x_{}, row_{}, heldX_{}, heldRow_{};
	bool selected_{}, held_{}, repeatEligible_{};
};
} // namespace deluge::gui::fx_routing
