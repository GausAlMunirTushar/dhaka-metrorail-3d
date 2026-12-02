# Dhaka Metro Rail 3D — Interactive City & MRT Line-6 Simulator

An interactive 3D Dhaka Metro Rail (**MRT Line-6**) passenger journey & aerial city simulator built with **C++17**, **OpenGL Fixed Pipeline**, **FreeGLUT**, **GLU**, and **CMake** (Windows desktop).

Walk with three distinct team-member avatars (**Tushar**, **Afia**, and **Bulbul**) along a lively Dhaka avenue underneath the elevated concrete viaduct, ride the animated escalators into any of the **16 operational MRT Line-6 stations** (Uttara North to Motijheel, plus the clearly marked **Kamalapur** future extension stub), buy/top-up a virtual **Rapid Pass**, tap through animated **AFC gates**, wait behind synchronized **Platform Screen Doors (PSDs)**, board a **6-car Dhaka Metro train**, watch Dhaka city pass outside the panoramic windows, alight, tap out, and soar above the corridor in **real-life Drone Views**!

## Key Features
- **All 16 Operational MRT Line-6 Stations + Locked Kamalapur Extension:** Loaded externally from `data/stations.json` in exact DMTCL order (`01 Uttara North` through `16 Motijheel`, plus `17 Kamalapur — Future Extension`).
- **Real-Life 3-Level Modular Stations:** Street entrance (`Y = 0`) → Animated Escalators → Concourse (`Y = 5.5` with Ticket Counter, TVM/AVM kiosks, Customer Service, Route Board, animated AFC Entry/Exit gates) → Elevated Side Platforms (`Y = 12.25` with synchronized half-height PSDs, yellow tactile safety line, benches, PID displays, curved metal canopy).
- **Six-Car Dhaka Metro Train (Bidirectional):** Instanced 6-car Kawasaki–Mitsubishi inspired consist (white stainless body, red/green livery, 1500V DC roof pantographs, HVAC pods, headlights, walkable interior with seats/poles/ceiling LEDs and open panoramic windows looking onto Dhaka city) + opposing parallel train.
- **Three Team-Member Avatars:** **Tushar** (male), **Afia** (female), and **Bulbul** (male) with distinct attire, hairstyles, articulated walking/seated animations, companion trail-following, and avatar switching (`C`).
- **Complete 12-Stage Rapid Pass & AFC Journey:** Buy virtual Rapid Pass, recharge at TVM, tap in (prevents double tap-in & insufficient balance), ride to destination, tap out with configurable demo fare matrix (`data/fare_matrix.json`), and view the Journey Summary Receipt.
- **Real-Life Drone Views & Multi-Camera System:**
  - `1` / `2` / `F`: First-Person & Third-Person passenger views
  - `3`: **Free Quadcopter Drone** (smooth inertia flight + aerial telemetry HUD)
  - `4`: **Cinematic Train-Tracking Drone**
  - `5`: **Dhaka Corridor Flyover Drone**
  - `6`: **Driver's Cab View**
  - `7`: **Dhaka Street Traffic Up-View**
  - `8`: **Station Concourse Showcase**
- **Dhaka City Corridor & Lighting:** District landmarks (Uttara lake, Mirpur 10 hub, Agargaon/Bijoy Sarani plaza, Farmgate park & footover, Shahbag/DU heritage campus, Motijheel skyscrapers), 165 animated Dhaka road vehicles (buses, green CNGs, cars, bikes, rickshaws), and **Day / Golden Sunset / Dhaka Night** lighting (`N`).
- **Procedural VVVF Metro Sound System:** Real-time Windows `winmm` synthesis of electric VVVF traction motor hum, viaduct glide, door chimes, station arrival jingle, AFC Rapid Pass beeps, and Dhaka street ambience (zero external audio files).

## Controls

| Key | Action |
|---|---|
| `W / A / S / D` | Walk (Passenger) / Fly horizontal (Free Drone) |
| `Shift` | Run / Drone Sport Mode Boost |
| `Mouse Drag` | Look around / Drone gimbal |
| `Mouse Wheel` | Zoom (FOV) |
| `E` | Interact (TVM, AFC Gate, Board/Alight, Sit on Train) |
| `F` | Toggle First-Person / Third-Person |
| `1` / `2` | First-Person / Third-Person (3 Avatars) |
| `3` / `4` / `5` | **Free Drone** / **Train-Tracking Drone** / **Corridor Flyover Drone** |
| `6` / `7` / `8` | Cab View / Street Traffic View / Station Concourse View |
| `Q / E`, `R / G` (`PgUp/Dn`) | Drone Yaw / Climb & Descend (in Free Drone mode `3`) |
| `C` | Switch active avatar (**Tushar** / **Afia** / **Bulbul**) |
| `M` | Open interactive 16-station Route Map & Destination picker |
| `,` / `.` (`<` / `>`) | Tour previous / next station across all 16 operational MRT Line-6 stations |
| `L` | Play spoken Dhaka Metro PA announcement (*"This train is bound for Motijheel. Next station..."*) |
| `Tab` | Journey Status & Rapid Pass Card overview |
| `N` | Cycle Lighting: **Day → Golden Sunset → Dhaka Night** |
| `V` | Cycle Simulation Speed (`×1 / ×2 / ×4 / ×0.5`) |
| `T` | Advance approaching train / skip dwell |
| `U`, `[` / `]` | Mute / Unmute sound, Volume Down / Up |
| `H` / `F12` | Toggle HUD / Save BMP screenshot |
| `ESC` | Pause & Game Modes Menu (`Passenger Journey`, `Full 16-Station Tour`, `Free Explore`) |

## Building on Windows (MSYS2 UCRT64)

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
.\build\DhakaMetroSim.exe
```

CMake automatically copies `libfreeglut.dll` and the `data/` directory into `build/`, creating a portable Windows build.

> **Disclaimer:** This is an academic Computer Graphics Lab visual recreation inspired by Dhaka Metro Rail (MRT Line-6) and Rapid Pass. All fares in `data/fare_matrix.json` are configurable educational demo values and not official DMTCL tariffs.
