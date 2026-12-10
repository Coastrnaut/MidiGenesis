# R14 corpus licences: the five candidates for the brief copy check

Date: 2026-12-09. Scope: the five public corpora proposed in [r14-audit-rules.md](r14-audit-rules.md) section 7 for
the 400 USD study's corpus copy check (M2a and M2b fingerprints, always a review flag).

Method. Each source's own pages were read on the web. Nothing was downloaded: no corpus file, no archive, no scan.
out/, the holdout, its backup and MidiGenesis-out were not opened or searched. Quotes are short; the full terms are at
the URLs given.

The intended use, for every corpus:

- one local copy, kept only in the private results repo's gitignored `out/`;
- melodies are read once to extract 6-note M2a/M2b fingerprints, which are stored only as hashes;
- nothing is redistributed: not the corpus, not the melodies, not the fingerprints;
- a report names only `corpus:<id>`, a count and hashes (audit rules section 6), never the matched tune.

The project is MIT-licensed. The copy check is not part of the shipped product and ships nothing from a corpus.

## 1. Table

| Id | Corpus | Licence (as found) | Fits our use? | Size | Format | Official source | Maintainer | Attribution duty | Why needed (unique coverage) |
|---|---|---|---|---|---|---|---|---|---|
| essen | Essen Folksong Collection (Humdrum kern) | CCARH licence: copyrighted, "distributed by license only"; single user, academic research, no derivative editions for distribution. music21's note: legal status "unclear, as the data has been input by many people"; the current director approved **non-commercial** distribution. | **Unclear.** Private research hashing looks inside "academic research", but the project is not an academic institution and the terms are non-commercial and single-user. | about 6,250 melodies (README index 6,249; intro "some 6,255"); total MB not stated (German part about 4 MB) | Humdrum `**kern` text, one `.krn` per melody, monophonic | https://github.com/ccarh/essen-folksong-collection (licence: `license.txt` in that repo) | CCARH, Stanford; collection by Helmut Schaffrath; continued by Ewa Dahlig-Turek (Warsaw) | Yes: acknowledge CCARH as data source; keep its copyright notice on any quotation | Largest melody-only set; sung folk songs (mostly German and other European, with Chinese subsets). The only one with many vocal folk-song melodies. |
| ryan | Ryan's Mammoth Collection (1883) | Tunes and the 1883 print: public domain (IMSLP tags the scan "Public Domain"). **No open machine-readable encoding was found.** The Mel Bay edition (ed. Patrick Sky) is a separate, copyrighted book. | Tunes yes; but there is nothing to fingerprint without transcribing a 269-page scan ourselves. | about 1,050 tunes; IMSLP scan PDF 35.46 MB, 269 pages | Scanned PDF only (IMSLP lists 0 MIDI and 0 source files) | https://imslp.org/wiki/Ryan's_Mammoth_Collection_(Ryan,_William_Bradbury) | No maintainer of an encoding. Tune index and notes (no notation): Nigel Gatherer, https://nigelgatherer.com/museum/bo/rmc.html | None for the PD tunes | American, Irish and Scottish fiddle dance tunes (reels, jigs, hornpipes). Largely overlaps Nottingham's dance-tune coverage. |
| openewld | OpenEWLD (public-domain subset of EWLD / Wikifonia) | README: content "should be free of copyright"; MusicXML and lyrics "intended to contain only Public Domain content". Code and database info: MIT. Genre data from discogs: CC0. Author/title data from secondhandsongs: **CC BY-NC 3.0**. Zenodo record: "Other (Open)". | **Yes, with conditions.** Use only the MusicXML melodies; do not use the CC BY-NC metadata. PD status is asserted, not proven per file. | Zenodo v0.1 zip 2.9 MB; score count not stated on the pages read | Compressed MusicXML lead sheets (melody plus chords), lyrics as `.txt`, SQLite `OpenEWLD.db` | https://github.com/00sapo/OpenEWLD ; release https://zenodo.org/records/4332855 (DOI 10.5281/zenodo.4332855) | Federico Simonetta | Citation requested (Simonetta et al., Audio Mostly 2018, and the Zenodo DOI). MIT notice if code or db is copied (we copy neither). | The only candidate with song-form melodies with chords from older popular and standard songs. Closest to what a brief's hook could echo. |
| mutopia | Mutopia Project | Per piece: Public Domain, CC BY (2.5, 3.0, 4.0) or **CC BY-SA** (1.0 to 4.0). Licence page: https://www.mutopiaproject.org/legal.html | **Yes, with conditions.** Private hashing shares nothing, so share-alike is not triggered. CC BY needs credit only if we share. To stay clear, take PD and CC BY pieces only. | 2,124 pieces (home page); total MB not stated; no bulk download offered on the site | LilyPond source, plus PDF and generated MIDI per piece; polyphonic | https://www.mutopiaproject.org/ (sources also at https://github.com/MutopiaProject/MutopiaProject) | Volunteers of the Mutopia Project; no named maintainer | Credit the original author/typesetter if anything is shared (CC BY, CC BY-SA). None for PD pieces. | Classical themes (covers the `classical` genre). Melody must be extracted from polyphonic scores, so matches are noisier. |
| nmd | Nottingham Music Database (ABC version) | **No licence or copyright statement** on the official page. Only rights note: the Ashover subset's IPR "reside with Mick Peat". | **Unclear.** Tunes are traditional, but the encoding has no stated terms. | about 1,037 tunes (1,034 listed plus some; 46 are Ashover); MB not stated | ABC text, Unix line endings, in zip files | https://abc.sourceforge.net/NMD/ | James Allwright (ABC version); original database Eric Foxley; edits by Seymour Shlien | None stated | British and Irish folk dance tunes (jigs, reels, hornpipes, waltzes) with chords. Small and clean. Overlaps Ryan's. |

