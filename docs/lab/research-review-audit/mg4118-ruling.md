# Ruling MG-4118: the analyses of E51 and E44 name the file when a key is missing

Research lead, 2026-12-23, 04:47 EST. Code read at main; records of E51 counted with `mg4118/e51_findings.py`.

**Did the recorded E51 run hold a finding without `rule_id`? No.** Every finding has one:

| Source | Findings | Without a rule |
|---|---|---|
| theory check, voice | 1,920 | 0 |
| theory check, cadence, chord map | 480 | 0 |
| theory check, cadence, realised notes (not used by the analysis) | 448 | 0 |
| independent reference | 7,205 | 0 |
| labels, expected | 7,296 | 0 |

A planted reference finding without the key was found by the count. The recorded result of E51 is therefore not touched by this fault, and it needs no line in a new entry.

**Both proposals are agreed.**

1. `keys()` stops with exit 5 and names the file and the key when `rule_id` is missing **or is not text** (e51.cpp:119). A finding with the name of another rule is still passed over: that is the purpose of the line.
2. In the other eight places only the message changes.

**One more place of the same kind:** `family()` treats a chord map without the key `findings` as a refusal by the program ("cadence_refused"), and goes on. A missing key should stop too. An explicit `null` stays a refusal. In the record all 480 chord maps have a list, so this changes no recorded result either.

**Proof:** no number, order or rounding changes. Where the tool can analyse a copy of a recorded folder, the result files before and after are byte-identical. The recorded folders are never written to. One red test for each place.
