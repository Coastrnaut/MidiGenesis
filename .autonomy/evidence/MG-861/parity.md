# MG-861 parity record: Python reference oracles beside the C++ oracles

C++ oracles at revision `a7652d00342266167b7ba04449bef6617028c9e2` (branch feat/mg-861-oracles-part2, before the switching commit), slot Release build
(Windows x64, MSVC); Python 3.12 with `python -I`. Driver: `parity-run.sh` (this folder), which runs both programs on
the same inputs and compares exit code and output bytes; raw table: `parity-results.tsv`. Offline; no provider; no
credentials.

Inputs: the product reference exports made by the existing CTest fixtures (cli.midi_export, cli.av_package, cli.export,
test_export, test_production_midi, test_visual), the committed planted files under `tests/oracles/fileformat/planted/`,
tampered production copies made by `tests/oracles/fileformat/ProductionNegative.cmake`, and one-line edits of feed, av
manifest and bundle copies.

**Summary: 57 cases; exit codes identical 57/57; output bytes identical 45/57.** The other 12 cases
differ only in text the Python interpreter adds (a traceback around the same reason text: 9 corrupt files, 2 bundle
assertions) or in the CR of a CMake `message()` line (negative-control driver vs harness, same text). The reason or
defect text is the same in every case (listed below). Covered: all 11 switched CTest names (clean runs), 20 reader
dumps byte-identical (the planted valid file and every exported MIDI file of the production, CLI bundle and AV
exports), and every planted negative case of the ported tests.

