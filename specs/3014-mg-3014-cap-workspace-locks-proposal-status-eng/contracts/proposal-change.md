# Contract: proposal change kind (MG-3014)

## Core (mg_core, Qt-free)

```text
enum class ProposalChangeKind { Notes, Sound, Both, Other, Nothing, Unknown };
std::string_view proposalChangeKindName(ProposalChangeKind);   // notes | sound | both | other | nothing | unknown
ProposalChange classifyChange(const VersionDiff& diff);        // pure
ProposalChange proposalChange(WorkspaceService&, std::string_view base, std::string_view candidate);  // never fails: read errors give Unknown
Json proposalChangeJson(const ProposalChange&);
```

## CLI output (additive)

Each proposal object of `studio proposals list` and `studio proposals show` gains:

```json
"change": {"kind": "sound", "base": "rev_...", "notes": 0,
           "sound_tracks": [{"track": 3, "fields": ["program"]}], "other": [], "song_fields": []}
```

`reason` is present only for `unknown`. All existing fields (`id`, `role`, `task`, `base_revision`, `candidate_branch`,
`candidate_hash`, `tool`, `state`, `at`, optional `reason`, `accepted_revision`, `budget_session`, `provider_attempts`) are
unchanged. Exit codes and error codes are unchanged. Nothing is written.
