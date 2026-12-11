# G21d: third key profile, source check and case

Scope: golden case G21d in `s6-golden-cases.md` (section G21). It checks the third O5 profile, `"as"` in
`scripts/experiments/theory_reference/theory_reference.py:40-41`, which is marked `unverified` at line 44.
Nothing was built, run or registered. No product code was used. The reference file was read only.
Arithmetic was done in a scratch script outside the repository, with the profiles typed in by hand.

## 1. Sources

Primary publications (metadata from official records only; no PDF was opened):

| Profile | Primary source | Record checked |
|---|---|---|
| Albrecht-Shanahan (AS) | Albrecht, J., & Shanahan, D. (2013). The use of large corpora to train a new type of key-finding algorithm. *Music Perception*, 31(1), 59-67. DOI 10.1525/mp.2013.31.1.59 | Crossref `api.crossref.org/works/10.1525/mp.2013.31.1.59` (title, authors, volume, pages, abstract). The UC Press landing page returned HTTP 403. |
| Aarden-Essen (AE) | Aarden, B. (2003). *Dynamic melodic expectancy*. PhD dissertation, The Ohio State University (OhioLINK ETD). No DOI. Corpus: Essen folksong collection (Schaffrath 1995). | OpenAlex W2252669690 |

The Crossref abstract says the AS model matches by Euclidean distance, not correlation. It was trained on a large
corpus and tested on 492 held-out pieces. A hybrid of AE and AS did best in that test.

Authoritative reproductions of the weights (GitHub source, read through the GitHub API):

1. MIDI Toolbox 1.1 (Eerola and Toiviainen), `miditoolbox/1.1`, file `miditoolbox/refstat.m`, cases `kkmaj_as` and
   `kkmin_as` (lines 107-121), last changed 2016-05-19. Each case cites Albrecht and Shanahan (2013), Music
   Perception 31(1), 59-67. The header labels them "Krumhansl & Kessler (1982) ... modified by Albrecht and
   Shanahan (2013)". That label is loose: the values are AS's corpus profile, not a KK variant.
2. When-in-Rome (Gotham et al., ISMIR 2021), `MarkGotham/When-in-Rome`, file
   `Code/Resources/key_profiles_literature.py`, dict `AlbrechtShanahan`. It states the values are "exactly as
   reported in the literature". It notes that the two pairs of distributions in the paper's appendix are identical.
   The same file holds `AardenEssen`, cited "Aarden (2003) based on Schaffrath (1995)".
3. music21 `music21/analysis/discrete.py` (cuthbertLab, master). It has class `AardenEssen` with the same values as
   When-in-Rome. Its docstring says the source of the minor weights is not certain. music21 has **no**
   Albrecht-Shanahan class. Its only cited source is the Humdrum `keycor` page, which refused connection.

The primary appendix table itself could not be read (paywall, no PDF download allowed).

## 2. Weights (index 0 = tonic, then rising semitones)

Albrecht-Shanahan (MIDI Toolbox and When-in-Rome agree digit for digit):

- major: 0.238, 0.006, 0.111, 0.006, 0.137, 0.094, 0.016, 0.214, 0.009, 0.080, 0.008, 0.081 (sum 1.000)
- minor: 0.220, 0.006, 0.104, 0.123, 0.019, 0.103, 0.012, 0.214, 0.062, 0.022, 0.061, 0.052 (sum 0.998)

Aarden-Essen (music21 and When-in-Rome agree digit for digit):

- major: 17.7661, 0.145624, 14.9265, 0.160186, 19.8049, 11.3587, 0.291248, 22.062, 0.145624, 8.15494, 0.232998, 4.95122
- minor: 18.2648, 0.737619, 14.0499, 16.8599, 0.702494, 14.4362, 0.702494, 18.6161, 4.56621, 1.93186, 7.37619, 1.75623

## 3. Verification verdict

- `theory_reference.py` `"as"` major and minor match the AS values above in all 24 entries.
- Its matching method, `MATCH["as"] = "euclidean"` on sum-normalized vectors, matches the method the AS abstract
  describes.
- The `"as"` name means Albrecht-Shanahan. The values are not Aarden-Essen. The reference file has no AE profile.
- Verdict: **verified against two independent authoritative reproductions that cite the primary paper; not checked
  against the primary appendix table**. Suggested status: `agreed_implementations`, the same basis as `kk` and
  `temperley`. The change of status is engineering's call; this file edits nothing.
- Caveat: the AS minor row sums to 0.998, not 1. Euclidean matching normalizes by the sum, so this only matters for
  an implementation that does not normalize.

## 4. Published worked example

None found. The Crossref and OpenAlex records have no worked example. The full text was not reachable. None of the
three code sources gives an input distribution with a stated AS or AE result. So G21d cannot yet quote a published
label. The case below is a computed case, not a published one. It should be labeled that way until a published
example is found in the full text (owner or PM to fetch the paper by legitimate access).

## 5. G21d case (computed)

Purpose: the third profile gives a different key from KK on the same notes.

- Input: G21 conventions (480 PPQ, one track "Piano", program 0, channel 0, velocity 100, quarter notes, onset
  480 × i, duration 480). 8 notes: 62 69 67 64 62 69 67 69 (D4 A4 G4 E4 D4 A4 G4 A4).
- Pitch-class counts, C..B: x = [0, 0, 2, 0, 1, 0, 0, 2, 0, 3, 0, 0]. D 2, E 1, G 2, A 3, sum 8.
  Durations are counts × 480; Pearson and normalized Euclidean are scale-free, so counts are used.
