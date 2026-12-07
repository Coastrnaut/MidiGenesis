# Data model: Full re-read audit (RP-176)

## Manifest (`docs/lab/paper/archive/reread-audit/manifest.json`, lead)
- `_pin`: {commit (research-paper sha), register_sha256 (sha256 of evidence-register.json), counted_links (int),
  built (ISO date), refetched [{claim, work_key, old_sha256, new_sha256, source_url, date}]}
- `C01`..`C20`: list of ManifestLink {reason, work_key, title, authors, year, pdf (absolute path), pdf_exists (bool),
  sha256, sha_ok (bool)}
- Validation: the (reason, lower-cased work_key) pairs equal the register's counted pairs at the pin.

## ClaimAudit (`docs/lab/paper/archive/reread-audit/reread-CXX.json`, reader)
- claim, reader, date, pin {commit, register_sha256}, links [LinkAudit], totals Totals,
  engineering_opportunities [Opportunity] (0..3)

## LinkAudit
- reason, work_key, pdf, sha256_expected, sha256_actual, hash_ok, text_method (pdftotext | page_images | none)
- identity {result ok|defect, note}
- locator {result ok|off_by_one|missing, pages, note}
- numbers [{field finding|entailment|limitations|counterevidence, value, found bool, page, note}]
- quotes [{field, text, found bool, page}] (text at most 25 words; spec FR-017)
- entailment {result ok|defect, note}
- directness {recorded, result ok|defect, note}
- music_domain {recorded bool, result ok|defect, note}
- manuscript [ManuscriptCheck]; not_cited (bool, true when no citing line exists)
- reference_entry {line int|null, result ok|defect|absent, note}
- defects [Defect]
- verdict ok|minor|major; changes_counted bool
- Validation: verdict = worst defect severity (ok iff defects empty); changes_counted = any defect.changes_counted;
  changes_counted defects are major; hash_ok false implies a full_text major defect; every non-ok ManuscriptCheck has
  a matching manuscript Defect.

## ManuscriptCheck
- line (1-based, manuscript at pin), sentence, verdict ok|minor|major|false_match, note, fix (required unless ok or
  false_match)

## Defect
- n (1-based within the link), field identity|locator|finding|entailment|directness|music_domain|limitations|
  counterevidence|manuscript|reference|full_text, line (manuscript or reference defects), severity minor|major,
  current, problem, fix, fix_kind replace_text|replace_locator|uncount_via_review|refetch, changes_counted bool

## Totals
- links, ok, minor, major, hash_failed, changes_counted, manuscript_checks, manuscript_non_ok

## Opportunity
- title, sources [{work_key, locator}] (>= 1), gap, proposal

## Round-14 review (`lit/review-round14-CXX.json`, independent reviewer)
- Existing review format: reviewer, date, scope, method, full_text [{work_key, source_url, cache_file, sha256, bytes,
  pages, read}], links [{reason, work_key, reviewer, identity, locator_checked, finding_accurate, verdict, directness,
  full_text, notes}], reasons [{id, countable_links, direct_links, comment}], argument_notes, claims, totals.

## Summary (`docs/lab/paper/archive/reread-audit/reread-summary.md`, lead)
- pin; per-claim table (links, ok, minor, major, hash_failed, changes_counted); totals; hash failures and resolution;
  applied, adapted, obsolete and declined fixes (with reason); manuscript changes (line, old, new); round-14 outcomes;
  counted totals before and after; engineering opportunities handed to RP-177 (count).

## State transitions (per defect)
reported (reader) -> applied | adapted | obsolete | declined (lead; declined allowed only for minor)
-> for changes_counted: reviewed (round-14 verdict) -> regenerated (register reflects the review)
