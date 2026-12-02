# Data model: MG-593

All records are append-only `events` rows (subject = song workspace id, payload JSON <= 16 KiB, schema `mg.plan.llm/1`) plus content-addressed blobs (kind `brief`). No migration.

## plan.llm.request
| field | type | rule |
|---|---|---|
| schema | "mg.plan.llm/1" | |
| attempt | event id text | the first request's event id; repairs reuse it |
| turn | 1 or 2 | 2 = repair |
| requestDigest | 64 hex | SHA-256 of the canonical request (system + turns + model + maxTokens) |
| briefHash | text | hash of the plan base / saved brief it answers |
| provider, providerKind, model | text <= 64 | labels only, no URL or credential |
| mock | bool | |

## plan.llm.result
| field | type | rule |
|---|---|---|
| attempt | event id text | |
| status | proposed / refused / provider_failed / offline_fallback | |
| reasons | [{code, where, message}] | <= 20, message <= 300 bytes, no raw reply |
| mglHash, draftHash | blob hashes | proposed / offline_fallback only |
| provenance | object | source (model / offline_fallback), provider, providerKind, model, mock, attempts, repairTurns, usage {input, output, reported}, requestDigests[], replyHash, briefHash, fallbackReason |
| failure | {kind, code} | provider_failed only |

## plan.llm.adopted
| field | type | rule |
|---|---|---|
| attempt | event id text | the adopted proposal |
| plan | plan id | MG-452 plan saved by the person |
| revisionHash | text | approved revision |
| proposedHash | text | draft hash of the proposal |
| edited | bool | revisionHash differs from proposedHash (names aside) |
| session | session id | started session |
| actor | "user" | |

## State per attempt
request(turn1) -> [request(turn2)] -> result{proposed|refused|provider_failed} -> [adopted] ; offline: result{offline_fallback} -> [adopted]. A request with no result = **uncertain** (listed, never resent). Adopted at most once.
