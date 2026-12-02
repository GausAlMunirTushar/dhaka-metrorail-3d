#pragma once

// ---------------------------------------------------------------------------
// Central configuration for Dhaka Metro Rail 3D Interactive City & MRT Line-6.
//
// Coordinate Convention (PRD Section 20):
//   X = lateral (West - / East +)
//   Y = vertical (Ground street at Y = 0.0, Concourse = 5.5, Platform = 12.25)
//   Z = route corridor (North -> South: 0 = Uttara North, +4200 = Motijheel)
// ---------------------------------------------------------------------------
namespace Config {

// Window
constexpr int WINDOW_WIDTH = 1360;
constexpr int WINDOW_HEIGHT = 820;
constexpr const char* WINDOW_TITLE = "Dhaka Metro Rail 3D - MRT Line-6 Interactive City & Passenger Simulator";
constexpr float MAX_DELTA_TIME = 0.08f;

// Corridor & Elevations
constexpr int OPERATIONAL_STATIONS = 16;
constexpr int TOTAL_STATION_NODES = 17; // 16 operational + Kamalapur (future extension)
constexpr float STATION_SPACING = 280.0f;
constexpr float CORRIDOR_START_Z = -180.0f;
constexpr float CORRIDOR_END_Z = 4560.0f;

constexpr float GROUND_Y = 0.0f;
constexpr float CONCOURSE_Y = 5.5f;
constexpr float VIADUCT_DECK_Y = 11.5f;
constexpr float RAIL_TOP_Y = 11.68f;
constexpr float PLATFORM_Y = 12.25f;
constexpr float TRAIN_FLOOR_Y = 12.28f;
constexpr float CANOPY_ROOF_Y = 18.2f;
constexpr float CATENARY_WIRE_Y = 16.45f;

// Lateral (X) Cross-Section
constexpr float SOUTHBOUND_TRACK_X = -2.15f; // Heading +Z (Uttara North -> Motijheel)
constexpr float NORTHBOUND_TRACK_X = +2.15f; // Heading -Z (Motijheel -> Uttara North)
constexpr float TRACK_GAUGE = 1.435f;        // Standard gauge (1435 mm)
constexpr float VIADUCT_HALF_W = 4.45f;

constexpr float PLATFORM_INNER_X = 3.85f;    // PSD line at +/- 3.85
constexpr float PLATFORM_OUTER_X = 9.35f;
constexpr float PLATFORM_HALF_LEN = 50.0f;   // 100 m long platforms (fits 6-car 90 m train)

constexpr float CONCOURSE_HALF_X = 16.0f;
constexpr float CONCOURSE_HALF_Z = 27.0f;
constexpr float AFC_LINE_Z_OFFSET = -2.0f;   // Unpaid: < -2, Paid: > -2

// Single-source-of-truth escalator geometry (shared by StationBuilder, Station, Collision, Player)
constexpr float STREET_ESC_X = 17.6f;        // Outer sidewalk bay (+/- 17.6), 100% clear of road lanes
constexpr float STREET_ESC_HALF_W = 1.6f;
constexpr float STREET_ESC_Z0 = -24.0f;      // Street bottom (Y = 0.0)
constexpr float STREET_ESC_Z1 = -8.0f;       // Concourse side-landing (Y = 5.5)
constexpr float CONCOURSE_LANDING_Z0 = -9.2f;
constexpr float CONCOURSE_LANDING_Z1 = -3.2f;

constexpr float PLAT_ESC_X = 7.1f;           // Paid concourse -> elevated platform (+/- 7.1)
constexpr float PLAT_ESC_HALF_W = 1.6f;
constexpr float PLAT_ESC_Z0 = 4.0f;          // Concourse bottom (Y = 5.5)
constexpr float PLAT_ESC_Z1 = 20.0f;         // Platform landing (Y = 12.25)

constexpr float ROAD_INNER_X = 4.6f;         // Dual carriageway beside central piers
constexpr float ROAD_OUTER_X = 16.0f;
constexpr float SIDEWALK_OUTER_X = 20.5f;
constexpr float BUILDING_START_X = 22.0f;

// Six-Car Dhaka Metro Train
constexpr int NUM_COACHES = 6;
constexpr float COACH_LENGTH = 14.4f;
constexpr float COACH_WIDTH = 2.95f;
constexpr float COACH_HEIGHT = 3.35f;
constexpr float COUPLER_GAP = 0.65f;
constexpr float TRAIN_TOTAL_LENGTH = NUM_COACHES * COACH_LENGTH + (NUM_COACHES - 1) * COUPLER_GAP; // 89.65 m
constexpr float WHEEL_RADIUS = 0.43f;

// Train Operations
constexpr float TRAIN_CRUISE_SPEED = 24.0f;      // m/s (~86 km/h)
constexpr float TRAIN_APPROACH_SPEED = 11.0f;
constexpr float TRAIN_ACCEL = 1.85f;             // m/s^2
constexpr float TRAIN_BRAKE = 2.25f;             // m/s^2
constexpr float TRAIN_DWELL_TIME = 10.0f;        // seconds at each station
constexpr float TRAIN_DOOR_TIME = 1.5f;

// Simulation speed multiplier (V key)
constexpr int SIM_SPEED_COUNT = 4;
constexpr float SIM_SPEEDS[SIM_SPEED_COUNT] = {1.0f, 2.0f, 4.0f, 0.5f};

// Player & Avatars
constexpr float PLAYER_WALK_SPEED = 6.2f;
constexpr float PLAYER_RUN_SPEED = 10.5f;
constexpr float PLAYER_EYE_HEIGHT = 1.66f;
constexpr float PLAYER_RADIUS = 0.38f;
constexpr float JUMP_VELOCITY = 5.4f;
constexpr float GRAVITY = 15.0f;
constexpr float INTERACT_RANGE = 3.2f;

// Camera & Drone
constexpr float FOV_DEFAULT = 58.0f;
constexpr float FOV_MIN = 24.0f;
constexpr float FOV_MAX = 84.0f;
constexpr float NEAR_PLANE = 0.25f;
constexpr float FAR_PLANE = 2600.0f;
constexpr float DRONE_SPEED = 42.0f;
constexpr float DRONE_BOOST_SPEED = 95.0f;
constexpr float DRONE_DAMPING = 5.5f;
constexpr float MOUSE_SENSITIVITY = 0.22f;

// LOD & Culling
constexpr float CHUNK_DETAIL_RADIUS = 620.0f;
constexpr float CHUNK_VISIBLE_RADIUS = 1350.0f;
constexpr float STATION_INTERIOR_RADIUS = 240.0f;

} // namespace Config
