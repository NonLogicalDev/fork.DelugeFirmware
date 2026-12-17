// SPDX-License-Identifier: GPL-3.0-or-later
#include "gui/menu_item/runtime_feature/fx_toggle.h"
#include "memory/general_memory_allocator.h"
#include "model/settings/runtime_feature_settings.h"
#include "model/song/song.h"
#include "OSLikeStuff/timers_interrupts/timers_interrupts.h"
#include "processing/audio_output.h"
#include "processing/engines/audio_engine.h"
#include "processing/fx_routing/sound_routing_owner.h"
#include "processing/sound/sound.h"
#include "processing/fx_routing/audio_routing_owner.h"
#include "playback/playback_handler.h"
#include "gui/menu_item/runtime_feature/fx_targets.h"
#include <new>

namespace deluge::gui::menu_item::runtime_feature {
static bool switchRouting(Output* track, bool after) {
	using namespace deluge::fx_routing;
	const bool flag = runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting);
	if (track && (!flag || selectedTrack(currentSong) != track)) return false;
	const bool before = track ? track->fxRoutingMode() == RoutingMode::Graph : flag;
	if (before == after) return true;
	if (playbackHandler.playbackState) return false;
	static bool busy = false;
	if (busy) return false;
	struct Guard { ~Guard() { busy = false; } } guard;
	busy = true;
	const auto participates = [track](Output* out) {
		return track ? out == track : out && out->fxRoutingMode() == RoutingMode::Graph;
	};
	// Bound the final interrupt-excluded publication. Never switch a subset.
	constexpr unsigned maxParticipants = 16;
	unsigned participants = 0;
	struct Node {
		Node* next{};
		bool kit{};
		AudioRoutingOwner* owner{};
		AudioRoutingOwner::PreparedActivation* edit{};
		uint32_t rate{};
	};
	struct SoundNode {
		SoundNode* next{};
		Sound* sound{};
		deluge::fx_routing::SoundRoutingOwner* owner{};
		uint32_t rate{};
		deluge::fx_routing::SoundRoutingOwner::PreparedActivation activation{};
		~SoundNode() { if (owner) owner->unpinAction(); }
	};
	Node* head = nullptr;
	SoundNode* soundHead = nullptr;
	Song* const song = currentSong;
	bool okay = !AudioEngine::audioRoutineLocked;
	ENTER_CRITICAL_SECTION();
	auto& audioRegistry = AudioOutput::routingOwnerRegistry();
	auto& kitRegistry = Kit::kitRoutingOwnerRegistry();
	const auto audioGeneration = audioRegistry.snapshotLocked();
	const auto kitGeneration = kitRegistry.snapshotLocked();
	const auto clipGeneration = routingSnapshotEpoch.snapshotLocked();
	const uint32_t soundGeneration = Sound::routingRetirementGeneration();
	okay = okay && Sound::routingRetirementGenerationIsCurrent(soundGeneration);
	EXIT_CRITICAL_SECTION();
	AudioRoutingOwner::Allocator allocator{
	    [](size_t n) { return GeneralMemoryAllocator::get().allocExternal(n); },
	    [](void* p) { delugeDealloc(p); }};
	auto getTarget = [song](AudioRoutingOwner* owner, bool kit) -> Output* {
		auto* target = owner->targetInSongLocked(song);
		if (!target) return nullptr;
		if (kit) {
			auto* bus = static_cast<Kit*>(target);
			return bus->kitRoutingOwnerLocked() == owner ? bus : nullptr;
		}
		auto* audio = static_cast<AudioOutput*>(target);
		return audio->routingOwnerLocked() == owner ? audio : nullptr;
	};
	auto delayRate = [song](Output* out, bool kit) {
		return kit ? static_cast<Kit*>(out)->kitRoutingDelayRateSnapshot(song)
		           : static_cast<AudioOutput*>(out)->routingDelayRateSnapshot();
	};
	auto prepareBus = [&](AudioRoutingRegistry& registry, uint32_t generation, bool kit) {
		ENTER_CRITICAL_SECTION();
		auto walk = registry.firstPinnedLocked(generation);
		EXIT_CRITICAL_SECTION();
		while (walk.node) {
			auto* owner = static_cast<AudioRoutingOwner*>(walk.node);
			ENTER_CRITICAL_SECTION();
			const bool relevant = participates(getTarget(owner, kit)) && owner->state().hasCustomPatch();
			EXIT_CRITICAL_SECTION();
			if (okay && relevant) {
				void* memory = ++participants <= maxParticipants ? allocator.allocate(sizeof(Node)) : nullptr;
				okay = memory != nullptr;
				if (memory) {
					auto* node = new (memory) Node;
					node->next = head;
					head = node;
					node->owner = owner;
					node->kit = kit;
					node->edit = AudioRoutingOwner::PreparedActivation::create(allocator);
					ENTER_CRITICAL_SECTION();
					auto* target = getTarget(owner, kit);
					okay = node->edit && currentSong == song && registry.currentLocked(generation)
					       && target && participates(target);
					if (okay) {
						node->rate = delayRate(target, kit);
						okay = node->edit->snapshotLocked(registry, *owner, song, before, after, node->rate);
					}
					EXIT_CRITICAL_SECTION();
					if (okay) okay = node->edit->prepare() == deluge::fx_routing::Error::None;
				}
			}
			ENTER_CRITICAL_SECTION();
			if (okay) walk = registry.nextPinnedLocked(*owner, generation);
			registry.unpinLocked(*owner);
			EXIT_CRITICAL_SECTION();
			if (!okay) break;
		}
		okay = okay && walk.status == AudioRoutingRegistry::WalkStatus::End;
	};
	prepareBus(audioRegistry, audioGeneration, false);
	if (okay) prepareBus(kitRegistry, kitGeneration, true);
	for (size_t index = 0; okay;) {
		Sound* sound = nullptr;
		deluge::fx_routing::SoundRoutingOwner* owner = nullptr;
		uint32_t rate = 0;
		bool done = false;
		ENTER_CRITICAL_SECTION();
		if (currentSong != song || !Sound::routingRetirementGenerationIsCurrent(soundGeneration)) okay = false;
		else if (index >= AudioEngine::sounds.size()) done = true;
		else {
			sound = AudioEngine::sounds[index++];
			owner = sound->routingOwner();
			if (owner && owner->hasCustomPatch() && participates(soundTrack(song, sound))) {
				if (!owner->pinActionLocked()) { owner = nullptr; okay = false; }
				else rate = sound->routingDelayRateSnapshot();
			}
			else owner = nullptr;
		}
		EXIT_CRITICAL_SECTION();
		if (!okay || done) break;
		if (!owner) continue;
		if (++participants > maxParticipants) { owner->unpinAction(); okay = false; break; }
		void* memory = GeneralMemoryAllocator::get().allocExternal(sizeof(SoundNode));
		if (!memory) { owner->unpinAction(); okay = false; break; }
		auto* node = new (memory) SoundNode;
		node->sound = sound;
		node->owner = owner;
		node->rate = rate;
		node->next = soundHead;
		soundHead = node;
		okay = owner->prepareActivation(after, node->activation, rate) == deluge::fx_routing::Error::None;
	}
	ENTER_CRITICAL_SECTION();
	okay = okay && currentSong == song && !AudioEngine::audioRoutineLocked && !playbackHandler.playbackState
	       && audioRegistry.currentLocked(audioGeneration) && kitRegistry.currentLocked(kitGeneration)
	       && routingSnapshotEpoch.currentLocked(clipGeneration)
	       && runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting) == flag
	       && (!track || (selectedTrack(song) == track && (track->fxRoutingMode() == RoutingMode::Graph) == before))
	       && Sound::routingRetirementGenerationIsCurrent(soundGeneration);
	for (Node* node = head; okay && node; node = node->next) {
		auto* target = getTarget(node->owner, node->kit);
		okay = target && participates(target)
		       && node->edit->canCommitLocked(song, before, delayRate(target, node->kit));
	}
	for (SoundNode* node = soundHead; okay && node; node = node->next)
		okay = node->owner->actionTargetAliveLocked() && node->sound->routingOwner() == node->owner
		       && node->sound->routingDelayRateSnapshot() == node->rate && node->activation.canCommit();
	if (okay) {
		for (Node* node = head; node; node = node->next)
			okay = node->edit->commitLocked(song, before, node->rate) == deluge::fx_routing::Error::None && okay;
		for (SoundNode* node = soundHead; node; node = node->next)
			okay = node->activation.commit() == deluge::fx_routing::Error::None && okay;
		if (okay && track) track->setFxRoutingModeLocked(after ? RoutingMode::Graph : RoutingMode::FixedChain);
		else if (okay) runtimeFeatureSettings.set(RuntimeFeatureSettingType::NLFXRouting, after ? On : Off);
	}
	EXIT_CRITICAL_SECTION();

	if (okay) {
		for (SoundNode* node = soundHead; node; node = node->next) node->owner->service();
	}
	while (head) {
		Node* next = head->next;
		if (head->edit) head->edit->discard();
		head->~Node();
		delugeDealloc(head);
		head = next;
	}
	while (soundHead) {
		SoundNode* next = soundHead->next;
		soundHead->~SoundNode();
		delugeDealloc(soundHead);
		soundHead = next;
	}
	return okay;
}

bool setNLFXRoutingSafely(bool enabled) { return switchRouting(nullptr, enabled); }
bool setTrackFXRoutingSafely(Output* output, bool graph) { return output && switchRouting(output, graph); }
}
