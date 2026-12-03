# MG-638 lab measurement (register collisions before/after the planner's suggestion)

Source revision: 9a14a05e7476cd6dafcfc8fdb5e58560ecbd7e68 plus the uncommitted MG-638 working tree (commit follows).
Command: python -I scripts/register_layout_measure.py --cli build/windows-msvc/Release/midigenesis.exe --out out/mg638-lab (seeds 1,2,3).
Plans: the 16 docs/lab/songs*/ *.mgl files, read only. as written = the lab's hand-made whole-mix layout; no layout = the same plan with every REGISTER removed.
Collision = arrangement.register_collisions: share of pitched notes (non-drum roles) overlapping in time a note of another pitched track within 2 semitones; mean over seeds 1-3 of the compiled song.
Metrics are guards, not quality judgements; nobody listened to the proposals.

| song | as written: before | after | chosen | no layout: before | after | chosen |
|---|---|---|---|---|---|---|
| boombap_corner_light_E | 0.015 | 0.015 | current | 0.355 | 0.017 | lanes |
| boombap_corner_light_H | 0.033 | 0.033 | current | 0.269 | 0.035 | lanes_under |
| cinematic_first_light_E | 0.013 | 0.013 | current | 0.355 | 0.096 | lanes |
| cinematic_first_light_H | 0.027 | 0.004 | octaves | 0.351 | 0.010 | lanes |
| deephouse_after_hours_E | 0.049 | 0.003 | lanes_under | 0.264 | 0.003 | lanes_under |
| deephouse_after_hours_H | 0.018 | 0.018 | current | 0.320 | 0.021 | lanes |
| folk_hill_road_E | 0.085 | 0.085 | current | 0.145 | 0.135 | lanes_under |
| folk_hill_road_H | 0.131 | 0.111 | lanes | 0.144 | 0.111 | lanes |
| lofi_window_seat_E | 0.308 | 0.129 | octaves | 0.305 | 0.129 | octaves |
| lofi_window_seat_H | 0.220 | 0.042 | lanes | 0.220 | 0.042 | lanes |
| neosoul_slow_hours_E | 0.142 | 0.042 | lanes_under | 0.521 | 0.042 | lanes_under |
| neosoul_slow_hours_H | 0.042 | 0.026 | lanes_under | 0.561 | 0.026 | lanes_under |
| pop_paper_planes_E | 0.373 | 0.022 | lanes_under | 0.310 | 0.022 | lanes_under |
| pop_paper_planes_H | 0.369 | 0.048 | lanes_under | 0.351 | 0.048 | lanes_under |
| synthwave_night_drive_E | 0.128 | 0.075 | octaves | 0.519 | 0.171 | lanes_octaves |
| synthwave_night_drive_H | 0.111 | 0.050 | octaves | 0.503 | 0.145 | lanes_octaves |

songs measured: 16 of 16; as written never worse: True; as written strictly lower: 11; no layout above 0.05: 16, all lowered: True
