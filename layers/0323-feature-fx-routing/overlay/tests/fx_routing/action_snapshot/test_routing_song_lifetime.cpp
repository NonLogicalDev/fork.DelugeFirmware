// SPDX-License-Identifier: GPL-3.0-or-later
#include "model/action/routing_song_lifetime.h"
#include <cassert>

int main() {
	RoutingSongLifetime lifetime;
	int first, second, allocation;
	assert(!lifetime.pinLocked(nullptr));
	assert(lifetime.pinLocked(&first));
	assert(lifetime.pinLocked(&first));
	assert(!lifetime.pinLocked(&second));
	assert(lifetime.retireLocked(&second, &allocation) == RoutingSongLifetime::Retirement::Immediate);
	assert(lifetime.retireLocked(&first, &allocation) == RoutingSongLifetime::Retirement::Deferred);
	assert(!lifetime.pinLocked(&first));
	assert(lifetime.retireLocked(&first, &allocation) == RoutingSongLifetime::Retirement::AlreadyDeferred);
	assert(!lifetime.unpinLocked(&second).song);
	assert(!lifetime.unpinLocked(&first).song);
	const auto retired = lifetime.unpinLocked(&first);
	assert(retired.song == &first && retired.allocation == &allocation);
	assert(!lifetime.activeLocked());
	// Claiming happened before destruction, so nested cleanup cannot claim it twice.
	assert(!lifetime.unpinLocked(&first).song);
	assert(lifetime.pinLocked(&second));
	assert(!lifetime.unpinLocked(&second).song);
	assert(!lifetime.activeLocked());
}
