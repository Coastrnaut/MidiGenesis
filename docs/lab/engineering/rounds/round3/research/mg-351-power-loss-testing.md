# MG-351 Power-loss testing: research notes

Round 3 research note (one file per feature). New sources S708 and S709 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetches). Claims are paraphrased. Nothing
was downloaded or committed. Existing sources reused: S360/S361 (WAL, synchronous FULL), S368 (how to corrupt: drives
that acknowledge unsynced writes), S708 here.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S708 | Microsoft "TerminateProcess function" | Remarks | Unconditionally ends a process; DLL state may be inconsistent; pending I/O is cancelled or completed; self-termination does not return. | Terminating from inside the statement hook reproduces a crash at each exact transaction boundary with no clean-up code. | Random-time kills only; debugger breakpoints. | `test_workspace_powerloss` |
| S709 | Microsoft "FlushFileBuffers function" | Remarks | Writes buffered file data to the device; disk caching interacts with flushing; critical data needs write-through I/O. | Power-loss durability depends on flushes reaching persistent media, which process tests cannot observe; hardware evidence must be separate. | Claiming power-loss safety from kill tests (rejected). | none (scope statement) |

## What is tested (process level only)

- A helper process saves versions through the workspace service and acknowledges each save after the commit returned.
  It terminates itself before and after every statement of its third save's write transaction; the file is reopened
  and checked: every acknowledged version present with the same content, the in-flight version present only when the
  commit statement had run (and then complete), integrity clean, the next save works.
- Ten cycles of killing the helper from outside right after READY or an acknowledgement on one file.
- In-process simulated write failure at every statement of one commit: nothing partial, previous head kept, retry works.

## Hardware power cut: NOT performed, NOT claimed

Optional owner procedure (separate real validation): on a spare machine with the drive's write caching as shipped, run
`workspace_powerloss_child <file> 100000` on a local SSD, cut mains power while it prints ACK lines (record the last ACK
on a second machine through a serial or network console), power on, run the reopen checks of the test against the
file, repeat at least ten times, and report the drive model, its cache setting and every result.

## Limits

Process termination leaves the operating system's file cache intact; it does not model drive caches or power loss. A
termination inside the store's open (pragma setup) is not targeted; kills right after READY cover the opened state.
