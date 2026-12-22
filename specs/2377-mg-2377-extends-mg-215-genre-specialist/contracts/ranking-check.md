# Contract: style ranking change check (MG-2377)

Program `genre_ranking_change_check <mode>`:
- `ranking`: prints `genre_ranking_change_check: OK ranking (promised score met, order and top five hold, N order changes explained, profile request leaves ranking)` and exits 0 when every oracle holds.
- `ranking-planted`: runs the same oracle with the pre-change ranking; prints `genre_ranking_change_check: OK planted (ranking-planted caught)` only if it fails.
