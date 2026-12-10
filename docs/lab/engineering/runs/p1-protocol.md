# P1: MIDI production lane on key 4 (protocol v1; fixed before the first send)

**Label:** "P1 MIDI production, exploratory, not evidence". This lane makes no claims and has no quality scores, and it is never pooled with any study line.

**Approvals (verbatim, EST):**
- Owner, PM session ~13:51: "P1+P2+P3 (Rec.)" and "Optimised build (Rec.)".
- Owner, PM session 13:56: "key 4 is its own 200$ limit, we should slice it off to another paralel runner"; ~13:58: "and start it up asap".
- Owner, PM session 14:10: "Yes, use all of key 4".
- Lead session: "Yes, approve P1+P2+P3 (Recommended)", "Yes, fence key 4 (Recommended)" and "Yes, raise P1 (Recommended)".
- Research rulings: §85, §86 (with its addendum), §88 and §90.

**Build:** "optimised build 65bcd68d7 + p1-stream patch 0a05f7f21". It runs only from `C:/GIT/MidiGenesis-out/reserve-build/v2p-streams-0a05f7f21/release/mg_qt_tests.exe` (sha256 d53f26ae329d548963aaa4c6eaed60e257d7d7fd8557064880e7c071be82421b; bin-manifest 8ac8f75c…51be), with the binary's sha256 logged at the start and on every song row. The patch diff touches only stream registration, ledger and mutex naming, the cap file and its test (§90.1).

**Key and stream:** key 4 only, on stream `p1` with its own ledger `<main>/p1/`, its own mutex and its own cap file.
- **Fence:** one logged command fences key 4 out of the main ledger before the first send: `real_validation stream-seed --stream p1 --keys key-4 --fence-main yes`. It is retried on rc 4 between frozen songs, and its before and after lines are logged.
- **Ring:** the frozen ring never uses key 4.
- **Accounting:** with `--share optimised --stream p1`, spend and reservations book only to `<main>/p1/` and its cap file `p1/r6-share-optimised-cap.jsonl`, never to lane O's `optimised/` share or its 305 cap. The planted test shows this on the exact binary (O's ledger is unchanged after a p1 run).

**Cap:**
- The P1 cap is key 4's provider room less a 5.00 USD margin, set once from the owner's console reading or the stream ledger at the start, and at most 195.00.
- Per song, C = S + min(W, P1cap − P1 spent).
- The 6.00 USD per-song tail alarm pauses the lane.
- The lane stops at the first spend refusal on key 4. Key 4 has no next key, and the song is never resent.

