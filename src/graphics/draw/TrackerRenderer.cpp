#include "configuration.h"
#if HAS_SCREEN

#include "TrackerRenderer.h"

#include "GPSStatus.h"
#include "MeshService.h"
#include "NodeDB.h"
#include "airtime.h"
#include "graphics/SharedUIDisplay.h"
#include "main.h"
#include "tracker/TrackerGPS.h"
#include "tracker/TrackerNavigation.h"
#include "tracker/TrackerRadio.h"
#include "tracker/TrackerSettings.h"
#include "tracker/TrackerTarget.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

namespace graphics
{

namespace
{

const char *resolveTrackerName()
{
    if (trackerSettings.nickname[0] != '\0') {
        return trackerSettings.nickname;
    }

    if (owner.long_name[0] != '\0') {
        return owner.long_name;
    }

    if (owner.short_name[0] != '\0') {
        return owner.short_name;
    }

    return "Tracker";
}

const char *targetSummaryText(const TrackerTargetState &target, const TrackerNavigationState &navigation)
{
    if (!target.is_target_configured) {
        return "Target: none";
    }

    switch (navigation.status) {
    case TRACKER_NAV_TARGET_NOT_SEEN:
        return "Target: unseen";
    case TRACKER_NAV_TARGET_POSITION_UNAVAILABLE:
        return "Target: no pos";
    case TRACKER_NAV_TARGET_POSITION_STALE:
        return "Target: stale";
    case TRACKER_NAV_READY:
        return "Target: ready";
    case TRACKER_NAV_OWN_POSITION_UNAVAILABLE:
        return "Target: wait gps";
    case TRACKER_NAV_NO_TARGET_CONFIGURED:
        return "Target: none";
    default:
        return "Target: ?";
    }
}

const char *gpsSummaryText(TrackerGpsState state)
{
    switch (state) {
    case TRACKER_GPS_HARDWARE_OFF:
        return "GPS: off";
    case TRACKER_GPS_NOT_PRESENT:
        return "GPS: absent";
    case TRACKER_GPS_BOOTING:
        return "GPS: booting";
    case TRACKER_GPS_SEARCHING:
        return "GPS: search";
    case TRACKER_GPS_FIX:
        return "GPS: fix";
    case TRACKER_GPS_ERROR:
        return "GPS: error";
    default:
        return "GPS: ?";
    }
}

const char *navigationStatusText(TrackerNavigationStatus status)
{
    switch (status) {
    case TRACKER_NAV_NO_TARGET_CONFIGURED:
        return "No target";
    case TRACKER_NAV_OWN_POSITION_UNAVAILABLE:
        return "Own pos missing";
    case TRACKER_NAV_TARGET_NOT_SEEN:
        return "Target unseen";
    case TRACKER_NAV_TARGET_POSITION_UNAVAILABLE:
        return "Target no pos";
    case TRACKER_NAV_TARGET_POSITION_STALE:
        return "Target stale";
    case TRACKER_NAV_READY:
        return "Target ready";
    default:
        return "Target ?";
    }
}

const char *positionSummaryText(bool hasPosition)
{
    return hasPosition ? "Own pos: ready" : "Own pos: none";
}

void drawTrackerTitle(OLEDDisplay *display, int16_t x, int16_t y, const char *title)
{
    drawCommonHeader(display, x, y, title);
    drawCommonFooter(display, x, y);
}

void drawTrackerLine(OLEDDisplay *display, int16_t x, int &line, const char *text)
{
    display->drawString(x, getTextPositions(display)[line++], text);
}

void drawTrackerLineSafe(OLEDDisplay *display, int16_t x, int &line, const std::string &text)
{
    drawTrackerLine(display, x, line, text.c_str());
}

std::string sanitizeLabel(const char *value)
{
    if (!value || value[0] == '\0') {
        return "";
    }

    return sanitizeString(value);
}

std::string formatNodeId(uint32_t nodeId)
{
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "!%08x", nodeId);
    return buffer;
}

std::string formatSeenLine(const char *label, uint32_t timestamp)
{
    char buffer[32];
    if (timestamp == 0) {
        snprintf(buffer, sizeof(buffer), "%s: ?", label);
    } else {
        snprintf(buffer, sizeof(buffer), "%s: %lus", label, static_cast<unsigned long>(timestamp));
    }
    return buffer;
}

std::string formatDistanceBearing(const TrackerNavigationState &navigation)
{
    char buffer[40];
    const long distanceMeters = lroundf(navigation.distance_meters);
    const int bearingDegrees = static_cast<int>(lroundf(navigation.bearing_degrees)) % 360;
    snprintf(buffer, sizeof(buffer), "%ldm  %03d deg", distanceMeters, bearingDegrees < 0 ? bearingDegrees + 360 : bearingDegrees);
    return buffer;
}

std::string formatInfoName()
{
    std::string name = sanitizeLabel(owner.long_name);
    std::string shortName = sanitizeLabel(owner.short_name);

    if (!name.empty() && !shortName.empty()) {
        std::string combined = name + " (" + shortName + ")";
        return combined;
    }

    if (!name.empty()) {
        return name;
    }

    if (!shortName.empty()) {
        return shortName;
    }

    return "Unnamed node";
}

std::string apiSummary()
{
    if (!service || !isAPIConnected(service->api_state)) {
        return "API: none";
    }

    switch (service->api_state) {
    case service->STATE_BLE:
        return "API: BLE";
    case service->STATE_WIFI:
        return "API: WiFi";
    case service->STATE_SERIAL:
        return "API: Serial";
    case service->STATE_PACKET:
        return "API: Packet";
    case service->STATE_HTTP:
        return "API: HTTP";
    case service->STATE_ETH:
        return "API: Ethernet";
    default:
        return "API: active";
    }
}

std::string batterySummary()
{
    if (!powerStatus) {
        return "Power: ?";
    }

    if (!powerStatus->getHasBattery()) {
        return powerStatus->getHasUSB() ? "Power: USB" : "Power: ext";
    }

    char buffer[24];
    snprintf(buffer, sizeof(buffer), "Battery: %d%%", powerStatus->getBatteryChargePercent());
    return buffer;
}

std::string connectivitySummary()
{
    TrackerRadioStatus status = TrackerRadio::getStatus();
    char buffer[32];
    if (!status.bluetooth_available) {
        snprintf(buffer, sizeof(buffer), "BT:n/a");
        return buffer;
    }

    snprintf(buffer, sizeof(buffer), "BT:%s%s", status.bluetooth_enabled ? "on" : "off",
             status.bluetooth_reboot_required ? "*" : "");
    return buffer;
}

std::string wifiSummary()
{
    TrackerRadioStatus status = TrackerRadio::getStatus();
    char buffer[32];
    if (!status.wifi_available) {
        snprintf(buffer, sizeof(buffer), "WiFi:n/a");
        return buffer;
    }

    snprintf(buffer, sizeof(buffer), "WiFi:%s%s", status.wifi_enabled ? "on" : "off", status.wifi_reboot_required ? "*" : "");
    return buffer;
}

const char *resultMessage(TrackerRadioApplyMode mode, const char *immediateMessage, const char *rebootMessage, const char *offMessage)
{
    switch (mode) {
    case TRACKER_RADIO_APPLIED_IMMEDIATELY:
        return immediateMessage;
    case TRACKER_RADIO_DEFERRED_UNTIL_REBOOT:
        return rebootMessage;
    case TRACKER_RADIO_UNAVAILABLE:
        return offMessage;
    case TRACKER_RADIO_FAILED:
    default:
        return "Tracker radio\nsave failed";
    }
}

void showTrackerRadioResult(TrackerRadioApplyMode mode, const char *immediateMessage, const char *rebootMessage, const char *offMessage)
{
    if (!screen) {
        return;
    }

    screen->showSimpleBanner(resultMessage(mode, immediateMessage, rebootMessage, offMessage), 2000);
}

void handleTrackerRadioSelection(int selected)
{
    switch (selected) {
    case 1:
        showTrackerRadioResult(TrackerRadio::toggleBluetooth(), "Bluetooth OFF", "Bluetooth ON\nRebooting", "Bluetooth\nunavailable");
        break;
    case 2:
        showTrackerRadioResult(TrackerRadio::toggleWifi(), "WiFi changed", "WiFi changed\nRebooting", "WiFi unavailable");
        break;
    default:
        break;
    }
}

void showTrackerRadioMenu()
{
    static char bluetoothOption[20];
    static char wifiOption[20];
    static const char *optionsArray[] = {"Back", bluetoothOption, wifiOption};

    TrackerRadioStatus status = TrackerRadio::getStatus();
    snprintf(bluetoothOption, sizeof(bluetoothOption), "Bluetooth %s", status.bluetooth_enabled ? "OFF" : "ON");
    snprintf(wifiOption, sizeof(wifiOption), "WiFi %s", status.wifi_enabled ? "OFF" : "ON");

    BannerOverlayOptions bannerOptions;
    bannerOptions.message = "Tracker Radio";
    bannerOptions.optionsArrayPtr = optionsArray;
    bannerOptions.optionsCount = 3;
    bannerOptions.bannerCallback = [](int selected) -> void { handleTrackerRadioSelection(selected); };
    screen->showOverlayBanner(bannerOptions);

    if (status.bluetooth_reboot_required || status.wifi_reboot_required) {
        screen->showSimpleBanner("Radio change\npending reboot", 1500);
    }
}

} // namespace

