# Research decisions: RP-105 (C17-R4)

## D1 Verification order
- **Decision**: duplicate check → identity (Crossref LNCS DOI: chapter title, authors, year; OpenAlex W4225570023;
  arXiv 2202.05528 via OpenAlex) → sha256 of `docs/pdf/arxiv-2202.05528.pdf` → locator read → merge.

## D2 Placement and directness
- **Decision**: `links`, `indirect`, `music_domain: true`, pending re-review. Locator Sec 3.1 (per-bar tension tokens
  vs track-level density/polyphony/occupation tokens); Sec 5.2, Figs 6-7 (raising one bar's tension re-infilled its
  harmony with the bar grid fixed); Sec 6 (systematic testing left to future work).
- **Rationale**: one worked example, no adherence statistics, so not direct by the reviewer's practice for
  demonstration-only papers; supports "tension as its own per-bar field".
- **Alternatives**: direct (rejected: no measured adherence); contrary (rejected: the finding supports the reason).

## D3 Cross-claim reuse
- MusIAC was merged into C01-R4 by the C01 agent. C17-R4 uses a different locator (tension tokens). Reported to the
  lead for bibliography key consistency (published DOI vs arXiv key).

## D4 Argument note (<= 4 sentences)
- (1) MorpheuS and Guo et al. 2020 target tonal tension while a template or latent factor fixes rhythm; MusIAC (pending
  re-review) exposes tension as per-bar tokens separate from density tokens; all three are from the Herremans group.
- (2) Ebrahimzadeh et al. (independent group) follow a per-bar tension curve for a fixed number of bars with separate
  instrument and density controls.
- (3) Jointly: tension can be specified as its own target for a section of given length.
- (4) Conceded: density accuracy fell from 0.88 to 0.62 with the tension token alone, and with beam search was 0.85 at 8
  bars but 0.62 at 16 bars; Music FaderNets found attributes entangled; so the fields are approximately separable at
  short lengths, and the evidence concerns tonal tension only.

## D5 Reason-level note
- Append: "Revision 3: 3 counted links (2 direct) since round 2; MusIAC merged pending re-review; 'Only 2 support links'
  above is superseded." Trace row records it.

## D6 Search trail
- Identity lookups only, tagged `RP-105 identity`.
