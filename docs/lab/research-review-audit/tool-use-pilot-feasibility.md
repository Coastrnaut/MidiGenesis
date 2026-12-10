# Tool-use pilot on full songs: design and feasibility (answer to the owner's question, 2026-12-10)

Owner, PM session, ~11:00 EST (the PM wrote ~11:45), relayed verbatim: "is it possible to do the new tooling
experiment in a dry to get premilimanry reserach and devleopment results with 400 of the remaining budget and the
current midi planned runs?" Design and feasibility only: nothing is authorised to run or spend.

## Short answer

Yes, as an **exploratory pilot folded into protocol O**, at about 40-100 USD rather than 400, and only for the
contrast the current machinery can run safely: **few tool turns vs many tool turns** on the aisong route. A true
**tools vs no tools** contrast on full songs needs an engineering change first (see "Route facts"), so it belongs in
Round 8 and the 400 USD study.

## Route facts (read from code at origin/chore/reserve-share-midi-quality 3df1337d6)

- **aisong** (the MIDI lane's route) always offers each role its curated tools. `--role-tool-turns` takes 2..32
  (default 4; 0 and 1 are refused), so it can vary how much tool use a song gets, not switch tools off.
- **fullsong** (MG-375) has `--variant plan_only | tool_use | offline`, which is exactly tools vs plan-only on a full
  song. But it reads a single `--key-file` and its own wire cap. It is not wired to the key ring, the shares, the
  credit gate or the dry-run worst case, and CLAUDE.md forbids using its `--dry-run` as a no-send probe. **It must not
  be used for paid sends until engineering puts it on the same ring, share and worst-case path as aisong.**
- **Arm B's tool.loop_limit failure in RC1 was the `bench` route** (RP-031 arms A and B run through `bench`; arm C was
  aisong). It does not show that aisong's role tool loops fail. In M3, aisong committed 29/40 songs and averaged about
  41 tool calls per committed song; its failures were plan-token stops and refusals, not loop limits.

## Pilot design (exploratory, folded into O)

- **Arms on the same v2 binary, briefs and seeds:**
  - O (registered): v2 at its maxima, role tool turns 32;
  - **O-min (new arm):** identical except role tool turns 2.
  - F (frozen M3, turns 4) stays the existing baseline.
- **Units:** the 20 M3 briefs × seeds 4,5 = 40 pairs O vs O-min. F vs O stays the registered primary, unchanged.
- **Outcome:** paired completion (Newcombe 90%, as O). Guards and process fields (tool calls, repairs, cost) are
  descriptive. The owner's 60-minute listening (O4) stays on F vs O. If the owner wants O vs O-min instead, that is a
  separate owner choice and part A becomes O vs O-min.
- **Cost:** 40 extra songs at about 0.70-1.50 USD (O-min should be cheaper than O) is about 30-60 USD; with retries,
  at most about 100 USD. It fits inside O's existing 300 USD cap by cutting O's production batches first, which G9 and
  the owner's cut order already put last. **No new cap is needed.**
- **Labelling:** "exploratory tool-turn pilot on development briefs; not RC1, not confirmatory". The M3 briefs and
  seeds 4,5 are development material. The 400 USD study uses fresh briefs and seeds, and names this pilot only as
  design input (effect size and feasibility), never as evidence.

## Why not 400 USD now

- **Credit:** about 600 USD left (owner). Approved and still-open lines need about 740 USD in caps: T2 about 98,
  RR 150 (about 91 planned), T1b about 108, plan16k 90 and O 300. The window already stops the excess.
- **The contrast:** a 400 USD tools-vs-no-tools study needs fullsong on the safe spend path first. That is engineering
  work and cannot be ready and checked before the keys expire on Dec 13.
- **The budget:** if the owner still wants about 400 USD on tool use now, it means dropping plan16k, T1b's remaining
  lines and O's production, and spending more tool-turn pairs (about 250 songs). Research does not recommend this: it
  buys a dose curve, not the yes/no tools question.

## Paperwork and timing

- **Protocol O amendment O5** (add the O-min arm, its order and the cut rule) is appended before any O send, and the
  lead's itemO deviation text names it. No separate deviation item is needed if itemO is not yet appended.
- **Engineering:** v2 must accept `--role-tool-turns 2` together with the maxima (the tests show 2 is valid). The O
  wrapper and driver add the O-min arm, alternating O and O-min within each pair so both see the same time window.
- **Earliest GO:** right after v2's GO conditions pass and the O driver with O-min is reviewed. That is about 16:00-17:00
  EST today if v2 lands as planned (~15:30).
- **Hand-off for Round 8 / the 400 USD study:** put fullsong on the key-ring, share and dry-run-W path, with no-send
  tests. Then the 400 USD primary can be fullsong plan_only vs tool_use on fresh briefs.
