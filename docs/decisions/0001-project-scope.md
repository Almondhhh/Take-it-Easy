# ADR 0001: Timed Restaurant scope

Status: accepted

## Decision

The course project is Timed Restaurant. The first playable milestone is a
complete single-player loop: movement, stations, ingredient state changes,
recipes, simultaneous timed orders, scoring, level selection, pause/restart,
and result settlement.

Networking is not part of the baseline milestone. The build exposes the
default-off `RESTAURANT_ENABLE_NETWORKING` option so a LAN cooperation bonus
can be considered later without restructuring core rules.

## Consequences

- Single-player behavior must never require a server or second process.
- Core rules must be deterministic and testable without Cocos2d-x.
- Future network code synchronizes commands or state but does not own recipe,
  station, timing, or scoring rules.
- The bonus feature starts only after the complete single-player loop is
  stable and demonstrable.