bool TrackerRenderer::isTrackerUiEnabled()
{
    return config.device.role == meshtastic_Config_DeviceConfig_Role_TRACKER ||
           config.device.role == meshtastic_Config_DeviceConfig_Role_TAK_TRACKER;
}

void TrackerRenderer::drawTrackerHome(OLEDDisplay *display, OLEDDisplayUiState *state, int16_t x, int16_t y)
{
    (void)state;
    drawTrackerTitle(display, x, y, "Tracker");

    int line = 1;
    drawTrackerLineSafe(display, x, line, sanitizeLabel(resolveTrackerName()));

    TrackerTargetState target = TrackerTarget::getState();
    TrackerNavigationState navigation = TrackerNavigation::getState();
    TrackerGpsSnapshot gps = TrackerGPS::getSnapshot();

    drawTrackerLine(display, x, line, targetSummaryText(target, navigation));
    drawTrackerLine(display, x, line, gpsSummaryText(gps.state));
    drawTrackerLine(display, x, line, gps.has_valid_own_position ? "Own pos: ready" : "Own pos: waiting");
}

void TrackerRenderer::drawTrackerTarget(OLEDDisplay *display, OLEDDisplayUiState *state, int16_t x, int16_t y)
{
    (void)state;
    drawTrackerTitle(display, x, y, "Target");

    int line = 1;
    TrackerTargetState target = TrackerTarget::getState();
    TrackerNavigationState navigation = TrackerNavigation::getState();

    drawTrackerLine(display, x, line, navigationStatusText(navigation.status));

    std::string displayName = sanitizeLabel(target.display_name);
    if (!displayName.empty()) {
        drawTrackerLineSafe(display, x, line, displayName);
    } else if (target.target_node_id != 0) {
        drawTrackerLineSafe(display, x, line, formatNodeId(target.target_node_id));
    }

    if (navigation.status == TRACKER_NAV_READY) {
        drawTrackerLineSafe(display, x, line, formatDistanceBearing(navigation));
        drawTrackerLineSafe(display, x, line, formatSeenLine("Pos", navigation.target_position_timestamp));
    } else if (target.is_target_configured) {
        drawTrackerLineSafe(display, x, line, formatSeenLine("Seen", target.last_seen));
    }
}

