#include "TrackerRadio.h"

#include "NodeDB.h"
#include "main.h"
#include "mesh/wifi/WiFiAPClient.h"
#include "modules/AdminModule.h"
#include "tracker/TrackerSettings.h"

#if defined(ARCH_ESP32) && !defined(CONFIG_IDF_TARGET_ESP32S2) && !MESHTASTIC_EXCLUDE_BLUETOOTH
#include "nimble/NimbleBluetooth.h"
#endif

#if defined(ARCH_NRF52)
#include "NRF52Bluetooth.h"
#endif

namespace
{

bool bluetoothPendingReboot = false;
bool wifiPendingReboot = false;

bool persistTrackerRadioConfig()
{
    bool trackerSaved = trackerSettings.saveToDisk();
    bool configSaved = nodeDB ? nodeDB->saveToDisk(SEGMENT_CONFIG) : false;

    if (!trackerSaved) {
        LOG_ERROR("TrackerRadio: failed to save tracker settings");
    }
    if (!configSaved) {
        LOG_WARN("TrackerRadio: failed to save core config");
    }

    return trackerSaved;
}

bool isBluetoothRuntimeActive()
{
#if defined(ARCH_ESP32) && !defined(CONFIG_IDF_TARGET_ESP32S2) && !MESHTASTIC_EXCLUDE_BLUETOOTH
    return nimbleBluetooth && nimbleBluetooth->isActive() && !nimbleBluetooth->isDeInit;
#elif defined(ARCH_NRF52)
    return nrf52Bluetooth && nrf52Bluetooth->isConnected();
#else
    return config.bluetooth.enabled;
#endif
}

bool isWifiRuntimeActive()
{
#if HAS_WIFI || defined(USE_WS5500)
    return isWifiAvailable();
#else
    return false;
#endif
}

void disableWifiForBluetooth()
{
    trackerSettings.wifi_enabled = false;
    config.network.wifi_enabled = false;
}

void disableBluetoothForWifi()
{
    trackerSettings.bluetooth_enabled = false;
    config.bluetooth.enabled = false;
    bluetoothPendingReboot = false;
}

} // namespace

void TrackerRadio::applySettingsToConfig()
{
    if (trackerSettings.wifi_enabled) {
        trackerSettings.bluetooth_enabled = false;
    }

    if (config.has_bluetooth) {
        config.bluetooth.enabled = trackerSettings.bluetooth_enabled;
    }

    if (config.has_network) {
        config.network.wifi_enabled = trackerSettings.wifi_enabled;
    }

    bluetoothPendingReboot = false;
    wifiPendingReboot = false;
}

TrackerRadioStatus TrackerRadio::getStatus()
{
    TrackerRadioStatus status{};
    status.bluetooth_available = config.has_bluetooth;
    status.wifi_available = config.has_network;
    status.bluetooth_enabled = trackerSettings.bluetooth_enabled;
    status.wifi_enabled = trackerSettings.wifi_enabled;
    status.bluetooth_runtime_active = isBluetoothRuntimeActive();
    status.wifi_runtime_active = isWifiRuntimeActive();
    status.bluetooth_reboot_required = bluetoothPendingReboot;
    status.wifi_reboot_required = wifiPendingReboot;
    return status;
}

TrackerRadioApplyMode TrackerRadio::setBluetoothEnabled(bool enabled)
{
    if (!config.has_bluetooth) {
        return TRACKER_RADIO_UNAVAILABLE;
    }

    if (trackerSettings.bluetooth_enabled == enabled && (!enabled || !bluetoothPendingReboot)) {
        return TRACKER_RADIO_APPLIED_IMMEDIATELY;
    }

    trackerSettings.bluetooth_enabled = enabled;
    config.bluetooth.enabled = enabled;

    if (enabled) {
        wifiPendingReboot = trackerSettings.wifi_enabled || isWifiRuntimeActive();
        disableWifiForBluetooth();
    }

    if (!persistTrackerRadioConfig()) {
        return TRACKER_RADIO_FAILED;
    }

#if defined(ARDUINO_ARCH_NRF52)
    bluetoothPendingReboot = true;
    if (enabled) {
        wifiPendingReboot = false;
    }
    rebootAtMsec = millis() + DEFAULT_REBOOT_SECONDS * 1000;
    return TRACKER_RADIO_DEFERRED_UNTIL_REBOOT;
#else
    if (enabled) {
        bluetoothPendingReboot = true;
        rebootAtMsec = millis() + DEFAULT_REBOOT_SECONDS * 1000;
        return TRACKER_RADIO_DEFERRED_UNTIL_REBOOT;
    }

    disableBluetooth();
    bluetoothPendingReboot = false;
    return TRACKER_RADIO_APPLIED_IMMEDIATELY;
#endif
}

TrackerRadioApplyMode TrackerRadio::setWifiEnabled(bool enabled)
{
    if (!config.has_network) {
        return TRACKER_RADIO_UNAVAILABLE;
    }

    if (trackerSettings.wifi_enabled == enabled && (!enabled || wifiPendingReboot)) {
        return enabled ? TRACKER_RADIO_DEFERRED_UNTIL_REBOOT : TRACKER_RADIO_APPLIED_IMMEDIATELY;
    }

    trackerSettings.wifi_enabled = enabled;
    config.network.wifi_enabled = enabled;

    if (enabled) {
        disableBluetoothForWifi();
        disableBluetooth();
    }

    if (!persistTrackerRadioConfig()) {
        return TRACKER_RADIO_FAILED;
    }

    wifiPendingReboot = true;
    rebootAtMsec = millis() + DEFAULT_REBOOT_SECONDS * 1000;
    return TRACKER_RADIO_DEFERRED_UNTIL_REBOOT;
}

TrackerRadioApplyMode TrackerRadio::toggleBluetooth()
{
    return setBluetoothEnabled(!trackerSettings.bluetooth_enabled);
}

TrackerRadioApplyMode TrackerRadio::toggleWifi()
{
    return setWifiEnabled(!trackerSettings.wifi_enabled);
}
