# Contract: storage status (MG-2808)

Amends specs/335-mg-335-workspace-health (additive; that folder is not edited).

`StorageStatus describeStorage(std::optional<std::uint64_t> freeBytes, std::uint64_t minFreeBytes, const std::optional<SavedAt>& last)`
with `SavedAt{std::uint64_t version; std::string when;}` (`when` is formatted by the caller).

Text:
- free part: `<X.Y> GB free` (>= 1 GB) or `<X.Y> MB free`; unknown: `free space unknown`.
- saved part: `last saved <when> (version N)`; none: `nothing saved yet`.
- normal: `Space: <free part>, <saved part>`
- low (free < margin): `Low space: <free part> (needs <M.M> MiB); saving will stop until space is freed. <Saved part capitalised>`
- accessible: `Storage: ` + the text.

Studio: QLabel `storageStatusLabel`, Tab focus, hidden without an attached workspace, refresh on `saveStateChanged` and
every 60 s, the low text posted to the status message once each time the state becomes low.
