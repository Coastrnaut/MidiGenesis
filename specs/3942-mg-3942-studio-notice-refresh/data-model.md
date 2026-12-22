# Data Model: MG-3942

- **Shown notice** (`PrivacySummary shown_`): set by `refreshPrivacy()` (construction, the page's own changes, Refresh
  notice).
- **Changed lines** (`std::vector<std::string>`): `noticeStaleIds(shown_, privacyInputFor(settings_, currentPolicy))`.
- **Last announced set**: the changed-line set at the last alert post; a post happens only when the new set is non-empty
  and differs from it; cleared on refresh and when the set becomes empty.

| State | Mark | Notice text |
|-------|------|-------------|
| current | hidden | as shown |
| out of date | "Out of date: ..." with count and names | as shown (unchanged) |
| after Refresh notice | hidden | rebuilt from the current inputs |
