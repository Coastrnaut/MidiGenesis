# Theory definitions: research input for MG-725 (RP-183)

**Status:** done 2026-12-05 (research input; feature dir `specs/rp-183-theory-definitions-input`). Not the frozen spec.

**What it is.** Literature-sourced input for the Round 6 engineering feature MG-725 (R6-176, frozen theory definitions
spec and constructed labelled fixtures) and its downstream readers MG-728, MG-736, MG-742 and MG-753:

- [definitions.md](definitions.md): operational definitions of the 9 rules and the key-finding procedure, each with
  sources and locators, disagreements between sources and a recommended choice ("recommendation, engineering decides"),
  hand-worked examples, the seven MG-725 hard negatives with labels, profile values with their provenance and gaps, and
  a proposed located-finding JSON shape.
- [fixture-cases.md](fixture-cases.md): proposed constructed fixture cases per rule (positives and hard negatives), the
  six key classes and contradiction cases, with construction parameters and labels; a proposed label JSON.

## How engineering should use it

1. Read definitions.md section 0 (conventions), then each rule. Take or change each recommendation; the frozen spec
   `docs/lab/engineering/rounds/round6/contracts/theory-definitions.md` is engineering's and should cite the primary
   sources directly (the locators here say where), not this note.
2. Decide the four choices that change labels before freezing (definitions.md): crossing persistence (section 4: is
   `hn.crossing_one_onset` a negative?), the hidden-interval exception (section 3: at least one voice steps, or the upper
   voice steps), IAC breadth (section 9), and whether `as` uses Euclidean distance (section 10.3).
3. Resolve the Albrecht-Shanahan value gap (definitions.md 10.1) before MG-736 enters `as` values; MG-725's labels do
   not depend on any profile value.
4. Use fixture-cases.md as a menu for the generator; the generator's seeds, counts and manifest are engineering's.

## Limitations

- The four primary works named by MG-725 are closed access. Huron 2001 was read in full from the author's own posted
  HTML (via its archived copy). Krumhansl-Kessler 1982, Temperley 1999 and Albrecht-Shanahan 2013 were checked for
  metadata (and abstracts where Crossref has them) only; their tables and procedures were not read.
- Profile values come from open implementations: KK and Temperley 1999 agree across two or three implementations;
  Albrecht-Shanahan is a **GAP** (one implementation, two unexplained variants).
- Huron 2001 does not cover tendency tones (leading tone, chordal seventh) or cadences; those rules rest on two open
  textbooks. Open Music Theory v2 (Pressbooks) refused automated requests (HTTP 403), so the v1 site was used; it was
  not bypassed.
- Hutchinson's SATB range values are in a figure that was not transcribed: no range values are claimed from it.
- Several rule details are conventions with no source (rest handling, crossing persistence, tie-break order, fixture
  range profiles); each is marked as such.
- Worked examples were checked by hand against every rule of the note; the key-score table was computed with a
  throwaway script (`out/rp183/keycalc.py`, gitignored).
- No passage in either document comes from an existing piece; quotes are 15 words or fewer.

## Sources

The paper's source register (`docs/lab/paper/sources.json`, built by `docs/lab/paper/tools/build_sources.py`) collects
works cited by the paper's claim files `lit/C##.json`; adding these non-claim sources there would change the paper's
register and its checks, so they are registered here instead (RP-183 Clarifications).

Access status: `open-full` = open copy read (whole or the cited part); `open-secondary` = values or code read from an
open implementation or secondary text; `metadata-only` = bibliographic metadata (and abstract where available) verified
via Crossref and OpenAlex, text not read. All checks 2026-12-05; 4 OpenAlex calls (key sent as a bearer header only).

