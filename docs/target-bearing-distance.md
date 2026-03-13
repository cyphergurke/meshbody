# Target Bearing And Distance Foundation

## Source-Of-Truth Files Inspected

- `src/mesh/NodeDB.h`
- `src/mesh/NodeDB.cpp`
- `src/mesh/MeshService.cpp`
- `protobufs/meshtastic/deviceonly.proto`
- `protobufs/meshtastic/mesh.proto`
- `src/gps/GeoCoord.h`
- `src/gps/GeoCoord.cpp`
- `src/tracker/TrackerTarget.h`
- `src/tracker/TrackerTarget.cpp`

These files establish that:

- this node's current position is read from the local `meshtastic_NodeInfoLite` in `NodeDB`
- target node position is read from the configured target's `meshtastic_NodeInfoLite`
- `NodeDB::hasValidPosition()` is the repo-consistent validity check for both self and target positions
- peer freshness data already exists as `NodeInfoLite.last_heard`
- peer position time already exists as `PositionLite.time`
- `GeoCoord::latLongToMeter()` and `GeoCoord::bearing()` are the existing repo helpers for distance and geographic bearing math

## Chosen Calculation Path

Chosen path:

- read self position from `nodeDB->getMeshNode(nodeDB->getNodeNum())`
- read target identity and availability through the existing tracker target layer
- read target position from `nodeDB->getMeshNode(target_node_id)`
- compute distance with `GeoCoord::latLongToMeter()`
- compute geographic initial bearing with `GeoCoord::bearing()`

This reuses Meshtastic's existing position model and geo helper code instead of introducing a second math path.

## Bearing Normalization Rule

`GeoCoord::bearing()` returns radians.

The tracker navigation layer converts that to degrees and normalizes it into:

- `0 <= bearing_degrees < 360`

Where:

- `0` means north
- `90` means east
- `180` means south
- `270` means west

This prompt does not compute device-facing direction or relative turn guidance.

## Stale-Position Policy

Chosen policy:

- target position is stale if its best available timestamp is older than 30 minutes
- the best available timestamp is `target.position.time`
- if `target.position.time` is zero, fall back to `target.last_heard`
- if both are zero, treat the target position as stale
- if the local RTC/network time is not available yet, stale evaluation is deferred and the position is not rejected only for missing current time

Reason:

- the repo already stores position time and last-heard time
- there is no existing dedicated tracker freshness threshold in the repo
- a single tracker-local threshold keeps the behavior explicit and narrow

## Result State Model

The tracker navigation layer exposes:

- `no_target_configured`
- `own_position_unavailable`
- `target_not_seen`
- `target_position_unavailable`
- `target_position_stale`
- `ready`

In `ready`, it exposes:

- `distance_meters`
- `bearing_degrees`
- `target_last_seen_at`
- `target_position_timestamp`

## Intentionally Not Implemented Yet

- relative heading or compass arrow behavior
- IMU or magnetometer support
- full custom tracker UI
- map rendering
- turn-by-turn or left/right guidance
- multi-target support
- tracker-specific config for stale threshold

## Work Log

- 2026-03-13: Verified that self and peer positions both come from `NodeDB` `NodeInfoLite` records, with repo-provided geo math already available in `GeoCoord`.
- 2026-03-13: Added a tracker-local navigation accessor that computes target distance and geographic bearing without writing back to mesh state.
