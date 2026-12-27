# Contract: album bible arm (MG-1235)

`realiseBibleArm(options, provider) -> Result<BibleArmResult>`

Per song, in order: build the request (system = base system + bible block when a bible is set; one user turn naming the
track id; model label) -> `provider.send` -> plan = answer text, or the song's plan when the answer is empty -> parse ->
apply bible (key: kept when in the set, else the nearest set key by circle-of-fifths steps, ties to the earlier key;
tempos: clamped to [min, max]) -> compile at `seed` -> SHA-256 of the SMF (export V3).

Bible block: `Album bible <id>: keys K1, K2; tempo band MIN-MAX BPM; harmonic signature S; palette part=program, ...;
motifs NAME: MGL; ...` (empty fields omitted).

Command: `studio auto album --project P --album-brief FILE --arm shared-bible|independent [--seed N] --json` returns the
result JSON; offline, writes nothing. Usage error (exit 2): `studio.usage.arm` (unknown arm, or an option
of the loop). An error below is reported as `studio.validation.<code>` (exit 5).

Errors: `album.bible_arm.songs` (no songs), `album.bible_arm.provider` (provider failure, names the track),
`album.bible_arm.mgl` (parse or compile error, names the track). Result JSON schema `mg.album_bible_arm/1`.
