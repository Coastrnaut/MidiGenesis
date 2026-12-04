# Research: mg_ledger library, validate and the differential harness (MG-837)

## R1 Writer form of ledger.py

- Decision: reproduce `json.dumps(d, indent=2) + "\n"` (default `ensure_ascii=True`, separators `","` + newline and
  `": "`, float `repr`), keeping the input's line ending.
- Rationale: `save()` in scripts/ledger.py writes exactly that through `Path.write_text`, which translates `\n` to the
  platform newline. Measured on this checkout: the current ledger (LF) equals `json.dumps(json.loads(x), indent=2) +
  "\n"`; the ledgers at the round4/round5/round6 baselines have 58,690 / 61,707 / 64,857 CRLF line ends and equal the
  same text after CRLF→LF. The real ledger contains 3 floats, 0 raw non-ASCII characters and 8 `\u` escapes
  (`ö`, `–`, 6×`쳮`).
- Alternatives: always platform newline (fails the LF round trip on Windows); always LF (fails the CRLF history).

## R2 Ordered JSON instead of include/midigenesis/core/json.h

- Decision: own small JSON under tools/ledger.
- Rationale: core json.h stores objects in `std::map` (sorted keys) and normalises numbers; byte identity needs key
  order, Python's duplicate-key rule, integer text and lone surrogates. MG-836's helper layer links core json.h for
  reading only; consolidation can move this ordered value into a shared tools helper later.

## R3 Starting git portably

- Decision: C library `popen`/`_popen`, stdin and stderr via temporary files, POSIX single-quote or Windows
  double-quote argument quoting; no `std::system`.
- Rationale: C++20 has no process API; `popen` exists in the C runtime of both platforms and needs no Win32 header.
  `ledger.py` asks git through `subprocess.run([...], capture_output=True, text=True)` and uses `stdout.strip()`.
- Alternatives: reading the object database directly (packfiles, zlib, too large); CreateProcess (Win32, forbidden).

## R4 Python value formatting in messages

- Decision: port `str()`/`repr()`, equality and truthiness for JSON values.
- Rationale: messages embed `{preds}` (list repr, e.g. `['MG-300']`), `exit_code {x}` (`None`, `True`, `1.0`),
  `{st}` and `{c.get('log')}`; comparisons use Python equality (`0 == 0.0 == False`).

## R5 Encodings Python applies on Windows

- Decision: decode `git show` output as cp1252 (strict; undefined bytes are an internal error) and encode stdout as
  cp1252 on Windows; UTF-8 elsewhere.
- Rationale: with `-I` Python ignores PYTHONUTF8/PYTHONIOENCODING; on this machine
  `locale.getpreferredencoding(False)` and `sys.stdout.encoding` (piped) are both `cp1252`. Only the FR/SC id rule
  of the wording note and non-ASCII messages depend on it.

## R6 Planted fixtures in CMake

- Decision: one `.cmake` case file per planted defect, editing the real ledger text with `string(JSON SET/REMOVE)`.
- Rationale: measured 0.37 s for reading the 3.3 MB ledger, three `SET`s and writing it back with CMake 4.4; no
  Python is needed to build the fixtures, and the existing Python tests' defects map one to one.
- Alternatives: checked-in planted ledgers (3 MB each, stale as the ledger moves); Python fixture builders (against
  the owner's direction).

## R7 Speed of the reference

- `python -I scripts/ledger.py validate` takes 28 s cold and 1.7 s with its per-HEAD git cache warm; the
  differential test runs about 35 cases, so the reference side costs about 1 minute warm.
