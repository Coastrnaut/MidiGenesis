# Second referee pass and claims-against-code check (RP-286, RP-274)

Date: 2026-12-12 (EST). One simulated, AI-assisted reader; not peer review. No web or scholarly query, build or program
run was made. Code was read with `git show`.

- Text read: `docs/lab/paper/manuscript.md` at c44f8c337 (whole text before the reference list), rechecked against
  `research/paper` at c3c8e59d1.
- Builds: the **pinned build** f30c9b8d (X1-X8), the **evidence build** 3190b5597 (RC1) and **main** c1101c723.
- R numbers are rows of `referee-2-patches.tsv`. Nothing is applied yet. The patches of `wording-check.md` are not
  repeated.

## Part 1. RP-274: claims against code

**Verdict: partly met.** The manuscript is right about the pinned build on every point below. Two claim records (C18,
C09) and one user guide were wrong about the evidence build, and the manuscript does not tell the reader that the
evidence build had already changed the behaviour behind most of its headline defects (objection 2). The item can close
when R04 to R09 and R33 to R37 are applied and the two claim records are corrected (wording at the end of this part).

| Claim | Manuscript sentence | Code at 3190b5597 | Code at main | Agree? |
|---|---|---|---|---|
| C18, album layer | Section 3.9: "The pinned build has no album, setlist or collection layer"; Section 6.2: "the build has no command that measures links between tracks" (E31) | An album layer exists: `src/composer/album.cpp`, `midigenesis_ws album`, and `studio album` with `motif-map`, `sequence --order-profile`, `duplicates`, `relations`, `arc`. There is no `studio album links` | Same, files moved | Section 3.9 yes, for the pin. E31 only if "links" means the registered detector: `motif-map` does report where declared motifs occur in each track (R36, R37). **Claim record C18: no.** It says the layer has no order profile to choose, no duplicate screen and no palette check. All three exist at 3190b5597 (`album_sequence.cpp:205`, `studio_album_duplicates.cpp`, `album_metrics.cpp:540-591`) |
| C12-R3, resend | Section 3.4: "no automatic resend of an uncertain request by the application (the HTTP library below it may resend on HTTP/1.1; untested)" | Only a rate limit may be resent (`resilience.cpp:30`, `:69`). The upload body cannot be rewound, so the library cannot resend it either (`llm.cpp:52-85`) | Same | Yes. The bracket holds for the pin only (R06) |
| 5xx retry | Not in the manuscript. Technical report Section 2.4 and Table T2: only tests call a retry of HTTP 500, 502 and 503 | Removed: these are `Ambiguous` and held for the person (`retry_policy.cpp:60-67`) | Same file | Yes. **Removed and documented.** It went in dde52f17, before the evidence build. At the pin nothing in `src/` called it |
| C11, versions | Section 3.4: "model versions are recorded, not pinned ... the connect step did not use them" | A pinned model can be set and is never replaced (`connect.pinned_unavailable`); the audit adds `requested_model` when the served id differs, and `latency_ms` | Same, plus a capability fingerprint | Yes for the pin. For RC1 the sentence to use is Table 11, item 35: model pinned by id (R07) |
| C20 and C09, records | Section 5.1: "LLM outputs are recorded but not shown to be reproducible" (also Sections 7.1, 7.2, 9) | The default record holds hashes, usage, outcome and the accepted musical result. Prompt and answer text only with transcripts, off by default (`audit.h` `kAuditRecordFields`; `transcripts.h:40`) | Same | **Too wide** at all three builds. The C20 record says it correctly; the manuscript lost the limit (R34, R35) |
| C09, recovery | Section 6.2, E08: 0 losses in 595 killed processes | Matches the stored result | - | Manuscript yes. **Claim record C09: no.** It still says no paper experiment has tested recovery |
| C16, tempo ranges | Section 3.3: "Genre tempo ranges were handled inconsistently across generation, the genre specialist and the AI layer" | Consistent: one shared soft range (`song.cpp:96-104`, `genre_specialist.cpp:71-76`, `ai.cpp:604`); a note up to 10% outside, a warning beyond | Same | Yes for the pin, and past tense. Fixed in 4f7b94c6, before the evidence build (R08). Reason C16-R4 describes the pin without saying so |

