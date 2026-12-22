# Contract: `studio album arc --suggest-order` (MG-2673, extends MG-702's studio-album-arc.md)

```
midigenesis_ws studio album arc --project P [--album TOKEN] --order-profile NAME --suggest-order [--seed N] --json
```

- Parameter `suggest_order` (boolean, default false). Without it the envelope is exactly MG-702's.
- With it, a chosen profile and orders > 0: `result.suggestion` = `{order, score, applied: false, same_as_album,
  statement}` (see data-model.md). `score == result.arc.best_score`.
- Exhaustive: the first order reaching the best score in lexicographic permutation order of album positions starting
  from the album order. Sampled: the first sampled order (same seed) reaching the best score.
- Statement (exhaustive): "advisory: an order of the same tracks reaching the best score <S> of <N> orders under
  <profile>; the album is not re-ordered". Sampled: "... the best of <N> sampled orders ...". When `same_as_album`:
  "advisory: the album order already reaches the best score ...".
- No profile: outcome `no_profile_chosen`, exit 0, no `suggestion`. Unknown profile: `ws.album.order_profile` exit 5.
- Side effect `read`: no workspace change. Offline.
