# Contract: near-duplicate grouping, suppression and section queries

- `groupIdenticalCandidates` JSON: `{"groups":[{"name":"039","members":["039",...,"044"],"fingerprint_known":true}], "version":"mg-2701/1"}`.
- `suppressNearDuplicates` JSON: `{"representation":"interval","n":6,"threshold":0.8,"entries":[{"id":"1","decision":"kept"},{"id":"2","decision":"dropped","near_duplicate_of":"1","resemblance":1.0}]}`; a kept candidate after the first lists its highest resemblance to a kept one, or "unknown"; the first one lists none; `originality.bad_options` for a threshold outside (0, 1].
- `similarSections` text: "verse 1 (bar 1) ~ verse 2 (bar 17): interval 1.000, contour 1.000, onset 0.875 -- verse repeat (threshold 0.8)"; "unknown" for an empty side; "no declared sections" when none. The word "copy" never appears.
- Flag-rate table: one row per (copy type, representation): "transposed interval n=6 threshold 0.8: 24/24 flagged (1.000)", then ", N unknown" and ", N left out" when not zero.
