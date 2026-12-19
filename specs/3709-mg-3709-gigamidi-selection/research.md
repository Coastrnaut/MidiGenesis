# Research: MG-3709

- Decision: stream the CSV with a small RFC 4180 state machine over a 1 MiB buffer; two passes plus one sha256 pass.
  Rationale: 1.25 GB; a full load would double memory. Alternatives: one pass with deferred G3 (rejected: G3 needs the
  whole CSV's G1/G2 labels first).
- Decision: one MIDI parse per candidate gives both the content hash and the section 1.4 facts.
  Rationale: halves I/O. The facts code is MG-3704's, refactored to take a parsed file.
- Decision: content hash lines "d p o l" (drum 0/1, pitch, onset and duration in 1/48 beat steps, rounded half away
  from zero), sorted, joined with LF, sha256. Notes paired per (track, channel, pitch) first-on first-off; a note still
  on at its track's end ends there; zero-length notes kept. Rationale: the research-datasets.md definition; SMPTE
  division files have no beat and count as parse failures.
- Decision: Lakh content set = MG-3704 corpus.tsv files; Lakh MD5 set = corpus.tsv plus rest.tsv. See spec
  Clarifications.
- Decision: worker threads (--jobs, default 4) over the candidate list; results by index.
- Decision (amendment 12): letters and digits without a Unicode database. Non-ASCII separators are U+0080-00BF,
  U+00D7, U+00F7, U+02B9-036F, U+1AB0-1AFF, U+1DC0-1DFF, U+2000-2BFF, U+2E00-2E7F, U+3000-303F, U+FE00-FE6F, fullwidth
  punctuation (U+FF00-FF0F, FF1A-FF20, FF3B-FF40, FF5B-FF65, FFE0-FFFF), U+1F000-1FAFF and U+E0000-E007F; every other
  code point counts as a letter or digit. Rationale: the casefold already covers the scripts the keys use; a table
  keeps the rule portable. Groups form over the Lakh corpus and kept GigaMIDI keys (the keys that receive folds).
  Amendment 14 rule 6: the table is lakh.cpp's kVariantSeparators; its text (one uppercase "XXXX-YYYY" line per block,
  lakh::variantSeparatorTable) is hashed into selection.json as artist_variants.separator_table_sha256, with the
  count of non-ASCII variant groups. No Unicode normalisation is done: a precomposed accent (U+00E9) and its decomposed
  form (e + U+0301, whose combining mark is removed) give different variant forms, an accepted small leak risk.
- Decision: the eligibility decision is one function returning the first failing reason or the genre and tier.
