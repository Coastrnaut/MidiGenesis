# RP-176 fixes for C06

Source audit: docs/lab/paper/archive/reread-audit/reread-C06.json (21 links, 0 major, 6 minor link verdicts, 0 counted changes).
lit/C06.json was byte-identical to the pin 541a5aa6 before these fixes, so every record fix is "applied".
Every link already ends with an explicit boolean music_domain; no music_domain change was needed.

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|---|---|---|---|---|
| 1 | C06-R1 | doi:10.31224/7995 | manuscript (line 71) | applied (to lead list) | manuscript field; not edited here, listed below |
| 2 | C06-R1 | doi:10.31224/7995 | manuscript (line 102) | applied (to lead list) | manuscript field; not edited here, listed below |
| 3 | C06-R1 | doi:10.31224/7995 | manuscript (line 1026) | applied (to lead list) | manuscript field; not edited here, listed below |
| 4 | C06-R2 | doi:10.18653/v1/2023.acl-long.910 | identity (venue) | applied | checked in cached PDF p.1 footer: "Proceedings of the 61st Annual Meeting ... Volume 1: Long Papers, pages 16477-16508" |
| 5 | C06-R3 | arxiv:2303.17651 | limitations | applied | Sec 3.3 -> Sec 3.1; cached PDF p.4, Sec 3.1 states the maximum of 4 iterations |
| 6 | C06-R3 | arxiv:2410.08105 | locator | applied | cached PDF: Sec 2.2 and Fig. 2 on p.3; Sec 5.2 starts p.7, Fig. 7 on p.8 |
| 7 | C06-R3 | arxiv:2411.17501 | locator | applied | cached PDF: abstract/Sec 1 pp.1-2; Sec 4 starts p.6, Fig. 4 on p.7 |
| 8 | C06-R4 | doi:10.31224/7995 | manuscript (line 71) | applied (to lead list) | same defect as #1 (StruSpec appears under R1 and R4) |
| 9 | C06-R4 | doi:10.31224/7995 | manuscript (line 102) | applied (to lead list) | same defect as #2 |
| 10 | C06-R4 | doi:10.31224/7995 | manuscript (line 1026) | applied (to lead list) | same defect as #3 |

Manuscript verdicts "false_match" under arxiv:2304.05128 (lines 827, 838: author-name matches in other references) need
no action.

## Needs round-14 review

None (no defect has changes_counted true or fix_kind uncount_via_review).

## Manuscript fixes for the lead

- line 71: current 'An LLM song plan expanded by non-neural engines (Poćwiardowski et al. 2025), LLM-written code in a typed music language rendered deterministically (Ding 2026; Kim et al. 2026) and stale-source refusal for LLM-proposed score edits (Gao 2026) all exist.' -> fix 'An LLM song plan expanded by non-neural engines (Poćwiardowski et al. 2025), LLM-written code in a live-coding music language rendered deterministically (Ding 2026; Kim et al. 2026) and stale-source refusal for LLM-proposed score edits (Gao 2026) all exist.' (doi:10.31224/7995; audit defects R1 n1 / R4 n1)
- line 102: current 'A typed language between the model and the MIDI output is therefore not new, but there the program's expressions denote the notes.' -> fix 'A validated code language between the model and the rendered notes is therefore not new (StruSpec admits only a bounded, deterministic Strudel subset), but there the program's expressions denote the notes.' (doi:10.31224/7995; audit defects R1 n2 / R4 n2)
- line 1026: current 'A typed, validated language between the LLM and the MIDI output is therefore not new.' -> fix 'A validated code language between the LLM and the rendered notes is therefore not new (StruSpec admits only a bounded, deterministic Strudel subset and checks it against typed contracts).' (doi:10.31224/7995; audit defects R1 n3 / R4 n3)
