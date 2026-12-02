# Test Plan & Acceptance Criteria — Dhaka Metro Rail 3D

## Automated Tests
1. **Clean CMake + Ninja Build:** Verify zero errors/warnings under `-Wall -Wextra -Wpedantic` and confirm `build/DhakaMetroSim.exe`, `build/libfreeglut.dll`, and `build/data/*.json` exist.
2. **Train State-Machine Log Verification:** Run `DhakaMetroSim.exe --log --speed 4 --exit-after 10 --mute` and verify clean transitions through `APPROACHING -> BRAKING -> STOPPED -> DOORS_OPEN -> DWELL -> DOORS_CLOSING -> DEPARTING -> CRUISING`.
3. **Visual Screenshot Verification:** Capture and inspect BMP frames for Street View (`--view 7`), Station Concourse (`--view 8`), Drone Train-Tracking (`--view 4`), Corridor Flyover Drone (`--view 5`), and Dhaka Night Mode (`--view 4 --night`).

## Manual Passenger Journey Checklist (PRD Section 21)
- [ ] Start at Mirpur 10 street entrance with **Tushar**, **Afia** (female), and **Bulbul** visible together.
- [ ] Walk up animated street escalator to concourse (`Y = 5.5`) with companions following.
- [ ] Attempt AFC Entry Gate without card -> verify gate stays closed with error beep/message.
- [ ] Interact (`E`) at TVM -> buy virtual Rapid Pass (`1`) and recharge (`2`/`3`/`4`).
- [ ] Tap in at Entry AFC Gate (`E`) -> verify green LED, beep, animated flap open, and double tap-in blocked.
- [ ] Ascend escalator to elevated platform (`Y = 12.25`) -> watch 6-car train stop, align, and open PSD + train doors.
- [ ] Board with all 3 avatars -> sit/stand inside, view passing Dhaka city landmarks & traffic through open coach windows.
- [ ] Test Drone Views (`3` Free Drone flight + telemetry, `4` Train Tracker, `5` Corridor Flyover) and Day/Sunset/Night (`N`).
- [ ] Open Route Map (`M`) -> verify all 16 operational stations in order + locked Kamalapur extension.
- [ ] Alight at destination -> descend to concourse -> tap out at Exit AFC Gate -> descend to street -> verify Journey Summary Receipt.
