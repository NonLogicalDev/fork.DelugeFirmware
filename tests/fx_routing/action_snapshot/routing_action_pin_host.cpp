// SPDX-License-Identifier: GPL-3.0-or-later
// The runner inserts the three scratch ActionLogger lifetime methods here.
#include <cassert>
#include <cstdint>
#include <new>

struct Song {};
struct Consequence {
	enum { FX_ROUTING_CHANGE = 5 };
	int type = FX_ROUTING_CHANGE;
	Consequence* next = nullptr;
};
static int criticalDepth;
static int destroyed;
static int deallocated;
static void (*duringDestruction)();
void ENTER_CRITICAL_SECTION() { ++criticalDepth; }
void EXIT_CRITICAL_SECTION() { assert(criticalDepth); --criticalDepth; }
struct Action {
	Consequence* firstConsequence;
	void prepareForDestruction(int32_t, Song* song) {
		assert(criticalDepth == 0);
		assert(song == nullptr);
		++destroyed;
		if (duringDestruction) { auto callback = duringDestruction; duringDestruction = nullptr; callback(); }
	}
};
void delugeDealloc(void* ptr) { assert(!criticalDepth); ++deallocated; ::operator delete(ptr); }
struct ActionLogger {
	bool pinRoutingActionLocked(Action* action);
	void destroyOrRetireAction(Action* action, int32_t queue, Song* song);
	void releaseRoutingActionPin();
	Action* pinnedRoutingAction_{};
	bool pinnedRoutingActionRetired_{};
	int32_t pinnedRoutingActionQueue_{};
};
// PIN_BODY
// END_PIN_BODY

static ActionLogger* logger;
static void reenterRelease() { logger->releaseRoutingActionPin(); }
int main() {
	ActionLogger object;
	logger = &object;
	Consequence consequence;
	auto* action = new Action{&consequence};
	ENTER_CRITICAL_SECTION();
	assert(object.pinRoutingActionLocked(action));
	assert(!object.pinRoutingActionLocked(action));
	EXIT_CRITICAL_SECTION();
	Song originalSong;
	object.destroyOrRetireAction(action, 1, &originalSong);
	assert(destroyed == 0 && deallocated == 0);
	duringDestruction = reenterRelease;
	object.releaseRoutingActionPin();
	assert(destroyed == 1 && deallocated == 1 && criticalDepth == 0);
	object.releaseRoutingActionPin();
	assert(destroyed == 1 && deallocated == 1);
	Consequence nonRouting{0, nullptr};
	Action wrong{&nonRouting};
	ENTER_CRITICAL_SECTION();
	assert(!object.pinRoutingActionLocked(&wrong));
	consequence.next = &nonRouting;
	Action multiple{&consequence};
	assert(!object.pinRoutingActionLocked(&multiple));
	EXIT_CRITICAL_SECTION();
}
