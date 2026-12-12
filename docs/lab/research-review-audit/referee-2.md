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
evidence build had already changed the behaviour behind most of its headline defects (objection 1). The item can close
when R01, R16-R20 are applied.

| Claim | Manuscript sentence | Code at 3190b5597 | Code at main | Agree? |
|---|---|---|---|---|
| C18, album layer | Section 3.9: "The pinned build has no album, setlist or collection layer"; Section 6.2: "the build has no command that measures links between tracks" (E31) | An album layer exists: `src/composer/album.cpp`, `midigenesis_ws album`, and `studio album` with `motif-map`, `sequence --order-profile`, `duplicates`, `relations`, `arc`. There is no `studio album links` | Same, files moved | Section 3.9 yes, for the pin. E31 only if "links" means the registered detector: `motif-map` does report where declared motifs occur in each track (R17). **Claim record C18: no.** It says the layer has no order profile to choose, no duplicate screen and no palette check. All three exist at 3190b5597 (`album_sequence.cpp:205`, `studio_album_duplicates.cpp`, `album_metrics.cpp:540-591`) (R18) |
| C12-R3, resend | Section 3.4: "no automatic resend of an uncertain request by the application (the HTTP library below it may resend on HTTP/1.1; untested)" | Only a rate limit may be resent (`resilience.cpp:30`, `:69`). The upload body cannot be rewound, so the library cannot resend it either (`llm.cpp:52-85`) | Same | Yes. The bracket holds for the pin only (R16) |
| 5xx retry | Not in the manuscript. Technical report Section 2.4 and Table T2: only tests call a retry of HTTP 500, 502 and 503 | Removed: these are `Ambiguous` and held for the person (`retry_policy.cpp:60-67`) | Same file | Yes. **Removed and documented.** It went in dde52f17, before the evidence build. At the pin nothing in `src/` called it |
| C11, versions | Section 3.4: "model versions are recorded, not pinned ... the connect step did not use them" | A pinned model can be set and is never replaced (`connect.pinned_unavailable`); the audit adds `requested_model` when the served id differs, and `latency_ms` | Same, plus a capability fingerprint | Yes for the pin. For RC1 the sentence to use is Table 11, item 35: model pinned by id (R16) |
| C20 and C09, records | Section 5.1: "LLM outputs are recorded but not shown to be reproducible" (also Sections 7.1, 7.2, 9) | The default record holds hashes, usage, outcome and the accepted musical result. Prompt and answer text only with transcripts, off by default (`audit.h` `kAuditRecordFields`; `transcripts.h:40`) | Same | **Too wide** at all three builds. The C20 record says it correctly; the manuscript lost the limit (R19) |
| C09, recovery | Section 6.2, E08: 0 losses in 595 killed processes | Matches the stored result | - | Manuscript yes. **Claim record C09: no.** It still says no paper experiment has tested recovery (R20) |
| C16, tempo ranges | Section 3.3: "Genre tempo ranges were handled inconsistently across generation, the genre specialist and the AI layer" | Consistent: one shared soft range (`song.cpp:96-104`, `genre_specialist.cpp:71-76`, `ai.cpp:604`); a note up to 10% outside, a warning beyond | Same | Yes for the pin, and past tense. Fixed in 4f7b94c6, before the evidence build (R16). Reason C16-R4 describes the pin without saying so |

**The drift list** (`docs/lab/round6/paper-code-mismatches.md`). All fixes listed in technical report Table T2 that were
checked here (6a3fe843, 791e516d, 027ec269, a68a277c, dde52f17, 99d77469, 2894e557, 1fe09d72, c68c9b4d, f75e3cb3,
185e8261, b9fd5893, 4f7b94c6, 5189a7a7, b95cdac8, c6c4fc05) are ancestors of 3190b5597. So Table T2's heading "after the
pinned build" is right, but it should add that RC1 already ran with them (R21).

**User documents.** `docs/guides/privacy-security.md` says of the offline fallback that "it never goes offline silently".
At 3190b5597 that was wrong for one path: a role answer cut off at the token limit was replaced by the offline
generator without notice (manuscript Section 8.2, item 19). On main, MG-1141 (pass, 2026-12-12) records and announces
it, so guide and code agree again. README's statements on versions, transcripts and reproduction were compared with the
code by text search only. No other disagreement was found, but not every sentence was checked: **open**.
