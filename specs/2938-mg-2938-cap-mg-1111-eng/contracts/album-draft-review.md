# Contract: MG-2938 draft album review

| Command | Observable | Expected |
|---------|------------|----------|
| `studio auto album ... --seed 1/2` | result.album.revision | T1, T2 distinct |
| `studio album duplicates --album T` | result.album.token | T |
| same | result.tracks[].id | equal to result.order |
| same | result.tracks[].branch | T1's set disjoint from T2's |
| same | result.report.pairs[] (a, b) | the expected pairs of T's order |
| `studio album check --album-revision T` | result.album.token, result.order.tracks[].track | T, same order |
| `info` | main head | unchanged after every command |
| `--album unknown` | exit | 2 |
| planted | T2 pairs vs T1 expectation; T2 branches vs T1 | rejected |
