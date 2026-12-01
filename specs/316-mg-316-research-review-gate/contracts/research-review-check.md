# Contract: scripts/research_review_check.py

```
python -I scripts/research_review_check.py [--sources PATH] [--review PATH] [--plan PATH]
```

Exit 0 and one summary line `research review: ... 0 defects` when valid; exit 1 with one `ERROR <rule>: ...` line
per violation; exit 2 when an input is unreadable. Standard library only, no network.

Rules: `count` (>=40 verified Round 3), `fields` (url, access_date, locator, verification_level, limitations
non-empty for every Round 3 source), `cocreation` (>=5 listed, existing, verified), `plan-source` (each section-3
URL matched or mapped), `decision` (row fields valid, sources exist, owners in range, each section 3-6 present,
D-301..D-313 present), `sections` (required headings), `clearance` (forbidden wording), `inventory` (every Round 3
source ID appears in the review inventory table and no unknown IDs).
