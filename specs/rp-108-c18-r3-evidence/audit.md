# Audit: RP-108 (C18-R3) implementation trace

Date: 2026-12-03. Worker: RP-108 implement. Merged items stay unreviewed until the lead's independent re-review.

## Candidate verification

| Check | Work | Source | Result |
|---|---|---|---|
| Identity | Schweiger, Parada-Cabaleiro and Schedl 2025 | Crossref 10.1140/epjds/s13688-025-00531-3 | Title, authors, 2025, EPJ Data Science 14:24, CC BY 4.0 match |
| Hash | same | `docs/pdf/epjds2025-playlist-coherence.pdf` | sha256 equals `2da0237a...23934` |
| Locator | same | Sec 4.3-4.5, Eq. (9), Figs. 6-7 (pp. 15-18) | Coherence formula confirmed; shuffled playlists average near zero; median bias for skewed features noted (added to limitations) |
| Outcome | same | C18-R3.links | Merged, indirect (user playlists), `music_domain: true`, `merged_from: scout-theory` |
| Identity | Vall, Quadrana, Schedl and Widmer 2019 | Crossref 10.1007/s13735-019-00169-8 | Title, authors, 2019, IJMIR 8(2):101-113, CC BY 4.0 match |
| Hash | same | `docs/pdf/ijmir-s13735-019-00169-8.pdf` and `docs/pdf/vall2019-ijmir-order.pdf` | Both equal `5e8407ee...4325` (same file under two names) |
| Locator | same | Sec 6.3, Fig. 6 (pp. 108-110); Fig. 7 (pp. 110-111) | Rank distributions comparable with original or shuffled order; synthetic controls show the RNN can learn a strict order |
| Outcome | same | C18-R3.contrary | Merged once: scout-contra entry kept, `also_offered_by: scout-theory`, indirect, `music_domain: true` |
| Duplicates | both | C18-R3 links and contrary | Neither present before the merge |

## Lead decisions applied (2026-12-03)

| Item | Before | After | Basis |
|---|---|---|---|
| Bittner et al. 2017 (`ismir:2017-bittner`) directness | "direct" in `lit/C18.json`; "indirect" in the matrix (independent-review-5) | "indirect", `lead_fix: "directness per round-2 review"` | Review labels win over worker fields |
| Neto et al. 2025 contrary entries | Two entries (Sec 3.2/Fig. 6/Sec 4: consecutive dissimilarity not distinct from random; Sec 4.3: arc conflicts with the 2024 study) | One entry with both locators, findings and bearings, `lead_fix` recorded | Lead: collapse, keep all distinct locators |
| Neto et al. 2025 links entry | In links (position arcs) | Kept in links, with `same_work_as_contrary` on the link and `same_work_as_link` on the contrary entry | The link supports measurable non-random position profiles; the contrary entry limits consecutive-track contrast and arc shape, a different clause |

## Closure

C18-R3: counted 3 (1 direct: Neto et al. 2024) + merged pending 1 link (Schweiger, indirect) and 1 contrary (Vall, indirect).
Status: implemented, awaiting re-review. Ledger baseline 3/1 equals the counted state (no ledger edit).
Reviewer checklist `checklists/evidence.md` left open for the independent reviewer (noted, proceeded).
