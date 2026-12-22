# Contract: round-trip tests (MG-3918)

| Test | Program argument | Passes when |
|------|------------------|-------------|
| `backlog.cap_0501.ac03_keep_editable_swell_breakpoint_throu` | `swell` | prints `controller_roundtrip_check swell: OK`; every control and note equal after V3 write and read; `order-swapped` refused |
| `backlog.cap_0501.ac04_keep_imported_cc_curve_export` | `curve` | prints `controller_roundtrip_check curve: OK`; the imported curve (>= 100 points, two at one tick) equal after export; outside the edited span equal; `resampled-curve` refused |

A failure prints the first differing event (track, index, expected, got) to stderr and returns 1.
