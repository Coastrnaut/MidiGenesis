# Data model: Evidence C04-R4 (RP-053)

Reuses `specs/rp-001-evidence-round2/data-model.md` and `specs/rp-050-c04-r1-evidence/data-model.md`.

## Reason C04-R4 (after)
- `text`: original blocked reason (unchanged); `revised_text`: replaced revision-3 wording (unchanged unless NP-Bench
  is dropped); `status`: replaced.
- `links`: NP-Bench, Brun (counted) + verified STALE, RoCo, HMAS (unreviewed, `merged_from: "scout-llm"`).
- `removed_links`: + Cassandra and TeamWATCH, each `{work_key, title, removed_in: 3, reason}` from the round-2 review.
- `contrary`: Zhang et al. failure attribution, Cassandra (single entry), NP-Bench sequential tie + verified CodeCRDT.
- `argument_note`: <= 4 sentences with the 5 reviewer fixes.
- `no_direct_search`: music trail, >= 6 queries over >= 2 sources.
