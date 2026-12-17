# Kitchen graybox prototype

## Scope

The prototype contains a main menu, the `kitchen_01` top-down orthogonal map,
continuous keyboard movement, wall/station collision, nearby-station targeting,
debug interaction feedback, a placeholder HUD, and a pause overlay. It does not
implement ingredients, processing, recipes, orders, scoring, or a game timer.

## Controls

- Enter: start from the main menu.
- WASD or arrow keys: move.
- E: report the nearest station while in range.
- Escape: pause or resume.
- M while paused: return to the main menu.

## Presentation customization

- Change all prototype colors in `src/presentation/theme/PrototypePalette.h`.
- Register future image paths in `src/presentation/theme/PrototypeAssets.h`.
- Change wall and station placement only in `resources/maps/kitchen_01.csv`.
- Change station display names and types in `src/shared/KitchenLayout.cpp`.
  Validation rejects unknown, missing, or duplicate station IDs.
- Replace DrawNode bodies inside `PlayerView`, `StationView`, and
  `KitchenMapView` without changing the controller or collision API.

## Suggested integration boundary for songzi

The presentation layer currently reports a `StationDefinition` when E is
pressed. A later game-logic facade can accept commands such as
`interact(playerId, stationId)` and expose immutable view snapshots for HUD
rendering. Recipe matching, ingredient state, order timers, scoring, and game
state should remain outside scenes and views. The existing callback in
`KitchenScene` is the intended adapter point; no game-logic interface is
invented in this prototype.

## Map format

The CSV contains exactly 12 columns and 8 data rows. `W` is a wall, `.` is a
walkable floor, and a numeric token is a station ID. Coordinates use a top-left
origin. Invalid dimensions, duplicate definitions, or station-position
mismatches stop scene creation with a clear error.
