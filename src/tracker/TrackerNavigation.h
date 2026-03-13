#pragma once

#include "TrackerSettings.h"

#include <cstdint>

enum TrackerNavigationStatus
{
    TRACKER_NAV_NO_TARGET_CONFIGURED = 0,
    TRACKER_NAV_OWN_POSITION_UNAVAILABLE = 1,
    TRACKER_NAV_TARGET_NOT_SEEN = 2,
    TRACKER_NAV_TARGET_POSITION_UNAVAILABLE = 3,
    TRACKER_NAV_TARGET_POSITION_STALE = 4,
    TRACKER_NAV_READY = 5,
};

struct TrackerNavigationState
{
    static constexpr uint32_t kTargetPositionStaleSeconds = 30 * 60;

    TrackerNavigationStatus status;
    uint32_t target_node_id;
    char target_display_name[TrackerSettings::kTargetDisplayNameMax];
    uint32_t target_last_seen_at;
    uint32_t target_position_timestamp;
    float distance_meters;
    float bearing_degrees;
};

class TrackerNavigation
{
  public:
    static TrackerNavigationState getState();
};