**The drift list** (`docs/lab/round6/paper-code-mismatches.md`). Sixteen fix commits were checked (6a3fe843, 791e516d, 027ec269, a68a277c, dde52f17, 99d77469, 2894e557, 1fe09d72, c68c9b4d, f75e3cb3,
185e8261, b9fd5893, 4f7b94c6, 5189a7a7, b95cdac8, c6c4fc05) and all are ancestors of 3190b5597. So Table T2's heading "after the
pinned build" is right, but it should add that RC1 already ran with them (R09).

**User documents.** `docs/guides/privacy-security.md` says of the offline fallback that "it never goes offline silently".
At 3190b5597 that was wrong for one path: a role answer cut off at the token limit was replaced by the offline
generator without notice (manuscript Section 8.2, item 19). On main, MG-1141 (pass, 2026-12-12) records and announces
it, so guide and code agree again (from the MG-1141 code and spec; R33 updates the manuscript). README's statements on versions, transcripts and reproduction were compared with the
code by text search only. No other disagreement was found, but not every sentence was checked: **open**.

**Two claim records to correct** (by the record's owner; the sentences also stand in each record's history, which stays):

- `evidence/literature/C18.json`, `revised_claim`. Replace the words from "it validates the palette" to "across tracks"
  with: "the evidence build 3190b5597 checks the palette against the tracks, offers selectable order profiles and has a
  near-duplicate screen between tracks, but none of these has a result: E31 was not estimable and E32 did not run".
- `evidence/literature/C09.json`, `revised_claim`. Replace "no hardware power cut, second-machine transfer or paper
  experiment has tested recovery, restoration, branching or transfer" with: "one experiment (E08, exploratory) lost no
  accepted revision in 595 killed processes; no power cut, second-machine transfer, restoration or branching was tested".

## Part 2. RP-286: second referee pass

**Verdict: objections answered, patches proposed; open until the patches are in the manuscript.** Types: overclaim,
missing comparison, unclear method, unsupported sentence, internal contradiction. Most serious first.

