#pragma once

#include "TrackerSettings.h"

#include <cstdint>

enum TrackerTargetStatus
{
    TRACKER_TARGET_NO_TARGET_CONFIGURED = 0,
    TRACKER_TARGET_CONFIGURED_NOT_SEEN = 1,
    TRACKER_TARGET_SEEN_NO_POSITION = 2,
    TRACKER_TARGET_READY = 3,
};

struct TrackerTargetState
{
    TrackerTargetStatus status;
    bool is_target_configured;
    bool is_target_known;
    uint32_t target_node_id;
    char display_name[TrackerSettings::kTargetDisplayNameMax];
    uint32_t last_seen;
    bool has_position;
};

class TrackerTarget
{
  public:
    static TrackerTargetState getState();
    static bool setTarget(uint32_t nodeId, const char *displayName = nullptr);
    static bool clearTarget();
    static void logState();
};
