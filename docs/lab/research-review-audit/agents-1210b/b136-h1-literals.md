# H1 literals for the 400 USD study (design v6.4), from the owner's answers to packet b132

Source: the PM relayed the owner's answers verbatim (PM session, 2026-12-10 17:50 EST) to packet b132
(b199e6f17). Option labels the owner chose: item 1 "(d) X $60, 2 rounds (Rec.)"; items 3-9 and 11
"Accept all (Rec.)"; items 2 and 10 "No cost facts known". The H1 lock itself happens later, under design v6.4 §23;
these lines are its inputs, all recorded at 2026-12-10 17:50 EST.

```
X = 60000000 micro-USD; set 2026-12-10 17:50 EST; before F0b-4 price receipt: yes
Dev pot = F8, s = 8, r = 2 (option d); recorded 2026-12-10 17:50 EST
X exposure: yes; facts: O 48.68 USD for 80 songs, P1 about 1 USD per song (exploratory, PM session 15:58 and 17:43); restated 2026-12-10 18:03 EST
Content refusal = assigned-policy failure, Q = 0, no repair; recorded 2026-12-10 17:50 EST
K = 3 (both arms); recorded 2026-12-10 17:50 EST
Clustering = no; recorded 2026-12-10 17:50 EST
Onset rule = yes (§4: each aligned 8-bar span 1-8, 9-16, 17-24, 25-32 has >= 1 note-on, velocity > 0; held notes do not count); recorded 2026-12-10 17:50 EST
V3-2 = GEN, conditional on F0a-1/F0b census; confirmed 2026-12-10 17:50 EST
Extension = option A (descriptive, never promoted); confirmed 2026-12-10 17:50 EST
Retry = none, pilot and main; spend or key refusal = stop, no key-switch rerun; confirmed 2026-12-10 17:50 EST
Floor 2026-12-10 14:58 EST; RC1 cost exposure: no; facts: none; stated 2026-12-10 17:50 EST
N = 3 (both arms); confirmed 2026-12-10 17:50 EST
```

## Research's exposure note (disclosed beside the two exposure lines)

The owner's literal is "No cost facts known", recorded as given. The PM reports this context was in front of the owner
in the PM session:
- the packet's options and question text, which name this run's cost assumptions;
- lane O's 48.68 USD for 80 songs, at about 15:58 EST;
- P1's roughly 1 USD per song, at about 17:43 EST;
- the key totals.

These are RC1 exploratory process costs on the frozen and optimised builds. They are not the study's price receipt
(F0b-4) and not a study outcome. Research discloses them as "context shown, owner states no cost facts known".

For the floor (14:58 EST), the two lane figures above came after it, so only earlier context could apply. Research makes
no claim either way about that earlier context.

Consequences: X was set before the F0b-4 price receipt, so its exposure is disclosed, not disqualifying. The paper
reports both the exposure literals and this note verbatim.

## Effects on the design (v6.4, no change needed)

- With X 60 and r 2, n_G is 100 at U <= 1,293,103 micro-USD and 120 only at U <= 1,102,941 (b141 correction: not unreachable, only out of reach at U 1.25); U 1.50 is no-go (80).
- Wording fix carried from b132: the H1 F6 text reads 2sU_dev (it equals 16U_dev at s = 8, the chosen option).

## History

- 2026-12-10 18:03 EST: the owner restated the X exposure literal (PM session, verbatim choice "Restate: yes, costs known (Rec.)"). It supersedes the 17:50 literal `X exposure: no; facts: none; recorded 2026-12-10 17:50 EST`, which is kept here as superseded. The floor exposure line (set 14:58, stated 17:50) is unchanged: the two figures came after 14:58.

## Added 2026-12-10 18:19 EST (owner, PM session, verbatim labels)

```
L2 = "Accept as proposed (Rec.)": label Exploratory; statistics reviewer = a fresh independent Claude review session with no access to the design's writers, named before the freeze; its hash published before the first paid pilot send; recorded 2026-12-10 18:19 EST
L3 = "Accept as proposed (Rec.)": custodian = a fresh PM-started session, owner fallback; PM holds the salt; recorded 2026-12-10 18:19 EST
L6 = "Newest Opus, effort medium": exact model id pinned at the freeze; effort medium; recorded 2026-12-10 18:19 EST
```

- 2026-12-10 18:23 EST: the owner confirmed L6 ("Keep medium") after b149 explained that medium keeps n_G 100 but raises the G1 and dev no-go risk (alternatives: effort low, or margin options a'/b'/c'). Option (d) stands.

## Added 2026-12-10 18:40 EST (owner, PM session, verbatim label)

```
OS-1..OS-4 = "Accept all four (Rec.)": (1) "The freeze" means the moment the design is locked (H1). (2) Both fingerprints (H1 and H2) are published before the first paid pilot send; publishing itself still needs your separate approval. (3) The independent statistics reviewer must not be any session that wrote earlier statistics notes. (4) If custody of the seal ever falls back to you, that's logged as a deviation entry.; recorded 2026-12-10 18:40 EST
```

## Added 2026-12-10 18:49 EST (owner, PM session, verbatim labels)

```
OS-5 = "Accept both (Rec.)" (asked with OS-7): Accept; recorded 2026-12-10 18:49 EST
OS-6 = "Accept (Rec.)": Accept; recorded 2026-12-10 18:49 EST
OS-7 = "Accept both (Rec.)" (asked with OS-5): Accept; recorded 2026-12-10 18:49 EST
OS-8 = "Accept both (Rec.)" (asked with OS-9, 34% vs 7.5% shown): Accept; recorded 2026-12-10 18:49 EST
OS-9 = "Accept both (Rec.)" (asked with OS-8, steer's values as minimums shown): Accept; recorded 2026-12-10 18:49 EST
T1-T6 = "Confirm superseded (Rec.)": Accept: funding for GEN vs P+ follows only the new design's rules; recorded 2026-12-10 18:49 EST
```
