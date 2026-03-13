#include "TrackerGPS.h"

#include "GPS.h"
#include "GPSStatus.h"
#include "NodeDB.h"

namespace
{

TrackerGpsSnapshot makeSnapshot(TrackerGpsState state)
{
    TrackerGpsSnapshot snapshot{};
    snapshot.state = state;
    snapshot.last_fix_millis = gpsStatus ? gpsStatus->getLastFixMillis() : 0;

    const meshtastic_NodeInfoLite *ourNode = nodeDB ? nodeDB->getMeshNode(nodeDB->getNodeNum()) : nullptr;
    if (ourNode && nodeDB->hasValidPosition(ourNode)) {
        snapshot.has_valid_own_position = true;
        snapshot.last_valid_position_timestamp = ourNode->position.time;
    }

    return snapshot;
}

} // namespace

TrackerGpsSnapshot TrackerGPS::getSnapshot()
{
    if (config.position.gps_mode == meshtastic_Config_PositionConfig_GpsMode_NOT_PRESENT) {
        return makeSnapshot(TRACKER_GPS_NOT_PRESENT);
    }

    if (config.position.gps_mode != meshtastic_Config_PositionConfig_GpsMode_ENABLED) {
        return makeSnapshot(TRACKER_GPS_HARDWARE_OFF);
    }

    if (!gps) {
        return makeSnapshot(TRACKER_GPS_NOT_PRESENT);
    }

    if (gps->isProbeExhausted()) {
        return makeSnapshot(TRACKER_GPS_NOT_PRESENT);
    }

    if (!gps->isInitFinished() || (gpsStatus && !gpsStatus->isInitialized())) {
        return makeSnapshot(TRACKER_GPS_BOOTING);
    }

    if (gpsStatus && gpsStatus->getHasLock()) {
        return makeSnapshot(TRACKER_GPS_FIX);
    }

    if (gps->isSearchingForFix() || (gpsStatus && gpsStatus->getIsConnected())) {
        return makeSnapshot(TRACKER_GPS_SEARCHING);
    }

    return makeSnapshot(TRACKER_GPS_ERROR);
}