| # | Case | Python exit | C++ exit | Verdict | Python (last line) | C++ (last line) |
|---|---|---|---|---|---|---|
| 1 | production_midi | 0 | 0 | identical | `production ok: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=0` | `production ok: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=0` |
| 2 | production_midi_fixture | 0 | 0 | identical | `production ok: files=5 notes=13 keyswitches=8 lane_events=78 mismatches=0` | `production ok: files=5 notes=13 keyswitches=8 lane_events=78 mismatches=0` |
| 3 | production_midi_noproject | 0 | 0 | identical | `production ok: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=0` | `production ok: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=0` |
| 4 | smf_reader_selftest | 0 | 0 | identical | `smf_reader_selftest: OK (9 corrupt inputs rejected)` | `smf_reader_selftest: OK (9 corrupt inputs rejected)` |
| 5 | tempo_map | 0 | 0 | identical | `tempo_map_oracle: OK cases=5 probes=35 inverse=18` | `tempo_map_oracle: OK cases=5 probes=35 inverse=18` |
| 6 | visual_fixture | 0 | 0 | identical | `fixture ok: v1 beats=16 sections=2 onsets=22 frames@30=281` | `fixture ok: v1 beats=16 sections=2 onsets=22 frames@30=281` |
| 7 | visual_av | 0 | 0 | identical | `av ok: wav 44100 Hz 2584260 frames, 5 alignment points, onsets=1043, frames@30=1728` | `av ok: wav 44100 Hz 2584260 frames, 5 alignment points, onsets=1043, frames@30=1728` |
| 8 | visual_av_delayed | 0 | 0 | identical | `av ok: wav 48000 Hz 496001 frames, 3 alignment points, onsets=10, frames@30=281` | `av ok: wav 48000 Hz 496001 frames, 3 alignment points, onsets=10, frames@30=281` |
| 9 | visual_feed_alignment | 0 | 0 | identical | `alignment ok: frames=1758 section_cues=4 beat_cues=96 mismatches=0` | `alignment ok: frames=1758 section_cues=4 beat_cues=96 mismatches=0` |
| 10 | export_bundle | 0 | 0 | identical | `bundle oracle OK: 7 tracks, 1043 notes, 100.00 BPM, wav 58.600s` | `bundle oracle OK: 7 tracks, 1043 notes, 100.00 BPM, wav 58.600s` |
| 11 | cli_bundle | 0 | 0 | identical | `bundle oracle OK: 8 tracks, 6970 notes, 128.00 BPM, wav 301.000s` | `bundle oracle OK: 8 tracks, 6970 notes, 128.00 BPM, wav 301.000s` |
| 12 | dump_1_valid | 0 | 0 | identical | `(JSON dump, 111 lines)` | `(JSON dump, 111 lines)` |
| 13 | dump_2_composition | 0 | 0 | identical | `(JSON dump, 13735 lines)` | `(JSON dump, 13735 lines)` |
| 14 | dump_3_full_composition | 0 | 0 | identical | `(JSON dump, 90818 lines)` | `(JSON dump, 90818 lines)` |
| 15 | dump_4_01_drums | 0 | 0 | identical | `(JSON dump, 24060 lines)` | `(JSON dump, 24060 lines)` |
| 16 | dump_5_02_bass | 0 | 0 | identical | `(JSON dump, 15070 lines)` | `(JSON dump, 15070 lines)` |
| 17 | dump_6_03_piano | 0 | 0 | identical | `(JSON dump, 8830 lines)` | `(JSON dump, 8830 lines)` |
| 18 | dump_7_04_lead | 0 | 0 | identical | `(JSON dump, 12106 lines)` | `(JSON dump, 12106 lines)` |
| 19 | dump_8_05_strings | 0 | 0 | identical | `(JSON dump, 3006 lines)` | `(JSON dump, 3006 lines)` |
| 20 | dump_9_06_pad | 0 | 0 | identical | `(JSON dump, 4800 lines)` | `(JSON dump, 4800 lines)` |
| 21 | dump_10_07_arpeggio | 0 | 0 | identical | `(JSON dump, 23390 lines)` | `(JSON dump, 23390 lines)` |
| 22 | dump_11_alternative_arrangement | 0 | 0 | identical | `(JSON dump, 90909 lines)` | `(JSON dump, 90909 lines)` |
| 23 | dump_12_alternative_bass | 0 | 0 | identical | `(JSON dump, 84162 lines)` | `(JSON dump, 84162 lines)` |
| 24 | dump_13_alternative_melody | 0 | 0 | identical | `(JSON dump, 88166 lines)` | `(JSON dump, 88166 lines)` |
| 25 | dump_14_piece | 0 | 0 | identical | `(JSON dump, 14294 lines)` | `(JSON dump, 14294 lines)` |
| 26 | dump_15_01-drums | 0 | 0 | identical | `(JSON dump, 3417 lines)` | `(JSON dump, 3417 lines)` |
| 27 | dump_16_02-bass | 0 | 0 | identical | `(JSON dump, 2253 lines)` | `(JSON dump, 2253 lines)` |
| 28 | dump_17_03-lead | 0 | 0 | identical | `(JSON dump, 1577 lines)` | `(JSON dump, 1577 lines)` |
| 29 | dump_18_04-pad | 0 | 0 | identical | `(JSON dump, 719 lines)` | `(JSON dump, 719 lines)` |
| 30 | dump_19_05-arpeggio | 0 | 0 | identical | `(JSON dump, 3423 lines)` | `(JSON dump, 3423 lines)` |
| 31 | dump_20_06-chords | 0 | 0 | identical | `(JSON dump, 3215 lines)` | `(JSON dump, 3215 lines)` |
| 32 | corrupt_bad_magic | 1 | 1 | exit-equal-text-differs | `SmfError: missing MThd header` | `smf dump FAILED: missing MThd header` |
| 33 | corrupt_data_after_eot | 1 | 1 | exit-equal-text-differs | `SmfError: data after End Of Track` | `smf dump FAILED: data after End Of Track` |
| 34 | corrupt_five_byte_vlq | 1 | 1 | exit-equal-text-differs | `SmfError: variable-length quantity longer than 4 bytes` | `smf dump FAILED: variable-length quantity longer than 4 bytes` |
| 35 | corrupt_missing_data_byte | 1 | 1 | exit-equal-text-differs | `SmfError: truncated channel message` | `smf dump FAILED: truncated channel message` |
| 36 | corrupt_no_end_of_track | 1 | 1 | exit-equal-text-differs | `SmfError: track without End Of Track` | `smf dump FAILED: track without End Of Track` |
| 37 | corrupt_no_running_status | 1 | 1 | exit-equal-text-differs | `SmfError: running status without a previous channel status` | `smf dump FAILED: running status without a previous channel status` |
| 38 | corrupt_smpte | 1 | 1 | exit-equal-text-differs | `SmfError: SMPTE division not supported by this oracle` | `smf dump FAILED: SMPTE division not supported by this oracle` |
| 39 | corrupt_track_count | 1 | 1 | exit-equal-text-differs | `SmfError: header declares 3 tracks, found 1` | `smf dump FAILED: header declares 3 tracks, found 1` |
| 40 | corrupt_truncated_chunk | 1 | 1 | exit-equal-text-differs | `SmfError: chunk overruns file` | `smf dump FAILED: chunk overruns file` |
| 41 | tempo_mutated | 1 | 1 | identical | `ERROR ppq960_many_changes us 900000: tick 1920 != 1921` | `ERROR ppq960_many_changes us 900000: tick 1920 != 1921` |
| 42 | visual_v2 | 1 | 1 | identical | `FAIL: Refused: unsupported version 2` | `FAIL: Refused: unsupported version 2` |
| 43 | visual_v1_string | 1 | 1 | identical | `FAIL: Refused: unsupported version '1'` | `FAIL: Refused: unsupported version '1'` |
| 44 | visual_schema_x | 1 | 1 | identical | `FAIL: Refused: unknown schema` | `FAIL: Refused: unknown schema` |
| 45 | tampered_note_count | 1 | 1 | identical | `production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=1` | `production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=1` |
| 46 | tampered_keyswitch_count | 1 | 1 | identical | `production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=1` | `production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=1` |
| 47 | tampered_last_tick | 1 | 1 | identical | `production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=1` | `production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=1` |
| 48 | tampered_end_tick | 1 | 1 | identical | `production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=1` | `production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=1` |
| 49 | tampered_flipped_stem_byte | 1 | 1 | identical | `production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=2` | `production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=2` |
| 50 | tampered_stem_is_not_conductor_track | 1 | 1 | identical | `production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=4` | `production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=4` |
| 51 | production_midi_negative | 0 | 0 | exit-equal-text-differs | `production_oracle_negative: OK (6 tampered exports rejected)` | `production_oracle_negative: OK (6 tampered exports rejected)` |
| 52 | tampered_feed_frames | 1 | 1 | identical | `alignment FAILED: mismatches=1` | `alignment FAILED: mismatches=1` |
| 53 | tampered_feed_cues | 1 | 1 | identical | `alignment FAILED: mismatches=2` | `alignment FAILED: mismatches=2` |
| 54 | tampered_av_extra_file | 1 | 1 | identical | `FAIL: AssertionError: unexpected files ['av_manifest.json', 'composition.mid', 'extra.txt', 'preview.wav', 'visual_events.json']` | `FAIL: AssertionError: unexpected files ['av_manifest.json', 'composition.mid', 'extra.txt', 'preview.wav', 'visual_events.json']` |
| 55 | tampered_av_alignment | 1 | 1 | identical | `FAIL: AssertionError: alignment sample {'kind': 'first_onset', 'label': '', 'sample': 1, 'seconds': 0.0, 'tick': 0}` | `FAIL: AssertionError: alignment sample {'kind': 'first_onset', 'label': '', 'sample': 1, 'seconds': 0.0, 'tick': 0}` |
| 56 | tampered_bundle_note_count | 1 | 1 | exit-equal-text-differs | `AssertionError: note count mismatch` | `bundle oracle FAILED: note count mismatch` |
| 57 | tampered_bundle_hash | 1 | 1 | exit-equal-text-differs | `AssertionError: hash mismatch full_composition.mid` | `bundle oracle FAILED: hash mismatch full_composition.mid` |

