# Data model: MG-4167

No stored data changes. One in-memory structure per process:

**Open-songs list** (in `src/workspace_qt/sqlite_store.cpp`, anonymous namespace)
- `std::mutex`, `std::map<QString canonicalPath, int count>`.
- Add: in `openImpl`, after the connection opened and its settings are read back, for every connection that is not an
  immutable fallback; the key is kept in `Impl::openKey`.
- Remove: in the destructor and in `closeCompacted`, once, when `openKey` is not empty; the entry goes when its count
  reaches 0.
- Ask: `bool songOpenInThisProcess(const std::string& path)`: canonical path of `path` (empty when the file does not
  exist, then false), count > 0.

State of a store: open (counted) -> closed by `closeCompacted` (not counted) -> destroyed (nothing to do); or open
(counted) -> destroyed (not counted). Immutable fallback: never counted.
