# Contract: studio album sequence --order-profile low-energy-v1

- Accepted names: classic-v1, rise-v1, arch-v1 (frozen catalogue), low-energy-v1 (advisory sequence profile), none.
- Unknown name: ws.album.order_profile "unknown order profile 'X' (classic-v1, rise-v1, arch-v1, low-energy-v1 or none)".
- With low-energy-v1 the objective's profile part is breaks x 1000000; `sequence.profile` is "low-energy-v1"; the
  result adds `low_energy` (data-model.md). Not combined with --profile-file (existing error).
- Side effect read; the album is never reordered. Other profiles: output byte-identical to before.