## Defect lines of the planted negative cases

### corrupt_bad_magic (Python exit 1, C++ exit 1, exit-equal-text-differs)

C++:
```text
smf dump FAILED: missing MThd header
```
Python (last 2 lines):
```text
    raise SmfError("missing MThd header")
SmfError: missing MThd header
```

### corrupt_data_after_eot (Python exit 1, C++ exit 1, exit-equal-text-differs)

C++:
```text
smf dump FAILED: data after End Of Track
```
Python (last 2 lines):
```text
    raise SmfError("data after End Of Track")
SmfError: data after End Of Track
```

### corrupt_five_byte_vlq (Python exit 1, C++ exit 1, exit-equal-text-differs)

C++:
```text
smf dump FAILED: variable-length quantity longer than 4 bytes
```
Python (last 2 lines):
```text
    raise SmfError("variable-length quantity longer than 4 bytes")
SmfError: variable-length quantity longer than 4 bytes
```

### corrupt_missing_data_byte (Python exit 1, C++ exit 1, exit-equal-text-differs)

C++:
```text
smf dump FAILED: truncated channel message
```
Python (last 2 lines):
```text
    raise SmfError("truncated channel message")
SmfError: truncated channel message
```

### corrupt_no_end_of_track (Python exit 1, C++ exit 1, exit-equal-text-differs)

