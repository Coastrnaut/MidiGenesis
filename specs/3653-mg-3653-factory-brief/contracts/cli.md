# CLI contract: midigenesis factory (MG-3653)

```text
midigenesis factory brief --profile ID --seed S [--title T] [--tempo N] [--metre A/B] [--swing N] [--scale "TONIC MODE"]
        [--family F] [--front L,L[,L,L]] [--grid "..."] [--hook "LANE:NOTE/STEPS,...^TOP"] [--form "density:name=bars,name=bars,..."] [--surprise T]
        [--ending T] [--out FILE.json]
midigenesis factory pool --profile ID --count N --seed S --out POOL.json
midigenesis factory check-pool POOL.json
midigenesis factory import POOL.tsv --profile ID --out POOL.json
```

- `brief` prints the canonical JSON and a newline, or writes FILE atomically; `--out` refuses an existing file (`factory.exists`).
- `pool` prints `pool: <N> briefs, sha256 <hex>, <path>`.
- `check-pool` prints `brief <n>: <code>: <detail>` per problem, then `check-pool: <N> briefs, <P> problems`.

| Exit | Meaning |
|------|---------|
| 0 | ok |
| 2 | usage (unknown option, missing --profile, --seed, --count or --out, count outside 1-1000, a seed that is not a number) |
| 3 | I/O (unreadable, over 16 MiB, write failed) |
| 4 | parse (not JSON) |
| 5 | validation: `factory.import`, `factory.profile`, `factory.brief_range`, `factory.exists`, `factory.pool_exhausted`, or check-pool problems |

Errors print `error: [<code>] <detail>` on standard error.
