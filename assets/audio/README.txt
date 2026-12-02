# Dhaka Metro Rail 3D — Real Audio Assets Guide

Drop real `.mp3` or `.wav` recordings into the folders below and restart `DhakaMetroSim.exe` (no recompile needed!).
Any missing file automatically falls back to the built-in Female PA voice / procedural audio.

## 1. Real PA Announcements (`assets/audio/announcements/`) — `.mp3` or `.wav`
- `next_south_01.mp3` ... `next_south_16.mp3` : Southbound ("This train is bound for Motijheel. Next station, ...")
- `next_north_01.mp3` ... `next_north_16.mp3` : Northbound ("This train is bound for Uttara North. Next station, ...")
- `arrive_01.mp3` ... `arrive_16.mp3`         : Station arrival ("We are now arriving at ... Doors will open...")
- `station_01.mp3` ... `station_16.mp3`       : Station welcome when touring stations with `,` / `.`
- `doors_closing.mp3`                         : "Doors are closing. Please stand clear of the doors."

## 2. Real Sound Effects (`assets/audio/sfx/`) — PCM `.wav`
- `metro_motor_loop.wav`  : Seamless VVVF electric metro traction loop (pitch shifts automatically with train speed!)
- `door_chime.wav`        : Metro door closing warning beep
- `arrival_chime.wav`     : Station announcement jingle
- `afc_ok.wav`            : Rapid Pass AFC gate tap accept beep
- `afc_error.wav`         : Rapid Pass AFC gate insufficient-balance buzz
- `tvm_click.wav`         : Ticket machine UI button click

## 3. Real Dhaka Street Ambience (`assets/audio/ambience/`) — PCM `.wav`
- `dhaka_street_loop.wav` : Seamless Dhaka road traffic / city ambience loop
