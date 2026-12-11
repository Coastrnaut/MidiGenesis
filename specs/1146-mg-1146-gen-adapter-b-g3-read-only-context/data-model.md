# Data model: MG-1146

## ValidatedSnapshot (consumed from MG-1133)

| Field | Type | Rule |
|---|---|---|
| cellId | string | non-empty; the study cell (row, brief, seed, arm) id |
| windowIndex | int | 0-based window of the F16 form |
| revisionHash | string | sha256 hex of the song revision the window is written against |
| factsHash | string | sha256 hex of MG-1133's canonical serialization of the snapshot content |
| score | shared_ptr<const Composition> | immutable |
| sharedFacts | text | the canonical facts both arms receive, including the constraint section |

## ValidationRecord (consumed from MG-1133)

The values MG-1133 validated at window start: `cellId`, `windowIndex`, `revisionHash`, `factsHash`. Immutable for the
window job.

## GenContext

`{ record: ValidationRecord, snapshot: ValidatedSnapshot }`, bound by closure to every offered tool of one window job.
Check before each call (order fixed): `snapshot.cellId == record.cellId` else `gen.context_other_cell`;
`snapshot.revisionHash == record.revisionHash` else `gen.context_stale`; `sha256(canonical(snapshot)) ==
record.factsHash` else `gen.context_hidden_state`.

## CallGuard (mg_core)

| Field | Type | Rule |
|---|---|---|
| active | bool | true only inside a GEN tool call; one scope at a time (nesting refused) |
| outerTool | string | provider name of the tool being called |
| deniedFamilies | sorted set<string> | from the GuardFamilyList |
| violations | vector<GuardViolation> | appended by entry points; read by the wrapper after the handler returns |

States: `inactive -> active (scope opened by wrapper) -> inactive (scope closed)`; violations are cleared when a new
scope opens.

## GuardViolation

| Field | Type | Rule |
|---|---|---|
| code | enum | `gen.not_read_only` or `gen.metric_leak` |
| entry | string | inner handler or entry point name (for example `song.commit`, `ws.service.commit`, `smf.save`) |
| family | string | metric family for `gen.metric_leak`, else empty |

## GuardFamilyList

File `{"version":1,"families":["..."]}`; families sorted, unique, each equal to some `MetricSpec::family`. Pinned by
path and sha256 in the run settings; loaded once at route start.

## GenToolDeclaration (per offered tool; extends MG-1145's census row)

| Field | Type | Rule |
|---|---|---|
| snapshotRead | enum | `validated_snapshot` or `stateless`; anything else (`workspace_session`, `base`) is not offerable |
| metricFamilies | sorted list<string> | families the handler may call; must be empty for an offerable tool |
| constraints | list<{id, text}> | ids `[a-z0-9_.]+`, unique per tool; each must match the shared facts byte for byte |
| sideEffect | SideEffect | must be `ReadOnly` for an offerable tool |

## Refusal (tool result text)

`<code>: <message>`, where message names the tool and, as applicable, the inner handler, the family or the expected
versus presented value (cell id or hash prefix). It is returned as an error tool outcome and counts as a tool call.