C++:
```text
smf dump FAILED: track without End Of Track
```
Python (last 2 lines):
```text
    raise SmfError("track without End Of Track")
SmfError: track without End Of Track
```

### corrupt_no_running_status (Python exit 1, C++ exit 1, exit-equal-text-differs)

C++:
```text
smf dump FAILED: running status without a previous channel status
```
Python (last 2 lines):
```text
    raise SmfError("running status without a previous channel status")
SmfError: running status without a previous channel status
```

### corrupt_smpte (Python exit 1, C++ exit 1, exit-equal-text-differs)

C++:
```text
smf dump FAILED: SMPTE division not supported by this oracle
```
Python (last 2 lines):
```text
    raise SmfError("SMPTE division not supported by this oracle")
SmfError: SMPTE division not supported by this oracle
```

### corrupt_track_count (Python exit 1, C++ exit 1, exit-equal-text-differs)

C++:
```text
smf dump FAILED: header declares 3 tracks, found 1
```
Python (last 2 lines):
```text
    raise SmfError("header declares %d tracks, found %d" % (ntrks, len(tracks)))
SmfError: header declares 3 tracks, found 1
```

### corrupt_truncated_chunk (Python exit 1, C++ exit 1, exit-equal-text-differs)

C++:
```text
smf dump FAILED: chunk overruns file
```
Python (last 2 lines):
```text
    raise SmfError("chunk overruns file")
SmfError: chunk overruns file
```

### tempo_mutated (Python exit 1, C++ exit 1, identical)

C++:
```text
ERROR constant_120_ppq480 tick 2407: us 7521875/3 != 7521876/3
ERROR ppq960_many_changes us 900000: tick 1920 != 1921
```

### visual_v2 (Python exit 1, C++ exit 1, identical)

C++:
```text
FAIL: Refused: unsupported version 2
```

### visual_v1_string (Python exit 1, C++ exit 1, identical)

C++:
```text
FAIL: Refused: unsupported version '1'
```

### visual_schema_x (Python exit 1, C++ exit 1, identical)

C++:
```text
FAIL: Refused: unknown schema
```

### tampered_note_count (Python exit 1, C++ exit 1, identical)

C++:
```text
MISMATCH stem 1.note_count: got 223 want 222
production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=1
```

### tampered_keyswitch_count (Python exit 1, C++ exit 1, identical)

