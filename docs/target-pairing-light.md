# Pairing Light Foundation

## Definition

In this project, pairing light means selecting exactly one Meshtastic node as the tracker target by Meshtastic Node ID.

It does not mean Bluetooth transport pairing between devices.

## Why Node ID Is Primary

The stable identity for a mesh node is its Meshtastic Node ID.

Human-readable names are secondary because:

- names may be empty
- names may change over time
- names are stored as metadata attached to the known node record

The persisted tracker target therefore stores `target_node_id` as the real identity and `target_display_name` only as a fallback label.

## Source-Of-Truth Files Inspected

- `src/mesh/NodeDB.h`
- `src/mesh/NodeDB.cpp`
- `protobufs/meshtastic/deviceonly.proto`
- `protobufs/meshtastic/mesh.proto`
- `src/mesh/TypeConversions.cpp`
- `src/graphics/draw/NodeListRenderer.cpp`
- `src/modules/TraceRouteModule.cpp`

These files establish that:

- known nodes live in `NodeDB`
- persisted known-node storage is `/prefs/nodes.proto`
- `meshtastic_NodeInfoLite` is the in-memory node metadata type used throughout the firmware
- `NodeInfoLite` includes `num`, `user`, `position`, and `last_heard`
- `NodeDB::getMeshNode()` is the direct lookup path by Node ID
- `NodeDB::hasValidPosition()` is the existing repo-consistent position-availability check

## Chosen Implementation Path

Chosen path:

- keep target persistence in the existing private tracker settings file from Prompt 1
- add a small internal tracker target API for future UI code
- resolve target state by reading `trackerSettings.target_node_id` and looking up `NodeDB::getMeshNode()`

This keeps the patch narrow and avoids changing shared mesh config schemas or unrelated runtime flows.

## Target State Model

The tracker target layer exposes these states:

- `no_target_configured`: no target Node ID is persisted
- `target_configured_not_seen`: a target Node ID is persisted, but no matching known node is currently present in `NodeDB`
- `target_seen_no_position`: the target node is known, but no valid position is currently available
- `target_ready`: the target node is known and has valid position data

The state also reports:

- whether a target is configured
- whether the target is currently known
- display name to show
- last seen timestamp from `NodeInfoLite.last_heard`
- whether valid position data is available

## How Set And Clear Work

The current set and clear path is intentionally internal and future-UI-facing:

- `TrackerTarget::setTarget(nodeId, displayName)`
- `TrackerTarget::clearTarget()`

These call the persisted tracker settings layer to:

- store `target_node_id`
- optionally store `target_display_name`
- clear both fields cleanly when the target is removed

No interactive UI, remote admin API, or shell command is added in this prompt.

## Intentionally Not Implemented Yet

- target selection UI
- custom tracker screens
- GPS logic
- bearing or distance calculations
- multi-target support
- Bluetooth transport pairing semantics
- automatic target discovery workflows
- runtime behavior changes based on target state

## Work Log

- 2026-03-13: Verified that known node metadata comes from `NodeDB` and `meshtastic_NodeInfoLite`, with `last_heard` and position already available there.
- 2026-03-13: Added a minimal internal target set/clear API and a read-only target status layer without adding a custom UI.
- 2026-03-13: Prompt 4 reused the same `NodeDB` target record as the source of target position, `last_heard`, and position-time fallback for tracker navigation math.
