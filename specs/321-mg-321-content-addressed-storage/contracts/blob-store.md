# Contract: content-addressed blob store (namespace `mg::ws`, Qt-free)

Header: `include/midigenesis/workspace/blob_store.h`.

| Call | Success | Errors |
|---|---|---|
| `put(kind, bytes)` | `{ref{hash,kind,size}, inserted}`; identical content -> `inserted=false` | ws.blob.too_large, ws.blob.collision, ws.blob.corrupt |
| `putExpected(kind, bytes, hash)` | as put after verifying the claimed hash | ws.blob.hash_mismatch + put errors |
| `get(hash, expectedKind?)` | verified bytes | ws.blob.bad_hash, ws.blob.not_found, ws.blob.corrupt, ws.blob.kind |
| `contains(hash)` | presence in this store only | - |
| `stats()` | object count and bytes | - |
| `verifyAll()` | list of `{hash, "ws.blob.corrupt"}` | - |

Rules: hash = `contentHash(kind, bytes)` (MG-320); dedupe hits are byte- and kind-compared; reads re-hash; a hash
never grants access, approval or skips validation; a store answers only for blobs it holds; size bound 64 MiB equals
the MG-319 `blobs.size` CHECK. Implementations: `MemoryBlobStore` (core reference, thread-safe), SQLite adapter
(MG-323, same contract over the `blobs` table).
