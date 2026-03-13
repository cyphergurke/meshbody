#pragma once

#include <Arduino.h>
#include <cstdint>

struct TrackerSettings
{
    static constexpr size_t kNicknameMax = 40;
    static constexpr size_t kShortNameMax = 5;
    static constexpr size_t kTargetDisplayNameMax = 40;
    static constexpr uint32_t kCurrentSettingsVersion = 1;

    char nickname[kNicknameMax];
    char short_name[kShortNameMax];
    uint32_t target_node_id;
    char target_display_name[kTargetDisplayNameMax];
    bool bluetooth_enabled;
    bool wifi_enabled;
    bool setup_completed;
    uint32_t settings_version;

    void installDefaults();
    void loadFromDisk();
    bool saveToDisk() const;
    bool setTarget(uint32_t nodeId, const char *displayName = nullptr);
    bool clearTarget();
};

extern TrackerSettings trackerSettings;
