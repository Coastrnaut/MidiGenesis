# w4-s28 missing and partly done ideas

Slice: red-team screening tables for C02, C03 (R3 round and main), C04 at pin f91f77541.

## Literature evidence tooling (screening tables)

- R-IDEA-22800 (missing): a work key holds HTML markup (C02 line 336); nothing validates screening-table keys.
- R-IDEA-22801 (missing): one work screened under two ids double-counts it in base rates and can get two different exclusion reasons; no screening dedupe exists.
- R-IDEA-22812 (missing): stance and decision disagree ("irrelevant" but "include", C04 line 244) and 213 C04 rows share one reason naming three different grounds; no validator, no per-row reason.
- R-IDEA-22813 (missing): peer-review letters, figure, table and supplement DOIs and query noise sit in the tables as excluded rows; no record-type filter.

## Literature coverage

- R-IDEA-22802 (missing): opposing works excluded only for lack of an open-access copy (C02, C03-R3, C03); unread contrary evidence is not listed with its possible effect on the verdict.

## Study design

- R-IDEA-22805 (missing): adherence is not reported by how many constraints a brief sets, though compliance falls as constraints pile up.
- R-IDEA-22808 (missing): role profiles are not tested against a budget-matched single agent following the same role partition.

## Product behaviour

- R-IDEA-22803 (partly done): key, chord and section labels have no confidence or competing reading, though harmony and form analysis is contested.
- R-IDEA-22807 (missing): results do not list which rules each engine guarantees and how many soft-rule violations remain.
- R-IDEA-22809 (partly done): per-role providers exist, but there is no warning when the critic and the writer share a model family.
- R-IDEA-22810 (partly done): the semantic merge check runs on branch merges but not on parallel role merges.
- R-IDEA-22811 (partly done): a fault locator exists, but a failed role step does not stop the roles that build on it.
