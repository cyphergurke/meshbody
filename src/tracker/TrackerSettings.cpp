#include "TrackerSettings.h"

#include "FSCommon.h"
#include "NodeDB.h"
#include "SPILock.h"
#include "SafeFile.h"
#include "power/PowerHAL.h"

#include <cstring>

namespace
{

constexpr const char *trackerSettingsFileName = "/prefs/tracker-settings.bin";
constexpr uint32_t trackerSettingsMagic = 0x54524B31; // "TRK1"

struct TrackerSettingsRecord
{
    uint32_t magic;
    uint32_t settings_version;
    uint32_t target_node_id;
    uint8_t bluetooth_enabled;
    uint8_t wifi_enabled;
    uint8_t setup_completed;
    uint8_t reserved;
    char nickname[TrackerSettings::kNicknameMax];
    char short_name[TrackerSettings::kShortNameMax];
    char target_display_name[TrackerSettings::kTargetDisplayNameMax];
};

void sanitizeRadioSettings(TrackerSettings &settings)
{
    if (settings.settings_version == 0) {
        settings.settings_version = TrackerSettings::kCurrentSettingsVersion;
    }

    // Meshtastic network config treats WiFi enablement as mutually exclusive with Bluetooth.
    if (settings.wifi_enabled) {
        settings.bluetooth_enabled = false;
    }
}

void copyStringField(char *dest, size_t destSize, const char *src)
{
    if (destSize == 0) {
        return;
    }

    if (!src) {
        dest[0] = '\0';
        return;
    }

    strncpy(dest, src, destSize - 1);
    dest[destSize - 1] = '\0';
}

void toRecord(const TrackerSettings &settings, TrackerSettingsRecord &record)
{
    memset(&record, 0, sizeof(record));
    record.magic = trackerSettingsMagic;
    record.settings_version = settings.settings_version;
    record.target_node_id = settings.target_node_id;
    record.bluetooth_enabled = settings.bluetooth_enabled ? 1 : 0;
    record.wifi_enabled = settings.wifi_enabled ? 1 : 0;
    record.setup_completed = settings.setup_completed ? 1 : 0;
    copyStringField(record.nickname, sizeof(record.nickname), settings.nickname);
    copyStringField(record.short_name, sizeof(record.short_name), settings.short_name);
    copyStringField(record.target_display_name, sizeof(record.target_display_name), settings.target_display_name);
}

void fromRecord(const TrackerSettingsRecord &record, TrackerSettings &settings)
{
    settings.installDefaults();
    settings.target_node_id = record.target_node_id;
    settings.bluetooth_enabled = record.bluetooth_enabled != 0;
    settings.wifi_enabled = record.wifi_enabled != 0;
    settings.setup_completed = record.setup_completed != 0;
    settings.settings_version = record.settings_version;
    copyStringField(settings.nickname, sizeof(settings.nickname), record.nickname);
    copyStringField(settings.short_name, sizeof(settings.short_name), record.short_name);
    copyStringField(settings.target_display_name, sizeof(settings.target_display_name), record.target_display_name);
    sanitizeRadioSettings(settings);
}

} // namespace

TrackerSettings trackerSettings = {};

void TrackerSettings::installDefaults()
{
    memset(this, 0, sizeof(*this));
    bluetooth_enabled = config.has_bluetooth ? config.bluetooth.enabled : false;
    wifi_enabled = config.has_network ? config.network.wifi_enabled : false;
    setup_completed = false;
    settings_version = kCurrentSettingsVersion;
    sanitizeRadioSettings(*this);
}

void TrackerSettings::loadFromDisk()
{
    installDefaults();

#ifdef FSCom
    concurrency::LockGuard lock(spiLock);
    auto file = FSCom.open(trackerSettingsFileName, FILE_O_READ);
    if (!file) {
        LOG_INFO("TrackerSettings: no settings file found, using defaults");
        return;
    }

    TrackerSettingsRecord record{};
    size_t bytesRead = file.read(reinterpret_cast<uint8_t *>(&record), sizeof(record));
    file.close();

    if (bytesRead != sizeof(record)) {
        LOG_WARN("TrackerSettings: incomplete settings file, using defaults");
        return;
    }

    if (record.magic != trackerSettingsMagic) {
        LOG_WARN("TrackerSettings: invalid file magic, using defaults");
        return;
    }

    if (record.settings_version != kCurrentSettingsVersion) {
        LOG_WARN("TrackerSettings: unsupported settings version %u, using defaults", record.settings_version);
        return;
    }

    fromRecord(record, *this);
    LOG_INFO("TrackerSettings: loaded version %u", settings_version);
#else
    LOG_INFO("TrackerSettings: filesystem unavailable, using defaults");
#endif
}

bool TrackerSettings::saveToDisk() const
{
#ifndef FSCom
    LOG_WARN("TrackerSettings: filesystem unavailable, cannot save");
    return false;
#else
    if (!powerHAL_isPowerLevelSafe()) {
        LOG_ERROR("TrackerSettings: power level unsafe for flash write");
        return false;
    }

    TrackerSettings sanitized = *this;
    sanitizeRadioSettings(sanitized);

    TrackerSettingsRecord record{};
    toRecord(sanitized, record);

    spiLock->lock();
    FSCom.mkdir("/prefs");
    spiLock->unlock();

    auto file = SafeFile(trackerSettingsFileName);
    size_t bytesWritten = file.write(reinterpret_cast<const uint8_t *>(&record), sizeof(record));
    bool okay = bytesWritten == sizeof(record);
    okay &= file.close();

    if (!okay) {
        LOG_ERROR("TrackerSettings: failed to save settings");
    }

    return okay;
#endif
}

bool TrackerSettings::setTarget(uint32_t nodeId, const char *displayName)
{
    target_node_id = nodeId;

    if (displayName && displayName[0] != '\0') {
        copyStringField(target_display_name, sizeof(target_display_name), displayName);
    } else {
        target_display_name[0] = '\0';
    }

    return saveToDisk();
}

bool TrackerSettings::clearTarget()
{
    target_node_id = 0;
    target_display_name[0] = '\0';
    return saveToDisk();
}