| No. | Type | Objection | Answer |
|---|---|---|---|
| 1 | Overclaim | The abstract and the principal findings rest on 183 plans chosen because they had been accepted. The fresh failures (736 of 1,064 counted paid cells) appear only in Section 6 | **Narrow**: say it in the abstract and Section 7.1 (R01, R02) |
| 2 | Unclear method | Section 3 describes f30c9b8d; RC1 ran 3190b5597. Several defects given as findings had changed by then, and no sentence says so. A reader will think RC1 ran with them | **Concede**: one "Two builds" paragraph and version labels (R03 to R09) |
| 3 | Internal contradiction | The abstract says 18 entries "met their registered criterion". Slot D says three of them (E11, E39, E60) had none. 15 met one | **Concede** (R10, R11) |
| 4 | Internal contradiction | Section 5.9 says the planned reruns are "none yet run". Section 6.2 reports eight entries of those designs | **Narrow**: related designs, other build, partial cover (R12, R13) |
| 5 | Internal contradiction | "False refusals were not measured" and "crash injection deferred", but E06 measured the first in one narrow case and E08 killed 595 processes | **Narrow** to what is still missing (R14 to R18) |
| 6 | Overclaim | Identical output on two builds is called the strongest result, but Section 5.8 says the language sources, engines and command line did not change between them. It was expected | **Narrow** (R19). The thesis wording ("repeatable, same machine, same build") can stay |
| 7 | Unsupported sentence | "Validity or control is tested apart from listening quality in a minority" of sixteen systems. By my reading of the report's own tables about 11 of 16 have some such check | **Concede**: state no share (R20, R21). My count needs a second reader |
| 8 | Internal contradiction | Slot D "move no claim", then narrows three reasons | **Narrow** (R22) |
| 9 | Internal contradiction | The refused R-1 cell is a "recorded failure" in Section 8.3, item 22, and excluded in Slot C. "120 cells" and "1,065" follow the wrong one | **Concede** (R23 to R25) |
| 10 | Unclear method | Arms C and D are called matched on budget. Measured totals are 16.95 and 20.59 USD, so D cost about 21% more | **Narrow**: "designed to match", with the measured medians (R26). The lead decides whether the cost may appear before Slot G is filled |
| 11 | Unclear method | E17 prints a minimum detectable effect of 0.55, though no song differed. E10 beside it was rescaled | **Narrow** (R27) |
| 12 | Unclear method | E04: "does not show that the finder can tell a planted recurrence from chance" stands beside an AUC of 0.81, whose interval excludes 0.5. A referee will call this wrong | **Open, for the lead**: rulings §184 fixes this text, so no patch. Suggested: "at the shipped threshold, a hit does not tell a planted recurrence from chance repetition" |
| 13 | Unclear method | E41's 0.910 counts 73 unchecked relations as not held | **Narrow**: give both shares (R28) |
| 14 | Internal contradiction | "Typed parameters" in Section 3.3; Section 3.2 says ranges, not types | **Concede** (R29). "Typed" for tool schemas may stay |
| 15 | Unsupported sentence | "No X1-X8 experiment used the network" is a declaration in the manifest, not a measurement | **Narrow** (R30) |
| 16 | Internal contradiction | "No ablation isolates" the plan, but E02 removes its section blocks | **Narrow** (R31, R32) |
| 17 | Unsupported sentence | "LLM outputs are recorded" reads as if full replies were kept | **Concede** (R34, R35) |
| 18 | Missing comparison | Kulitta (Quick and Hudak 2013), an earlier system that plans and then writes notes without a language model, is not cited | **Concede, open**: the text is not in the PDF folder and no query was allowed. Read it first, then add one sentence to Section 2. Novelty is not claimed, so no result changes |
| 19 | Missing comparison | No other system, no direct-notes arm at equal budget, no listener | **Concede**: already stated in the abstract and Sections 8 to 10. This limits the paper to a system description with an audit |
| 20 | Unclear method | Songs of the model arms may hold parts written by the offline engine, and the counts U and L are still blank | **Concede**: fill them in Slot G. The repair on main is noted in R33 |
| 21 | Overclaim | p values and Holm families in an exploratory report suggest confirmation | **Rebut**: they are kept because they were registered. The text says that no result confirms a claim |
| 22 | Overclaim | Byte-identical output is a property of any deterministic compiler | **Rebut**: Table 10 calls it generic, and the thesis is limited to repeatability |

**Earlier findings under RP-286.**

| Finding | State in the manuscript |
|---|---|
| "Typed" to "schema- and range-validated" | Done in the abstract and introduction; one left (R29) |
| Roundtrip is serialisation of the notes | Done (abstract, thesis) |
| Limits of the user-set spend caps; repeats by the same team | Done (Section 5.3; Section 9, item 11) |
| CI as a second toolchain | Not stated. Optional; only green runs could support it. Open |
| X8 check by the same team; unlogged analyze runs | Done (reproducibility text; deviation 9) |
| Network use is declared, not measured | R30 |
| Kulitta | Open (objection 18) |

**Claim grades.** No upgrade is proposed. C13-R1 stays at grade C (rulings §183). C13-R1, C20-R2 and C01-R2 stay
narrowed by E41, E64 and E49. C18 stays a design proposal: its features exist, its results do not. C09 gains one
exploratory result on killed processes, which does not raise its grade.

## What was not checked

- No build, test or program was run; "agrees" means the code was read.
- Costs come from the RP-031 report, not from the wire logs.
- Not every README or guide sentence was compared with code, and not every fix in Table T2.
- Cited papers were not reopened.
- Patches were tested only for matching exactly one place in the text at `research/paper` c3c8e59d1, and for not
  overlapping each other. They were not compared one by one with later edits.