void TrackerRenderer::drawTrackerGps(OLEDDisplay *display, OLEDDisplayUiState *state, int16_t x, int16_t y)
{
    (void)state;
    drawTrackerTitle(display, x, y, "GPS");

    int line = 1;
    TrackerGpsSnapshot gps = TrackerGPS::getSnapshot();

    drawTrackerLine(display, x, line, gpsSummaryText(gps.state));
    drawTrackerLine(display, x, line, positionSummaryText(gps.has_valid_own_position));
    drawTrackerLineSafe(display, x, line, formatSeenLine("Pos", gps.last_valid_position_timestamp));

    char fixLine[32];
    snprintf(fixLine, sizeof(fixLine), "Fix ms: %lu", static_cast<unsigned long>(gps.last_fix_millis));
    drawTrackerLine(display, x, line, fixLine);
}

void TrackerRenderer::drawTrackerInfo(OLEDDisplay *display, OLEDDisplayUiState *state, int16_t x, int16_t y)
{
    (void)state;
    drawTrackerTitle(display, x, y, "Info");

    int line = 1;
    TrackerRadioStatus radioStatus = TrackerRadio::getStatus();
    drawTrackerLineSafe(display, x, line, formatInfoName());
    drawTrackerLineSafe(display, x, line, formatNodeId(nodeDB ? nodeDB->getNodeNum() : 0));
    drawTrackerLineSafe(display, x, line, batterySummary());
    drawTrackerLineSafe(display, x, line, apiSummary());
    drawTrackerLineSafe(display, x, line, connectivitySummary());
    drawTrackerLineSafe(display, x, line, wifiSummary());
    if (radioStatus.bluetooth_reboot_required || radioStatus.wifi_reboot_required) {
        drawTrackerLine(display, x, line, "* = reboot");
    }
}

void TrackerRenderer::handleSelectAction()
{
    if (screen) {
        showTrackerRadioMenu();
    }
}

} // namespace graphics

#endif