Licences that could not be fully verified:

- **essen**: the licence text was read, but CCARH's own site (kernscores.stanford.edu, esac-data.org) refused the
  connection. Whether a private, non-distributed fingerprint index counts as "academic research" is a judgement, not a
  fact on the page.
- **ryan**: no machine-readable encoding exists to license. The tunes are PD.
- **openewld**: PD is the maintainer's assertion ("should be"), with an issue tracker for takedowns. No per-file check
  was done. The score count was not stated on the pages read.
- **nmd**: no licence at all.

## 2. Recommendations

| Id | Recommendation | Conditions or reason |
|---|---|---|
| openewld | **Approve with conditions** | MusicXML melodies only; never read or copy the CC BY-NC metadata in `OpenEWLD.db`; cite the dataset in the protocol; drop any file the repo later lists as in copyright. |
| mutopia | **Approve with conditions** | Public Domain and CC BY pieces only (CC BY-SA left out to avoid any share-alike question); per-piece licence recorded in the source manifest; credit Mutopia in the protocol. Downloads one piece at a time or from the project's GitHub repo, at a polite rate. |
| essen | **Exclude** (in doubt) | Copyrighted data under a single-user, academic, non-commercial licence, and its own redistributor calls the legal status unclear. Second option: approve with conditions (one user, research only, nothing shared, CCARH credited) if the owner judges the study to be academic research. |
| nmd | **Exclude** (in doubt) | No licence stated. Second option: approve with conditions (non-Ashover files only, nothing shared, source credited). |
| ryan | **Exclude** | No open encoding exists. Transcribing the scan is new work outside R14, and its dance-tune coverage is partly given by NMD (if approved). |

If only the two recommended corpora are approved, the corpus check covers song-form lead sheets and classical themes.
It then has no folk-song or fiddle-tune coverage, and the protocol states that gap (audit rules section 7).

## 3. Owner question

> **R14 corpus copy check: which public corpora may be downloaded?** The 400 USD study checks each new brief's
> melodies against known tunes, so no brief reuses an existing song. Each approved corpus is copied once into the
> private results repo's gitignored `out/`, reduced to hashed 6-note fingerprints, and never redistributed (not the
> files, not the melodies, not the fingerprints). A match is only a review flag. Nothing is downloaded until you
> approve that item. Please answer per item (approve / approve with conditions / exclude):
>
> 1. **OpenEWLD** (public-domain lead sheets from Wikifonia). Licence: melodies stated as public domain by the
>    maintainer; code MIT; some metadata CC BY-NC 3.0. Size: 2.9 MB zip, MusicXML.
>    Source: https://github.com/00sapo/OpenEWLD (Zenodo DOI 10.5281/zenodo.4332855).
>    Why: the only source of song-form melodies with chords, the kind a brief's hook could echo.
>    **Recommended: approve with conditions** (melodies only, no NC metadata, cite it, drop any file later flagged).
> 2. **Mutopia Project** (volunteer-typeset classical scores). Licence: per piece, Public Domain, CC BY or CC BY-SA.
>    Size: 2,124 pieces, LilyPond/MIDI/PDF, total MB not stated.
>    Source: https://www.mutopiaproject.org/ (terms: https://www.mutopiaproject.org/legal.html).
>    Why: the only source of classical themes.
>    **Recommended: approve with conditions** (PD and CC BY pieces only, per-piece licence logged, Mutopia credited).
> 3. **Essen Folksong Collection** (Humdrum kern). Licence: CCARH copyright licence, single user, academic research;
>    redistribution approved only for non-commercial use; music21 calls its legal status unclear. Size: about 6,250
>    melodies, small text files. Source: https://github.com/ccarh/essen-folksong-collection (`license.txt`).
>    Why: the largest set of sung folk melodies (European and Chinese).
>    **Recommended: exclude** (unclear, non-commercial terms). Alternative: approve with conditions, if you judge the
>    study academic research (one user, nothing shared, CCARH credited).
> 4. **Nottingham Music Database** (ABC). Licence: none stated; Ashover subset IPR held by Mick Peat. Size: about
>    1,037 tunes, ABC text. Source: https://abc.sourceforge.net/NMD/.
>    Why: British and Irish folk dance tunes with chords.
>    **Recommended: exclude** (no licence). Alternative: approve with conditions (non-Ashover only, nothing shared,
>    credited).
> 5. **Ryan's Mammoth Collection** (1883). Licence: public domain, but no open machine-readable encoding exists; only
>    a 35.46 MB, 269-page PDF scan. Source: https://imslp.org/wiki/Ryan's_Mammoth_Collection_(Ryan,_William_Bradbury).
>    Why: American, Irish and Scottish fiddle tunes.
>    **Recommended: exclude** (nothing usable to fingerprint without transcribing it).
>
> If you approve only items 1 and 2, the protocol states that folk songs and fiddle tunes are not covered by the
> corpus check.

## Owner decision (2026-12-09)

Relayed verbatim by the PM: "1. OpenEWLD (Recommended), 2. Mutopia (Recommended)". OpenEWLD is approved: melodies
only, cited, any file later found in copyright dropped, CC BY-NC metadata unused. Mutopia is approved: public-domain
and CC BY pieces only, each piece's licence logged. Essen, Nottingham and Ryan's are not approved and are not
downloaded. Storage: private only, a local copy in gitignored out/ away from out/r6-holdout, fingerprints only, never
committed or shared. Timing: research downloads only when the MG-1110 work needs them, Mutopia piece by piece at a
polite rate from the official site, with source URL, licence and sha256 logged. No engineering agent uses the network
for this. Nothing has been downloaded as of this note.
