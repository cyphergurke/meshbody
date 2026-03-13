#include "TrackerTarget.h"

#include "NodeDB.h"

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

const char *resolveNodeName(const meshtastic_NodeInfoLite *node)
{
    if (!node || !node->has_user) {
        return nullptr;
    }

    if (node->user.long_name[0] != '\0') {
        return node->user.long_name;
    }

    if (node->user.short_name[0] != '\0') {
        return node->user.short_name;
    }

    return nullptr;
}

void writeNodeIdFallback(char *dest, size_t destSize, uint32_t nodeId)
{
    if (destSize == 0) {
        return;
    }

    snprintf(dest, destSize, "0x%08x", nodeId);
}

const char *statusToString(TrackerTargetStatus status)
{
    switch (status) {
    case TRACKER_TARGET_NO_TARGET_CONFIGURED:
        return "no_target_configured";
    case TRACKER_TARGET_CONFIGURED_NOT_SEEN:
        return "target_configured_not_seen";
    case TRACKER_TARGET_SEEN_NO_POSITION:
        return "target_seen_no_position";
    case TRACKER_TARGET_READY:
        return "target_ready";
    default:
        return "unknown";
    }
}

} // namespace

TrackerTargetState TrackerTarget::getState()
{
    TrackerTargetState state{};
    state.status = TRACKER_TARGET_NO_TARGET_CONFIGURED;
    state.target_node_id = trackerSettings.target_node_id;

    if (trackerSettings.target_node_id == 0) {
        return state;
    }

    state.is_target_configured = true;

    const meshtastic_NodeInfoLite *node = nodeDB ? nodeDB->getMeshNode(trackerSettings.target_node_id) : nullptr;
    if (!node) {
        state.status = TRACKER_TARGET_CONFIGURED_NOT_SEEN;
        if (trackerSettings.target_display_name[0] != '\0') {
            copyStringField(state.display_name, sizeof(state.display_name), trackerSettings.target_display_name);
        } else {
            writeNodeIdFallback(state.display_name, sizeof(state.display_name), trackerSettings.target_node_id);
        }
        return state;
    }

    state.is_target_known = true;
    state.last_seen = node->last_heard;
    state.has_position = nodeDB->hasValidPosition(node);

    const char *nodeName = resolveNodeName(node);
    if (nodeName) {
        copyStringField(state.display_name, sizeof(state.display_name), nodeName);
    } else if (trackerSettings.target_display_name[0] != '\0') {
        copyStringField(state.display_name, sizeof(state.display_name), trackerSettings.target_display_name);
    } else {
        writeNodeIdFallback(state.display_name, sizeof(state.display_name), trackerSettings.target_node_id);
    }

    state.status = state.has_position ? TRACKER_TARGET_READY : TRACKER_TARGET_SEEN_NO_POSITION;
    return state;
}

bool TrackerTarget::setTarget(uint32_t nodeId, const char *displayName)
{
    return trackerSettings.setTarget(nodeId, displayName);
}

bool TrackerTarget::clearTarget()
{
    return trackerSettings.clearTarget();
}

void TrackerTarget::logState()
{
    TrackerTargetState state = getState();
    LOG_INFO("TrackerTarget: status=%s node=0x%08x known=%d last_seen=%u has_position=%d name='%s'",
             statusToString(state.status), state.target_node_id, state.is_target_known, state.last_seen, state.has_position,
             state.display_name);
}
