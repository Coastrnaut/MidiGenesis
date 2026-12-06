# Contract: `studio album arc`

```
midigenesis_ws studio album arc --project DIR [--order-profile classic-v1|rise-v1|arch-v1] [--album TOKEN] [--seed N] --json
```

- Envelope `mg.studio.cli/1`; side effect `read`; needs a persistent project (the Qt-free host refuses it as for every
  album command).
- Exit 0 with `result.outcome` `scored` or `no_profile_chosen`.
- Errors (existing codes): `ws.album.order_profile` (unknown profile), `ws.album.none` (no album, exit 7),
  `ws.album.token` (unknown album revision), usage errors exit 2.
- Percentile = 100 x (worse + equal/2) / orders, lower score better; exhaustive up to 8 tracks, otherwise 10,000
  orders sampled with the seed (default 20261203).
- Output byte-identical on rerun with the same inputs.
- The profiles and their rules are the frozen catalogue `docs/lab/engineering/rounds/round6/contracts/order-profiles.md`.