| id | work | locator used | access | licence / note |
|---|---|---|---|---|
| Huron2001 | Huron, D. (2001). Tone and Voice: A Derivation of the Rules of Voice-Leading from Perceptual Principles. *Music Perception* 19(1), 1-64. doi:10.1525/mp.2001.19.1.1 | Part I rule canon (Registral Compass, Chord Spacing, Part-Crossing, Part Overlap, Parallel and Consecutive Unisons/Fifths/Octaves, Exposed Octaves); Part II D4-D7, D14-D17, D21-D22 | open-full (author-posted HTML, musiccog.ohio-state.edu/Huron/Publications/huron.voice.leading.html, read via Internet Archive capture 2016-02-15; OpenAlex: closed) | publisher copy closed |
| KK1982 | Krumhansl, C. L., & Kessler, E. J. (1982). Tracing the dynamic changes in perceived tonal organization in a spatial representation of musical keys. *Psychological Review* 89(4), 334-368. doi:10.1037/0033-295X.89.4.334 | profile values via implementations | metadata-only | closed; no abstract in Crossref |
| Temperley1999 | Temperley, D. (1999). What's Key for Key? The Krumhansl-Schmuckler Key-Finding Algorithm Reconsidered. *Music Perception* 17(1), 65-100. doi:10.2307/40285812 | abstract (Crossref) | metadata-only | closed |
| AS2013 | Albrecht, J., & Shanahan, D. (2013). The Use of Large Corpora to Train a New Type of Key-Finding Algorithm: An Improved Treatment of the Minor Mode. *Music Perception* 31(1), 59-67. doi:10.1525/mp.2013.31.1.59 | abstract (Crossref) | metadata-only | closed |
| OMT-1S | Shaffer, K., Hughes, B., & Moseley, B. Open Music Theory (v1). "Composing a first-species counterpoint". openmusictheory.github.io/firstSpecies.html | "Independence of the lines"; "Intervals and motion" | open-full | CC BY-SA 4.0 |
| OMT-TT | Same, "Tendency tones and functional harmonic dissonances". openmusictheory.github.io/tendencyTonesFunctionalDissonances.html | "Tendency tones"; "Functional dissonances" | open-full | CC BY-SA 4.0 |
| OMT-Cad | Same, "Classical cadence types". openmusictheory.github.io/cadenceTypes.html | "Authentic and half cadences"; "Simple, compound, and double cadences" | open-full | CC BY-SA 4.0 |
| Hutchinson | Hutchinson, R. (2017-). Music Theory for the 21st-Century Classroom. musictheory.pugetsound.edu/mt21c | 7.4 Cadences; 13.1 Perfect Authentic Cadence; 26.3 Objectionable Parallels; 26.4 Voice Ranges (figure, not transcribed); 26.5 Rules of Melody; 26.6 Rules of Spacing; 26.7 Root Position Triads in Four Parts; 27.3 V7 to I | open-full | GNU FDL 1.2+ |
| music21 | Cuthbert, M. S., et al. music21, `music21/analysis/discrete.py` (master, read 2026-12-05) | `KrumhanslSchmuckler`, `TemperleyKostkaPayne` classes and docstrings | open-secondary | BSD-3-Clause |
| Essentia | Music Technology Group, UPF. Essentia, `src/algorithms/tonal/key.cpp` (master, read 2026-12-05) | `profileTypes` table ("Krumhansl", "A revised version ... by David Temperley") | open-secondary (values read only; no code copied) | AGPL-3.0 |
| partitura | CPJKU. partitura, `partitura/utils/globals.py` and `partitura/musicanalysis/key_identification.py` (main, read 2026-12-05) | `key_prof_*` arrays; `ks_kid` procedure | open-secondary | Apache-2.0 |
| justkeydding | Napoles Lopez, N. justkeydding, `src/keyprofile.cc`, `optimizer/key_profiles.py` (master, read 2026-12-05) | `albrecht_shanahan1`, `albrecht_shanahan2`, `temperley` | open-secondary | MIT |
| Napoles2019 | Napoles Lopez, N., Arthur, C., & Fujinaga, I. (2019). Key-Finding Based on a Hidden Markov Model and Key Profiles. *DLfM 2019*, 33-37. doi:10.1145/3358664.3358675 | sections 2-3, results table (AS1, AS2) | open-full (author-posted PDF, napulen.github.io) | author copy |
| Yust | Yust, J. (2017). Probing Questions About Keys: Tonal Distributions Through the DFT. *Mathematics and Computation in Music (MCM 2017)*, LNCS, 167-179. doi:10.1007/978-3-319-71827-9_13 | sections 1-3 | open-full (author-posted PDF, people.bu.edu/jyust/tonalDist_rev.pdf; revised author version) | author copy |

Not used: a copy of Huron 2001 on a document-sharing site and a copy of Temperley 1999 on a course site (not posted by
the author or publisher); Semantic Scholar (blocked).
