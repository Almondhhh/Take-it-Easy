# Optional networking layer

Networking is reserved for a possible LAN cooperation bonus and is disabled by
default through `RESTAURANT_ENABLE_NETWORKING=OFF`.

If enabled later, this directory may contain transport, message serialization,
lobby, and synchronization adapters. It must not become the owner of movement,
orders, recipes, station state, timers, or scoring rules.
