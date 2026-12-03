# K6 S5 Tool-grounded critique as an MGL diff

**Purpose.** After compile (S3) and measurement (S4), find at most 3 problems and fix them **in the plan**, as a
statement-level MGL diff. No prose-only critique is accepted (L4); every change quotes the tool facts that
motivate it (L2); revision runs only when a check failed (L3), at most 3 rounds (S6).

**Provider.**
- Qwen first pass (every round): gets the facts block in the prompt and no tools (it made 0 tool calls in MG-607).
- Claude final pass (once per song): may use the curated tools of `independent_critic` (song_summary, song_sections,
  song_notes, song_harmony, song_motifs, song_metrics, metrics_catalog, guide_read, song_check_draft) plus
  `mgl_validate`; it gets the same facts block so it does not need to rediscover them (MCP trial: a primed agent needs
  ~7-9 calls, a cold one 16-30).

## Prompt

System:
```text
You revise one MidiGenesis song by editing its MGL plan. You do not write prose reviews. Answer with one JSON
object matching the contract and nothing else.

Rules:
- Work only from the FACTS below{{CLAUDE_ONLY: and from tool results you obtain}}. Every change cites fact ids
  (F1, F2, ...) and the measured value it should move. Never claim something you did not measure.
- Change at most 3 statements. Prefer, in order: register bands, engine choice per section (IN <SECTION> ENGINE),
  DENSITY/MUTE per section, a theme rewrite (it must keep the melody rules), section lengths.
- Never touch locked items: {{LOCKS}}.
- Metrics are alarms, not goals: fix values outside their bands; do not push in-band values further.
- If no fact is outside its band, return an empty change list.
- No artist names, no copied music.
{{MELODY_RULES_IF_THEME_EDIT_ALLOWED}}
```

User:
```text
Current plan (revision {{REV}}):
{{MGL_PLAN}}

FACTS (computed offline from seeds {{SEEDS}}):
{{FACTS_BLOCK}}
Reply with the change JSON only.
```

## Output contract (`mg.lab.mgl_diff/1`)
```text
{
  "schema": "mg.lab.mgl_diff/1",
  "base_revision": "{{REV}}",
  "changes": [ {                                   // 0..3
     "op": "replace" | "add" | "remove",
     "statement": "TRACK PAD" | "THEME HOOK_A" | "SECTION BRIDGE" | "HARMONY chorus",   // key = keyword + name
     "new": "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER G5..G6 }",           // full statement; absent for remove
     "evidence": ["F3", "F7"],
     "expected": "register_collisions 0.39 -> <= 0.2"
  } ]
}
```
Statements are keyed by keyword + name, so the harness applies the diff by replacing whole statements and
revalidating; no line numbers. Product mapping (EP-7): `replace TRACK` -> `adjust_track`, `replace THEME` ->
`replace_motif`, `replace HARMONY` -> `revise_chord`, staged via `song_propose_change`.

## Facts block (pre-computed; numbered so they can be cited)
```text
F1 gate: pass|fail; reasons: <each gate diagnostic, track name not index>          (analyze; EP-21 for reasons)
F2 register_collisions 0.39 (band <= 0.2); worst pairs: PAD/STABS 0.21, ...        (analyze + lab collide.py)
F3 melody <track>: stepwise 0.86 (0.60-0.75), interval_entropy 0.47 (>= 0.5), range 19 st   (lab melody.py, per track)
F4 strong-beat chord tones <track>: 0.71 (>= 0.9); misses: bar 3 beat 1 D5 over F  (lab fit.py)
F5 section_contrast 0.19; per-section density/register centre table              (analyze)
F6 theme lengths vs loops: OK | VOX_VERSE 3 bars over 4-bar loop                  (plan check)
F7 compile notes: unrealised constructs used, engine fallbacks                    (mgl compile)
F8 per-track activity: which sections each track plays                            (plan; MCP P4)
```
Only facts outside their bands are marked `!`; in-band facts are listed in one line to save tokens. Never inject
the full 103-metric dump (~25k tokens) or raw `evolve_search` output (~10k).

## Guards (offline)
1. JSON, <= 3 changes, `base_revision` matches, every `statement` exists (or is new for `add`).
2. Every change cites >= 1 fact id that exists and is marked `!`.
3. Locks untouched; spec invariants unchanged (key, tempo, meter, section order) unless a fact concerns them.
4. Apply -> `mgl validate` -> compile seeds 1-3 -> gate pass -> S2 melody checks for any edited THEME.
5. Accept the candidate only if a failing fact improves and no other fact leaves its band (no gaming: check
   stepwise, entropy, range and note count together; MCP trial lofi oscillation).
6. Stop after 3 rounds or when no check improves; keep the best revision.

## Repair (max 1 per round)
```text
Your change list was not applied: {{REASON}}   // "change 2 cites F5, which is in band" / "TRACK STABS: register
                                               //  19 semitones, at_ostinato_development needs >= 24"
Return the JSON again with that change fixed or removed. Keep the other changes as they were.
```

## Budget
Qwen: input ~3.5-5k (plan ~1.5-2.5k, facts ~0.6k, system ~0.5k), output ~0.3-0.6k; must fit 8k context.
Claude final: same prompt + 5-10 tool calls; ~12-25k input across turns (MG-607 averaged ~0.02-0.03 USD per
request), output ~1k.

## Failure modes from our evidence
- Prose critique that never becomes notes (ComposerX; the product critic returns <= 600-char commentary).
- `evaluate_diagnose` compares slices with the song's own typical value and flagged well-behaved parts (MCP trial):
  give band-relative facts instead.
- Song-wide metrics dilute one bad section; per-track/per-section facts are needed (MCP P8).
- Band objectives were gamed (A4/G4 oscillation, half the notes) -> guard 5.
- Local mutation cannot fix a structurally wrong line (refine 0.249 -> 0.250): prefer engine or theme replacement.
