#pragma once

#include <cstdint>

enum TrackerRadioApplyMode
{
    TRACKER_RADIO_APPLIED_IMMEDIATELY = 0,
    TRACKER_RADIO_DEFERRED_UNTIL_REBOOT = 1,
    TRACKER_RADIO_UNAVAILABLE = 2,
    TRACKER_RADIO_FAILED = 3,
};

struct TrackerRadioStatus
{
    bool bluetooth_available;
    bool wifi_available;
    bool bluetooth_enabled;
    bool wifi_enabled;
    bool bluetooth_runtime_active;
    bool wifi_runtime_active;
    bool bluetooth_reboot_required;
    bool wifi_reboot_required;
};

class TrackerRadio
{
  public:
    static void applySettingsToConfig();
    static TrackerRadioStatus getStatus();

    static TrackerRadioApplyMode setBluetoothEnabled(bool enabled);
    static TrackerRadioApplyMode setWifiEnabled(bool enabled);
    static TrackerRadioApplyMode toggleBluetooth();
    static TrackerRadioApplyMode toggleWifi();
};
