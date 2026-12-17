#include "model/fx_routing/routing_state.h"
#include "processing/fx_routing/transition.h"

char fx_patch_size[sizeof(deluge::fx_routing::Patch)];
char fx_plan_size[sizeof(deluge::fx_routing::Plan)];
char fx_state_size[sizeof(deluge::fx_routing::RoutingState)];
char fx_slot_storage_size[sizeof(deluge::fx_routing::RoutingState::Storage)];
char fx_gain_ramps_size[sizeof(deluge::fx_routing::GainRamps)];
