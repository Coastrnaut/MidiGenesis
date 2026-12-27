# Research: MG-4193

## The fault on the base build (AC-1)

Programs: C:/GIT/MidiGenesis-tmp/studio-fb5dd0b012/bin (gated, read only). Project: the MG-4140 "Pressure kick, no
pressure" project (tests/fixtures/lanes/pressure-kick-quiet.mgl compiled), with the GTR track's controls set to
`[[0,1,7,200],[0,1,10,64],[240,0,130,0],[480,2,0,9000],[480,3,0,300]]` (kind 1 = controller, 0 = program, 2 = bend,
3 = channel pressure) and the content hash rewritten.

- `midigenesis export bad.mgproj --out bad.mid`: exit 0, lines `channel_plan`, `lane_route` x2, `port_file`, `wrote bad.mid
  sha256=78bf601062214c9d0ab61f80580722304502055ff46e18e1ef88c1ed2d1bdf0d`; no line about any value.
- Read back, track 2: program 30 at 0; controller 7 = **72**; controller 10 = 64; program **2** at 240; bend bytes 127 127
  (8191) at 480; channel pressure **44** at 480.
- Valid twin (`[[0,1,7,100],[0,1,10,64],[240,0,31,0],[480,2,0,4000],[480,3,0,50]]`): `wrote good.mid
  sha256=3500eff0a32be7d75180a66b724029e8bb81a60cee1aa3dbfcdf1267abe468c4`, values as given.

Refutation tried: the song check (src/core/validate.cpp:158-168) refuses such values, but loadProject
(src/core/project.cpp:205-219) and compositionFromJson (src/core/score.cpp:410-416) do not run it, and the export command
does not either. Note velocity and key are range-checked on load (score.cpp:406), so they reach the writer only from
songs in memory (generators, the API, the workspace before its check). The fault is real.

## Decisions

- Limit and name (spec Clarifications). Alternative: refuse the export; rejected, because files from other programs
  should still export, and the stored-song path already refuses.
- A separate report list and line prefix instead of describe(): makeExportDropReport indexes describe() lines by rewrite.
- Byte proof (FR-004): the valid twin's SHA-256 above, checked by cli.midi_value_limits; clamping is the identity on
  in-range values, and `& 0x7F` was too, so every valid song keeps its bytes.