- The set has no third (no F or F#), so the mode is left to the profile.

Expected:

| Profile, match | Best | Score | Runner-up | Score | Margin |
|---|---|---|---|---|---|
| KK, Pearson | D major | 0.775059 | G major | 0.598471 | 0.176588 |
| AS, Pearson | D minor | 0.840267 | D major | 0.783166 | 0.057101 |
| AS, Euclidean (reference method) | D minor | 0.274165 | D major | 0.287750 | 0.013585 |
| Temperley, Pearson (for reference) | D major = D minor tie | 0.641163 | G major | 0.503771 | 0 at top |

The Temperley tie is exact. Its major and minor profiles hold the same multiset of values and differ only at
tonic + 3, + 4, + 8 and + 9 (F, F#, Bb, B from D), where every count is 0. Under the reference tie rule D7 (lowest
tonic, then major) the label is D major, with `tied = true`.

### 5.1 Arithmetic

x: sum 8, mean m_x = 8/12 = 0.666667. Deviations d_x = x - m_x: at D and G +1.333333, at E +0.333333, at A
+2.333333, at the eight other pcs -0.666667. S_xx = Σ d_x² = 2(1.777778) + 0.111111 + 5.444444 + 8(0.444444)
= 12.666667.

Pearson r = S_xy / sqrt(S_xx · S_yy), with S_xy = Σ d_x d_y and S_yy = Σ d_y². The profile y for key (t, mode) at
pc p is profile[(p - t) mod 12]. Vectors below are listed C..B.

**KK D major.** y = [2.29, 2.88, 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66]; Σ 41.79, mean 3.4825.
Products d_x·d_y, C..B: 0.795, 0.401667, 3.823333, 0.835, -0.000833, 0.768333, -0.598333, 0.81, 0.641667,
3.984167, 0.728333, -0.118333. S_xy = 12.07. S_yy = 19.146225.
r = 12.07 / sqrt(12.666667 × 19.146225) = 12.07 / 15.572844 = **0.775059**.

**KK G major.** y = [4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88, 6.35, 2.23, 3.48, 2.33, 4.38]; Σ 41.79, mean 3.4825.
Products: -0.405, 0.641667, 2.276667, 0.728333, 0.059167, 0.795, 0.401667, 3.823333, 0.835, -0.005833, 0.768333,
-0.598333. S_xy = 9.32. S_yy = 19.146225 (same values, rotated).
r = 9.32 / 15.572844 = **0.598471**.

(KK D minor, third: S_xy = 7.816667, S_yy = 16.007092, r = 0.548952.)

**AS D minor.** y = [0.061, 0.052, 0.220, 0.006, 0.104, 0.123, 0.019, 0.103, 0.012, 0.214, 0.062, 0.022];
Σ 0.998, mean 0.083167. Products: 0.014778, 0.020778, 0.182444, 0.051444, 0.006944, -0.026556, 0.042778, 0.026444,
0.047444, 0.305278, 0.014111, 0.040778. S_xy = 0.726667. S_yy = 0.059044.
r = 0.726667 / sqrt(12.666667 × 0.059044) = 0.726667 / 0.864808 = **0.840267**.

**AS D major.** y = [0.008, 0.081, 0.238, 0.006, 0.111, 0.006, 0.137, 0.094, 0.016, 0.214, 0.009, 0.080];
Σ 1.000, mean 0.083333. Products: 0.050222, 0.001556, 0.206222, 0.051556, 0.009222, 0.051556, -0.035778, 0.014222,
0.044889, 0.304889, 0.049556, 0.002222. S_xy = 0.750333. S_yy = 0.072467.
r = 0.750333 / sqrt(12.666667 × 0.072467) = 0.750333 / 0.958073 = **0.783166**.

(AS G major, third: S_xy = 0.650333, S_yy = 0.072467, r = 0.678790.)

**AS Euclidean (the reference method).** d = sqrt(Σ (x_p / Σx - y_p / Σy)²).

- D minor, squared terms C..B: 0.003736, 0.002715, 0.000874, 0.000036, 0.000432, 0.015190, 0.000362, 0.021548,
  0.000145, 0.025783, 0.003859, 0.000486. Sum 0.075166, d = **0.274165**.
- D major, squared terms C..B: 0.000064, 0.006561, 0.000144, 0.000036, 0.000196, 0.000036, 0.018769, 0.024336,
  0.000256, 0.025921, 0.000081, 0.006400. Sum 0.082800, d = **0.287750**.
- (G major, third: sum 0.107800, d = 0.328329.)

Spot check, D major Euclidean at A: x/8 = 0.375, y = 0.214, difference 0.161, squared 0.025921. At G: 0.25 - 0.094 =
0.156, squared 0.024336.

Where the mode is decided: the counts are 0 at both thirds (F and F#), so the label rests on how each profile shapes
the other degrees. No causal account is claimed here; the numbers above are the check.

### 5.2 Mutation rows (for the section 3 log)

| Case | Field | True | Planted | Fault |
|---|---|---|---|---|
| G21d | key (as) | D minor | D major | KK used in place of the AS profile |
| G21d | key (kk) | D major | D minor | AS used in place of the KK profile |
| G21d | key (as, Euclidean) | D minor, d 0.274165 | D minor, d 0.840267 | Pearson reported where Euclidean is required |

### 5.3 Status for the golden-case file

- G21d keeps the label "computed, no published example". The expected values are per profile, not one key.
- A disagreement between KK and AS on G21d is the intended result, not a finding.
- If a published AS or AE worked example is later found in the full text, it replaces or joins this case, with its
  label quoted.