C++:
```text
MISMATCH stem 1.keyswitch_count: got 1 want 0
production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=1
```

### tampered_last_tick (Python exit 1, C++ exit 1, identical)

C++:
```text
MISMATCH stem 1.last_tick: got 38341 want 38340
production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=1
```

### tampered_end_tick (Python exit 1, C++ exit 1, identical)

C++:
```text
MISMATCH end_tick: got 46081 want 46080
production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=1
```

### tampered_flipped_stem_byte (Python exit 1, C++ exit 1, identical)

C++:
```text
MISMATCH stem 1.sha256: got '90315effcdd2c2c1ccb7c8e61d3f72de15545963503be366f2a058c9b9ad84e6' want '9dcbce2e0879958b1457260693a5bf5da01f43c1a337eb7cdd892adf251b9aac'
MISMATCH stem 1.track_chunk: got False want True
production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=2
```

### tampered_stem_is_not_conductor_track (Python exit 1, C++ exit 1, identical)

C++:
```text
MISMATCH stem 1.sha256: got '70303e9075f954ad7bad161a57b0daa9c39513895afcdc8f35efdec38d44232e' want '9dcbce2e0879958b1457260693a5bf5da01f43c1a337eb7cdd892adf251b9aac'
MISMATCH stem 1.bytes: got 9468 want 2258
MISMATCH stem 1.tracks: got 7 want 2
MISMATCH stem 1.first_track_name: got ['Untitled'] want ['drums']
production FAILED: files=7 notes=1040 keyswitches=5 lane_events=78 mismatches=4
```

### tampered_feed_frames (Python exit 1, C++ exit 1, identical)

C++:
```text
MISMATCH frames 1759 != 1758
alignment FAILED: mismatches=1
```

### tampered_feed_cues (Python exit 1, C++ exit 1, identical)

C++:
```text
MISMATCH section[0] label/slot
MISMATCH beat[1] sample 26461 != 26460
alignment FAILED: mismatches=2
```

### tampered_av_extra_file (Python exit 1, C++ exit 1, identical)

C++:
```text
FAIL: AssertionError: unexpected files ['av_manifest.json', 'composition.mid', 'extra.txt', 'preview.wav', 'visual_events.json']
```

### tampered_av_alignment (Python exit 1, C++ exit 1, identical)

C++:
```text
FAIL: AssertionError: alignment sample {'kind': 'first_onset', 'label': '', 'sample': 1, 'seconds': 0.0, 'tick': 0}
```

### tampered_bundle_note_count (Python exit 1, C++ exit 1, exit-equal-text-differs)

C++:
```text
bundle oracle FAILED: note count mismatch
```
Python (last 2 lines):
```text
           ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
AssertionError: note count mismatch
```

### tampered_bundle_hash (Python exit 1, C++ exit 1, exit-equal-text-differs)

C++:
```text
bundle oracle FAILED: hash mismatch full_composition.mid
```
Python (last 2 lines):
```text
           ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
AssertionError: hash mismatch full_composition.mid
```

## Standing parity check

`governance.r6_oracle_smf_parity` (`tests/oracles/fileformat/OracleSmfParity.cmake`) re-checks 23 of these verdicts
from `tests/oracles/fileformat/parity-baseline.json` after the Python files are deleted (exact text for planted inputs,
line patterns for product exports). Planted check of the check: changing the recorded refusal line of `visual_v2` to
`unsupported version 3` made it fail (`FAIL visual_v2: exit 1 (recorded 1)`); the baseline was restored unchanged.

## Kept file

`tests/oracles/smf_reader_independent.py` stays only as the module imported by `scripts/daw/reaper_report_compare.py` and
`scripts/daw/ableton_report_compare.py` (governance.daw_reaper_reports, governance.daw_ableton_reports) until MG-862 ports
them to the C++ SMF oracle (reversible lead decision, plan A1). After the switching commit no CTest runs it as an oracle.
