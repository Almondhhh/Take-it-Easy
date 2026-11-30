# Architecture baseline

The repository separates engine-facing presentation code from portable game
rules:

- `src/core`: pure C++17 rules and data; no Cocos2d-x headers.
- `src/app`: application lifecycle and scene startup.
- `src/presentation`: Cocos2d-x scenes, UI, animation, and input adapters.
- `src/platform`: platform entry points and platform-specific adapters.
- `src/gameplay`: restaurant-specific orders, recipes, stations, levels, and
  scoring orchestration.
- `src/network`: optional transport and synchronization adapters; disabled by
  default and never the owner of gameplay rules.

Keep logic in `src/core` whenever it can be tested without opening a window.
The single-player game must remain complete when networking is disabled.
