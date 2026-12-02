# Architecture Overview — Dhaka Metro Rail 3D (MRT Line-6)

## Coordinate Convention
- **X (Lateral):** Roadway & station cross-section (`0` = viaduct centerline, `-2.15` = Southbound track, `+2.15` = Northbound track, `±3.85..±9.35` = elevated side platforms, `±4.6..±16.0` = Dhaka dual carriageways, `|X| >= 22` = city buildings).
- **Y (Vertical):** Street ground at `0.0`, Concourse floor at `5.5`, Viaduct deck at `11.5`, Platform walking surface at `12.25`, Train floor at `12.28`, Canopy roof at `18.2`.
- **Z (Corridor Route):** `0.0 m` at Uttara North advancing south (`+Z`) by `280 m` per station up to `4200 m` at Motijheel, plus the locked Kamalapur extension stub at `4480 m`.

## Core Modules
- `core/` (`Application`, `Config`, `GLHeaders`, `FrameState`): GLUT window lifecycle, clamped delta-time loop, CLI flags, BMP screenshot capture.
- `utils/` (`MathUtils`, `DataLoader`): `Vec3`, `Color`, `AABB`, deterministic hash, zero-dependency external JSON loader for `data/stations.json`, `data/route_line6.json`, and `data/fare_matrix.json`.
- `render/` (`Textures`, `Renderer`, `LightingSystem`, `Camera`): Procedural OpenGL textures, display-list friendly fixed-pipeline primitives, frustum plane culling, Day/Sunset/Night lighting, and 8-mode passenger + aerial Drone camera system.
- `route/` & `station/` (`MetroRoute`, `Station`, `StationBuilder`): Shared route data for viaduct/catenary and trains; modular 3-level station display lists with animated escalators, AFC gates, and synchronized half-height PSDs.
- `world/` (`CityWorld`): 17 district chunks with Day/Night/LOD display lists, Dhaka landmarks, and 165 animated road vehicles.
- `train/` (`TrainCoach`, `MetroTrain`, `TrainController`): Single modular coach instanced 6 times per train with open panoramic windows and 8-state operational state machine running on both southbound and northbound tracks.
- `passenger/` (`PassengerAvatar`, `PlayerController`, `CompanionController`): Articulated Tushar, Afia (female), and Bulbul avatars with breadcrumb companion following and smooth 3-level floor/escalator and train-interior transitions.
- `ticketing/` (`Ticketing`, `AFCGate`): Virtual Rapid Pass card, TVM/AVM purchase & recharge, AFC entry/exit validation, and configurable demo fare calculator.
- `simulation/` (`CollisionSystem`, `GameManager`, `SoundSystem`): Horizontal barrier/gate/PSD collision, proximity interaction prompts, 12-stage journey state machine, and real-time `winmm` VVVF metro audio synthesis.
- `ui/` & `input/` (`HUD`, `InputManager`): Orthographic HUD, Drone Telemetry overlay, 16-station Route Map modal, TVM modal, Journey Summary Receipt, and keyboard/mouse/drone flight handling.
