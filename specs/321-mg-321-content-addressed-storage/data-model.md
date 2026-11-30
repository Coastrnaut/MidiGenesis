# Data Model: MG-321 Content-addressed storage

| Entity | Fields | Rules |
|---|---|---|
| BlobRef | hash, kind, size | hash = contentHash(kind, bytes); size <= 64 MiB |
| PutResult | ref, inserted | inserted = false on a verified dedupe hit |
| BlobStats | blobs, bytes | |
| BlobProblem | hash, code | code ws.blob.corrupt |
| MemoryBlobStore entry | name -> (kind, bytes) | immutable once stored (only the test hook can alter bytes) |

Persistent mapping (MG-323): `blobs(hash, kind, size, data, created_at)` of the MG-319 schema.
