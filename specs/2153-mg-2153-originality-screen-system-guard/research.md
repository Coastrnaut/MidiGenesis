# Research: MG-2153

## R1 Home
- Decision: core analysis module next to the MG-669 screen; callers (studio, evidence) can wrap it later.
- Alternatives: an mg_evidence command over run folders (rejected for now: run-record formats differ per lane; the rule logic belongs in core and is reusable).

## R2 Byte parts
- Decision: 64-byte windows at stride 32 of the reference file; any contiguous shared part of at least 96 bytes contains one whole window, so detection is guaranteed from 96 bytes. Whole file and its base64 text are also searched.

## R3 Note-block id
- Decision: sha256 of the track's notes sorted by (start, pitch), one line "pitch start duration" each, LF. Hex tokens in content are compared to the file and block hashes whole or as a 16+ digit prefix.

## R4 16-note runs
- Decision: reference windows keyed by (pitch, start - start of first) for 16 consecutive notes in (start, pitch) order; candidate lists sorted the same way and looked up. Exact, as §8 (ii) says (triviality ignored).

## R5 Overlap alarm
- Decision: the shipped `originalityScreenJson` outcome `hit` with references as sources (provenance `approved:synthetic reference`). The §6 matcher (9c) is a separate registered item.