**Command per song** (exactly lane O's arm-O command, o-run.sh:72 COMMON plus :74 AOPT for arm O; only the brief, seed, out/work/checkpoint paths, --stream p1 --keys key-4 and --cap differ; o-run.sh carries no --max-tokens/--plan-max-tokens flags, so neither does P1):
`aisong --provider claude --model claude-opus-5-5 --share optimised --stream p1 --keys key-4 --cap C --effort high --timeout 600 --repo <the same $REPO as o-run.sh> --seed 1 --brief-id ID --brief TEXT --duration 180 --role-tool-turns 32 --aisong-repairs 5 --role-max-tokens 4096 --session-output-tokens 65536 --checkpoint <f>/checkpoint.jsonl --keep-copy <songs> --out <f> --work <f>-work`
Each song gets a no-send dry run first; the dry run's worst case W gates the send.

**Briefs:** only from the isolated writer pool p1 (C:/GIT/MidiGenesis-tmp/briefs-iso/p1-batch-NN.txt).
- **Sealing:** batches run in manifest order and in file order within a batch, one song per brief, seed 1. A batch is used only after its MANIFEST sha256 line is committed (P1 run log or the amendment section below) and research has spot-checked it.
- **Rerun:** a brief that fails is not rerun, except a provider refusal with zero tokens, which reruns as the same cell (attempt 2).

**Concurrency:** one song at a time. P1 runs alongside the frozen ring (key 3) and the optimised lane (key 5).
- **429:** a 429 is operational. The driver waits 60 s and retries the same cell's dry-run gate, at most 3 times, and never resends an uncertain request.
- **Pause marker:** if `C:/GIT/MidiGenesis-out/PAUSE` exists at a song boundary, the driver logs "paused" and waits until it is removed (§90).
- **Window:** no new song starts after Sat 12-12 22:30 EST.

**Kept outputs:** each song as .mid under `C:/GIT/MidiGenesis-out/midi-production/P1/songs/`, with index.csv (row, brief id, batch, seed, build sha, binary sha256, key, S, W, C, charged, minutes, rc, .mid sha256).
- **Committed:** only paths and hashes.
- **Log:** `C:/GIT/MidiGenesis-out/midi-production/P1/P1-run.log`. Times come from plain date in EST.

**Reported:** song count, USD per song, wall time per song, stops (refusals, timeouts, alarms) and any unfunded rows as "not run (funds)".

**Owner notice (§90.4):** the PM told the owner about the patch label ("optimised build 65bcd68d7 + p1-stream patch 0a05f7f21", first send ~18:30 instead of 16:30) at ~14:15 EST in the PM session; owner confirmed 14:20 EST "Yes, keep the patch".

## Amendments (append-only)
- Batch 01: p1-batch-01.txt sha256 a465cb42855d4beda09ae43cc3ecaf387fcd47e88596d8852a3c76cb67f5fdd8 (25 briefs, writer 14:16 EST; research spot-check passed).
- Batch 02: p1-batch-02.txt sha256 23df37cd5e408cbe481f7bb3ca4d398d4059701583c8af389d3a6f8453c7c856 (25 briefs, writer Thu Dec 10 14:17:28 EST 2026; research spot-check passed 14:3x EST).
- Batch 03: p1-batch-03.txt sha256 ae48af91384444d8c21ebfc9558734ba9121b8d5fa1d9849c6c0c8cd7f3b1c33 (25 briefs, writer Thu Dec 10 14:18:07 EST 2026; research spot-check passed 14:3x EST).
- Batch 04: p1-batch-04.txt sha256 ca21b0d2d2c072568125751c5e0f872f31e1943a3f6e17ef70a7f9e0d2ab129c (25 briefs, writer Thu Dec 10 14:19:01 EST 2026; research spot-check passed 14:3x EST).
- Batch 05: p1-batch-05.txt sha256 16404b361158851bb53a9bfb89ae39edf6b41a03d59c15f3429da7f12b57d084 (25 briefs, writer Thu Dec 10 14:19:42 EST 2026; research spot-check passed 14:3x EST).
- Batch 06: p1-batch-06.txt sha256 043af31deab13cb9b18a4e9aba8a81b409df9e3a177b644611c4b8304b33a88c (25 briefs, writer Thu Dec 10 14:20:31 EST 2026; research spot-check passed 14:3x EST).
- Batch 07: p1-batch-07.txt sha256 2079a3ed37914df43ea8b6a6bc65832f3d981014b7ff63d67d4079943f21c92b (25 briefs, writer Thu Dec 10 14:21:13 EST 2026; research spot-check passed 14:3x EST).
- Batch 08: p1-batch-08.txt sha256 a13aebd11a743cc57ae75908fb72afb0ca0bc5da693005fede9dc64659ebeb1e (25 briefs, writer Thu Dec 10 14:21:55 EST 2026; research spot-check passed 14:3x EST).
- Batch 09: p1-batch-09.txt sha256 6440fb6569e48bf4a4d1a726570e914adfe12937ad5ed51d15f591ad42c389bd (25 briefs, writer Thu Dec 10 14:22:54 EST 2026; research spot-check passed 14:3x EST).
- Batch 10: p1-batch-10.txt sha256 5243b8b2cfb82b8e0f0dd898f63a8b7556d1a505932cdcd91fbeea81789ae15f (25 briefs, writer Thu Dec 10 14:23:45 EST 2026; research spot-check passed 14:3x EST).
- Batch 11: p1-batch-11.txt sha256 90b0ebe4ce9b728ed7b996df4026e76ec23c26a53cd3d78206f6cb76ef18d903 (25 briefs, writer Thu Dec 10 14:24:35 EST 2026; research spot-check passed 14:3x EST).
- Batch 12: p1-batch-12.txt sha256 07f977b4eada9c0b2abb26a091833f821098e18ce4b9137cbb1d425ea191ff0d (25 briefs, writer Thu Dec 10 14:25:25 EST 2026; research spot-check passed 14:3x EST).
- Note (research ruling): p1-0158 runs as written (sealed order kept); its mode wording names both D major pentatonic and D Mixolydian, an ambiguity only, logged in P1-run.log.
- Cap (owner provider reading, relayed by the PM): key 4 "0 of 200" in the Anthropic console at 14:35 EST 2026-12-10, so the room is 200.00 and the P1 cap is 195.00 (room less 5.00).
