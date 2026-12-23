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

## Four more cases (engineering's question, 05:40 EST)

Code read at 4872e7d6cb. Counted in the recorded run: 4,392 voice replies and 480 chord maps. None of the cases occurs, so no recorded result changes.

| Case | Ruling | Why |
|---|---|---|
| The asked family or `chord_map` is missing, and there is no error | **Stop, exit 5** | The program names a refusal with `error` (57 voice replies do). Without it the reply is broken, not refused |
| `findings` of a chord map is `null` | Stays a refusal | As ruled above |
| `findings` is neither a list nor `null` | **Stop, exit 5** | Today it counts as "the program found nothing" and lowers the score without a word. This is the worst of the four |
| `not_applicable` of a chord map is missing or is not a list | **Stop, exit 5** | It decides whether an empty list means "found nothing" or "does not apply" |
| `keys()` sees only passages with a scored rule | Stays | Findings of other passages enter no number |

A reply with `error` stays a refusal. For the voice family `not_applicable` is not read, so it needs no check. One red test for each stop, and one that a reply with `error` is still a refusal.

Two more points (chord map that is no object; the old recording without `not_applicable`): see [rulings-4278-4332-4162-4118.md](rulings-4278-4332-4162-4118.md).
