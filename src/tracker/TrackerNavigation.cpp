#include "TrackerNavigation.h"

#include "NodeDB.h"
#include "gps/GeoCoord.h"
#include "gps/RTC.h"
#include "tracker/TrackerTarget.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace
{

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

float normalizeBearingDegrees(float bearingRadians)
{
    float bearingDegrees = GeoCoord::toDegrees(bearingRadians);
    bearingDegrees = fmodf(bearingDegrees, 360.0f);
    if (bearingDegrees < 0.0f) {
        bearingDegrees += 360.0f;
    }
    return bearingDegrees;
}

uint32_t resolvePositionTimestamp(const meshtastic_NodeInfoLite *node)
{
    if (!node) {
        return 0;
    }

    if (node->position.time != 0) {
        return node->position.time;
    }

    return node->last_heard;
}

bool isPositionStale(const meshtastic_NodeInfoLite *node)
{
    uint32_t timestamp = resolvePositionTimestamp(node);
    if (timestamp == 0) {
        return true;
    }

    uint32_t now = getValidTime(RTCQualityFromNet);
    if (now == 0 || timestamp > now) {
        return false;
    }

    return (now - timestamp) > TrackerNavigationState::kTargetPositionStaleSeconds;
}

} // namespace

TrackerNavigationState TrackerNavigation::getState()
{
    TrackerNavigationState navigation{};
    navigation.status = TRACKER_NAV_NO_TARGET_CONFIGURED;

    TrackerTargetState targetState = TrackerTarget::getState();
    navigation.target_node_id = targetState.target_node_id;
    navigation.target_last_seen_at = targetState.last_seen;
    copyStringField(navigation.target_display_name, sizeof(navigation.target_display_name), targetState.display_name);

    if (!targetState.is_target_configured) {
        return navigation;
    }

    const meshtastic_NodeInfoLite *ourNode = nodeDB ? nodeDB->getMeshNode(nodeDB->getNodeNum()) : nullptr;
    if (!ourNode || !nodeDB->hasValidPosition(ourNode)) {
        navigation.status = TRACKER_NAV_OWN_POSITION_UNAVAILABLE;
        return navigation;
    }

    const meshtastic_NodeInfoLite *targetNode = nodeDB ? nodeDB->getMeshNode(targetState.target_node_id) : nullptr;
    if (!targetNode) {
        navigation.status = TRACKER_NAV_TARGET_NOT_SEEN;
        return navigation;
    }

    navigation.target_last_seen_at = targetNode->last_heard;
    navigation.target_position_timestamp = resolvePositionTimestamp(targetNode);

    if (!nodeDB->hasValidPosition(targetNode)) {
        navigation.status = TRACKER_NAV_TARGET_POSITION_UNAVAILABLE;
        return navigation;
    }

    if (isPositionStale(targetNode)) {
        navigation.status = TRACKER_NAV_TARGET_POSITION_STALE;
        return navigation;
    }

    const double ourLat = ourNode->position.latitude_i * 1e-7;
    const double ourLon = ourNode->position.longitude_i * 1e-7;
    const double targetLat = targetNode->position.latitude_i * 1e-7;
    const double targetLon = targetNode->position.longitude_i * 1e-7;

    navigation.distance_meters = GeoCoord::latLongToMeter(ourLat, ourLon, targetLat, targetLon);
    navigation.bearing_degrees = normalizeBearingDegrees(GeoCoord::bearing(ourLat, ourLon, targetLat, targetLon));
    navigation.status = TRACKER_NAV_READY;
    return navigation;
}
