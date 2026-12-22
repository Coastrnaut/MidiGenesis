# Contract: person-facing fault text (MG-2459)

```cpp
namespace mg::ws {
// True when `text` holds something that looks like a file-system path or a storage file name: a drive letter with
// ":\" or ":/", a text starting with "~/", a word with two or more "/" or "\" separators, a word with one separator
// and at least two characters on each side ("I/O" is not a path), or a word ending in ".sqlite", ".mgproj", ".db",
// "-wal" or "-shm". Pure; never touches the disk.
bool containsRawPath(std::string_view text);
// The text shown to the person for a failure: e.message when it is not empty and holds no path, else
// classifyStoreFailure(e).message. Never contains a path.
std::string personFaultText(const Error& e);
}
```

Callers: project header save tooltip and drafts text; autosave badge text. Messages without a path are unchanged.

Tests: `backlog.r8_186.ac01` (safe revision, retry, export, lock, writer queue), `backlog.r8_186.ac02` (recovery copy
notes, no paths in six kinds and header/badge texts), `backlog.r8_186.ac03` (termination mid-save, unresolved on reopen).
