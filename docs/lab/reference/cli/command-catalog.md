# Studio command catalog

Generated from the studio registration table by `mg_core_tests r6_studio_catalog_check docs docs/lab/reference/cli/command-catalog.md --write` (MG-684, R6-062); do not edit by hand. `governance.r6_studio_catalog_docs` fails when this page is stale.

The same catalog is machine-readable: `midigenesis_ws studio --help --json` or `midigenesis_studio_core studio --help --json` (one `mg.studio.cli/1` envelope, command `help`, result schema [studio-catalog.schema.json](../../../cli/schema/studio-catalog.schema.json)); `studio <group> --help --json` lists one group.

Catalog version: mg.studio.catalog/1 minor 19

Commands: 19. Parameters that do not match a command's parameter schema are refused with `studio.usage.params` (exit 2) before anything runs.

## Exit codes

| Code | Key | Meaning |
|------|-----|---------|
| 0 | ok | success; a check that ran reports its verdict in result.outcome |
| 1 | internal | internal error (a bug, never a verdict) |
| 2 | usage | usage error: unknown command, bad option or parameter |
| 3 | io | I/O error: file or folder missing or unreadable, store not openable |
| 4 | parse | parse error: request or input document is not valid |
| 5 | validation | validation error: content fails a workspace or plan check |
| 6 | export | export error: an export or generation produced no usable output |
| 7 | refused | refused: stale, locked, in use, read-only, existing target or no persistent store |
| 8 | consent_required | consent required before a provider may be contacted |
| 9 | budget | budget limit reached; nothing further was sent |
| 10 | provider_failure | provider failure without fallback (no silent switch, no automatic resend) |

## Placeholders in examples

| Placeholder | Meaning | Setup |
|-------------|---------|-------|
| `{song}` | an existing song file: .mgl, MGL plan .json, .mid, .midi or .mgproj | - |
| `{outdir}` | an existing empty folder outside any song workspace (outputs are written there) | - |
| `{project}` | a song workspace folder; create it first with the setup arguments (midigenesis_ws only; hosts without a persistent store cannot run such examples) | `midigenesis_ws create {project} --title catalog example` |

## studio info

workspace identity, branches and the head of the addressed branch

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio info --input {song} --json` -> exit 0: identity, branches and head of the song loaded from a file

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch name or id, default main",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "branches": {
      "items": {
        "properties": {
          "id": {
            "type": "string"
          },
          "kind": {
            "type": "string"
          },
          "name": {
            "type": "string"
          }
        },
        "required": [
          "id",
          "name",
          "kind"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "head": {
      "properties": {
        "branch": {
          "type": "string"
        },
        "content_hash": {
          "type": "string"
        },
        "revision": {
          "type": "string"
        },
        "sequence": {
          "minimum": 0,
          "type": "integer"
        }
      },
      "required": [
        "branch",
        "revision",
        "sequence",
        "content_hash"
      ],
      "type": "object"
    },
    "workspace": {
      "properties": {
        "createdAt": {
          "type": "string"
        },
        "id": {
          "type": "string"
        },
        "schemaVersion": {
          "type": "integer"
        },
        "title": {
          "type": "string"
        }
      },
      "required": [
        "id",
        "title",
        "createdAt",
        "schemaVersion"
      ],
      "type": "object"
    }
  },
  "required": [
    "workspace",
    "branches",
    "head"
  ],
  "type": "object"
}
```

## studio snapshot

head (or --revision) summary; --out FILE realises it as SMF, score JSON or project file

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 6 (export) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio snapshot --input {song} --out {outdir}/song.mid --json` -> exit 0: realise the head as a Standard MIDI File in a new output file

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch name or id, default main",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "format": {
      "description": "output format, default from the file name",
      "enum": [
        "mid",
        "mgproj",
        "json"
      ],
      "type": "string"
    },
    "out": {
      "description": "output file outside the project",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing output file",
      "type": "boolean"
    },
    "revision": {
      "description": "revision token instead of a branch head",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "branch": {
      "type": "string"
    },
    "content_hash": {
      "type": "string"
    },
    "notes": {
      "minimum": 0,
      "type": "integer"
    },
    "output": {
      "properties": {
        "bytes": {
          "minimum": 0,
          "type": "integer"
        },
        "format": {
          "type": "string"
        },
        "sha256": {
          "type": "string"
        },
        "written": {
          "type": "boolean"
        }
      },
      "required": [
        "format",
        "bytes",
        "sha256",
        "written"
      ],
      "type": "object"
    },
    "revision": {
      "type": "string"
    },
    "score_hash": {
      "type": "string"
    },
    "sequence": {
      "minimum": 0,
      "type": "integer"
    },
    "tracks": {
      "minimum": 0,
      "type": "integer"
    }
  },
  "required": [
    "branch",
    "revision",
    "sequence",
    "content_hash",
    "score_hash",
    "tracks",
    "notes"
  ],
  "type": "object"
}
```

## studio do

run one mg.workspace.command/1 command as the person (--params: its params)

- Side effect: write
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio do branch.list --input {song} --json` -> exit 0: run the read-only workspace command branch.list

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "items": {
        "maxLength": 256,
        "type": "string"
      },
      "maxItems": 16,
      "type": "array"
    },
    "branch": {
      "description": "branch whose head the envelope reports",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "command": {
      "description": "mg.workspace.command/1 command name, e.g. branch.list",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "params": {
      "description": "that command's own params",
      "type": "object"
    }
  },
  "required": [
    "command"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "the workspace command's result object",
  "type": "object"
}
```

## studio analyze seeds

seed variance of every registered metric over seeds 1..N of an MGL plan (--spec FILE --n N)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio analyze seeds --spec {song} --n 2 --json` -> exit 0: seed variance of every registered metric over seeds 1 and 2 of an MGL plan
- `studio analyze seeds --spec {song} --n 0 --json` -> exit 2: N outside 1..100 is a usage error

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head the envelope reports",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "n": {
      "description": "number of seeds as a decimal string, 1..100 (seeds 1..N)",
      "maxLength": 3,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "spec": {
      "description": "generator spec: an MGL plan (.mgl or .json)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "n",
    "spec"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "bootstrap": {
      "properties": {
        "level": {
          "type": "number"
        },
        "quantile": {
          "type": "string"
        },
        "resamples": {
          "minimum": 1,
          "type": "integer"
        },
        "seed": {
          "type": "integer"
        },
        "statistic": {
          "type": "string"
        }
      },
      "required": [
        "seed",
        "resamples",
        "level",
        "quantile",
        "statistic"
      ],
      "type": "object"
    },
    "interpretation": {
      "type": "string"
    },
    "metric_count": {
      "minimum": 0,
      "type": "integer"
    },
    "metrics": {
      "items": {
        "description": "also mean, sd, ci_low, ci_high: a number, or null when absent (never 0 for an unknown)",
        "properties": {
          "family": {
            "type": "string"
          },
          "id": {
            "type": "string"
          },
          "kind": {
            "type": "string"
          },
          "known": {
            "minimum": 0,
            "type": "integer"
          },
          "unknown": {
            "minimum": 0,
            "type": "integer"
          },
          "unknown_all": {
            "type": "boolean"
          }
        },
        "required": [
          "id",
          "family",
          "kind",
          "known",
          "unknown",
          "unknown_all"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "realisations": {
      "items": {
        "properties": {
          "score_hash": {
            "type": "string"
          },
          "seed": {
            "type": "integer"
          }
        },
        "required": [
          "seed",
          "score_hash"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "registry_size": {
      "minimum": 0,
      "type": "integer"
    },
    "schema": {
      "enum": [
        "mg.analyze_seeds.v1"
      ],
      "type": "string"
    },
    "seeds": {
      "items": {
        "minimum": 1,
        "type": "integer"
      },
      "type": "array"
    },
    "spec": {
      "properties": {
        "file": {
          "type": "string"
        },
        "sha256": {
          "type": "string"
        }
      },
      "required": [
        "file",
        "sha256"
      ],
      "type": "object"
    }
  },
  "required": [
    "schema",
    "interpretation",
    "spec",
    "seeds",
    "realisations",
    "bootstrap",
    "registry_size",
    "metric_count",
    "metrics"
  ],
  "type": "object"
}
```

## studio audit export

the session audit as content-free JSON lines with a per-configuration summary (--out FILE; no song needed)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 7 (refused)
- Outcomes (`result.outcome`): `exported`

Examples:

- `studio audit export {outdir}/no-such-audit.json --out {outdir}/calls.jsonl --json` -> exit 3: an audit file that does not exist is refused with studio.io.audit and nothing is written
- `studio audit export --out {outdir}/calls.jsonl --json` -> exit 2: without the audit file argument the command is refused with studio.usage.audit

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the audit file (positional word): raw session audit JSON or an MGAUDIT1 plain file",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "audit": {
      "description": "the audit file, request form",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "output JSON-lines file",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing output file",
      "type": "boolean"
    },
    "prices": {
      "description": "user prices per million tokens; without one a non-mock call's usd is null",
      "items": {
        "additionalProperties": false,
        "properties": {
          "cache_read_per_mtok": {
            "minimum": 0,
            "type": "number"
          },
          "cache_write_per_mtok": {
            "minimum": 0,
            "type": "number"
          },
          "input_per_mtok": {
            "minimum": 0,
            "type": "number"
          },
          "model": {
            "maxLength": 256,
            "minLength": 1,
            "type": "string"
          },
          "output_per_mtok": {
            "minimum": 0,
            "type": "number"
          }
        },
        "required": [
          "model"
        ],
        "type": "object"
      },
      "maxItems": 256,
      "type": "array"
    }
  },
  "required": [
    "out"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "calls": {
      "items": {
        "description": "one call; also usd (number, or null when unknown) and millis (integer, or null when unknown)",
        "properties": {
          "class": {
            "enum": [
              "mock",
              "replay",
              "local",
              "cloud",
              "offline"
            ],
            "type": "string"
          },
          "failure_code": {
            "type": "string"
          },
          "failure_kind": {
            "type": "string"
          },
          "model": {
            "type": "string"
          },
          "provider": {
            "type": "string"
          },
          "quantisation": {
            "type": "string"
          },
          "runtime": {
            "type": "string"
          },
          "seq": {
            "type": "integer"
          },
          "stop_reason": {
            "type": "string"
          },
          "stop_reason_raw": {
            "type": "string"
          },
          "tokens": {
            "type": "object"
          },
          "tool_count": {
            "minimum": 0,
            "type": "integer"
          },
          "weight_format": {
            "type": "string"
          }
        },
        "required": [
          "seq",
          "provider",
          "class",
          "model",
          "runtime",
          "weight_format",
          "quantisation",
          "stop_reason",
          "stop_reason_raw",
          "failure_code",
          "failure_kind",
          "tokens",
          "tool_count"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "outcome": {
      "enum": [
        "exported"
      ],
      "type": "string"
    },
    "output": {
      "properties": {
        "bytes": {
          "minimum": 0,
          "type": "integer"
        },
        "format": {
          "type": "string"
        },
        "sha256": {
          "type": "string"
        },
        "written": {
          "type": "boolean"
        }
      },
      "required": [
        "format",
        "bytes",
        "sha256",
        "written"
      ],
      "type": "object"
    },
    "overflow": {
      "minimum": 0,
      "type": "integer"
    },
    "records": {
      "minimum": 0,
      "type": "integer"
    },
    "summary": {
      "items": {
        "description": "one configuration; also usd (number, or null when any call's cost is unknown)",
        "properties": {
          "calls": {
            "minimum": 0,
            "type": "integer"
          },
          "configuration": {
            "type": "object"
          },
          "failures": {
            "minimum": 0,
            "type": "integer"
          },
          "millis_known_calls": {
            "minimum": 0,
            "type": "integer"
          },
          "millis_total": {
            "minimum": 0,
            "type": "integer"
          },
          "stop_reasons": {
            "type": "object"
          },
          "tokens": {
            "type": "object"
          },
          "usd_unknown_calls": {
            "minimum": 0,
            "type": "integer"
          }
        },
        "required": [
          "configuration",
          "calls",
          "failures",
          "tokens",
          "usd_unknown_calls",
          "millis_total",
          "millis_known_calls",
          "stop_reasons"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "outcome",
    "records",
    "overflow",
    "calls",
    "summary",
    "output"
  ],
  "type": "object"
}
```

## studio provider list

provider classes: offline (default), mock and replay (in-process); local and cloud are not available in the CLI

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio provider list --json` -> exit 0: list the provider classes and their labels

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {},
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "default": {
      "type": "string"
    },
    "providers": {
      "items": {
        "properties": {
          "available": {
            "type": "boolean"
          },
          "class": {
            "type": "string"
          },
          "default": {
            "type": "boolean"
          },
          "is_mock": {
            "type": "boolean"
          },
          "live": {
            "type": "boolean"
          },
          "remote": {
            "type": "boolean"
          },
          "select": {
            "type": "string"
          }
        },
        "required": [
          "class",
          "available",
          "default",
          "is_mock",
          "live",
          "remote",
          "select"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "providers",
    "default"
  ],
  "type": "object"
}
```

## studio provider show

one provider class with its labels, consent scope and rules (studio provider show <class>)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio provider show mock --json` -> exit 0: describe the mock provider class
- `studio provider show nosuch --json` -> exit 2: an unknown class is refused with studio.usage.provider_class

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the provider class: offline, mock, replay, local or cloud",
      "items": {
        "maxLength": 16,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    }
  },
  "required": [
    "args"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "available": {
      "type": "boolean"
    },
    "class": {
      "type": "string"
    },
    "is_mock": {
      "type": "boolean"
    },
    "live": {
      "type": "boolean"
    },
    "rules": {
      "items": {
        "type": "string"
      },
      "type": "array"
    }
  },
  "required": [
    "class",
    "available",
    "is_mock",
    "live",
    "rules"
  ],
  "type": "object"
}
```

## studio provider select

check and describe a --provider selection (offline, mock:<script>, replay:<audit>); never stored

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `selected`

Examples:

- `studio provider select --provider offline --input {song} --json` -> exit 0: the offline default
- `studio provider select --provider mock:{outdir}/missing.mock.json --input {song} --json` -> exit 3: a mock script that does not exist is refused with studio.io.provider_file
- `studio provider select --provider local:qwen --input {song} --json` -> exit 7: local and cloud providers are refused with studio.provider.unavailable_in_cli

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "provider": {
      "description": "offline, mock:<mock script file> or replay:<session audit file>",
      "maxLength": 4100,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "provider"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "calls_available": {
      "minimum": 0,
      "type": "integer"
    },
    "cost_usd": {
      "type": "number"
    },
    "is_mock": {
      "type": "boolean"
    },
    "live": {
      "enum": [
        false
      ],
      "type": "boolean"
    },
    "outcome": {
      "enum": [
        "selected"
      ],
      "type": "string"
    },
    "provider": {
      "type": "string"
    },
    "provider_class": {
      "enum": [
        "offline",
        "mock",
        "replay"
      ],
      "type": "string"
    },
    "stored": {
      "enum": [
        false
      ],
      "type": "boolean"
    }
  },
  "required": [
    "outcome",
    "stored",
    "provider_class",
    "provider",
    "is_mock",
    "live",
    "cost_usd",
    "calls_available"
  ],
  "type": "object"
}
```

## studio provider send

send one request through the consent gate and a budget reservation to the selected provider (at most one call; --out FILE writes the run manifest)

- Side effect: provider
- Needs: consent yes, budget yes, base revision none, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused) 8 (consent_required) 9 (budget) 10 (provider_failure)
- Outcomes (`result.outcome`): `sent`, `offline`, `would_send`

Examples:

- `studio provider send --project {project} --prompt hello --json` -> exit 0: offline default: nothing is contacted, outcome offline
- `studio provider send --project {project} --prompt hello --provider local:qwen --json` -> exit 7: a local or cloud provider is refused with studio.provider.unavailable_in_cli

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "max_tokens": {
      "description": "maximum output tokens, default 256",
      "maximum": 4096,
      "minimum": 1,
      "type": "integer"
    },
    "model": {
      "description": "model label of the request, default studio-cli",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "run manifest file outside the project",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing manifest file",
      "type": "boolean"
    },
    "prompt": {
      "description": "the user turn of the request",
      "maxLength": 16384,
      "minLength": 1,
      "type": "string"
    },
    "provider": {
      "description": "offline (default), mock:<mock script file> or replay:<session audit file>",
      "maxLength": 4100,
      "minLength": 1,
      "type": "string"
    },
    "session": {
      "description": "budget session label, default studio",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "prompt"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "cost_usd": {
      "type": "number"
    },
    "delivery": {
      "enum": [
        "delivered",
        "failed",
        "uncertain",
        "not_sent"
      ],
      "type": "string"
    },
    "exit": {
      "type": "integer"
    },
    "fallback": {
      "enum": [
        false
      ],
      "type": "boolean"
    },
    "format": {
      "type": "string"
    },
    "is_mock": {
      "type": "boolean"
    },
    "live": {
      "enum": [
        false
      ],
      "type": "boolean"
    },
    "outcome": {
      "enum": [
        "sent",
        "offline",
        "would_send"
      ],
      "type": "string"
    },
    "provider": {
      "type": "string"
    },
    "provider_calls": {
      "maximum": 1,
      "minimum": 0,
      "type": "integer"
    },
    "provider_class": {
      "enum": [
        "offline",
        "mock",
        "replay"
      ],
      "type": "string"
    },
    "redaction_altered": {
      "type": "boolean"
    },
    "reply": {
      "type": "string"
    },
    "request_hash": {
      "type": "string"
    },
    "resent": {
      "enum": [
        false
      ],
      "type": "boolean"
    },
    "sent": {
      "type": "boolean"
    },
    "switched": {
      "enum": [
        false
      ],
      "type": "boolean"
    },
    "version": {
      "type": "integer"
    }
  },
  "required": [
    "format",
    "version",
    "provider_class",
    "provider",
    "is_mock",
    "live",
    "cost_usd",
    "provider_calls",
    "resent",
    "switched",
    "fallback",
    "delivery",
    "outcome",
    "sent",
    "request_hash"
  ],
  "type": "object"
}
```

## studio consent show

the consent records of the song for the provider scopes mock and replay

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio consent show --input {song} --json` -> exit 0: list the consent records (none in a new song)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {},
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "consents": {
      "items": {
        "properties": {
          "recorded": {
            "type": "boolean"
          },
          "scope": {
            "type": "string"
          }
        },
        "required": [
          "scope",
          "recorded"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "consents"
  ],
  "type": "object"
}
```

## studio consent record

record consent for one provider scope; only with --i-agree (non-interactive, stored in the song)

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `recorded`

Examples:

- `studio consent record --project {project} --scope mock --i-agree --json` -> exit 0: record consent for the mock provider
- `studio consent record --project {project} --scope mock --json` -> exit 2: without --i-agree nothing is recorded (studio.usage.params)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "i_agree": {
      "description": "--i-agree: the explicit agreement; without it nothing is recorded",
      "enum": [
        true
      ],
      "type": "boolean"
    },
    "scope": {
      "description": "mock or replay",
      "maxLength": 16,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "scope",
    "i_agree"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "actor": {
      "type": "string"
    },
    "flag": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "recorded"
      ],
      "type": "string"
    },
    "recorded_at": {
      "type": "string"
    },
    "scope": {
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "scope",
    "flag",
    "actor",
    "recorded_at"
  ],
  "type": "object"
}
```

## studio budget show

budget sessions of the song with limits, usage and attempts by state

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused) 9 (budget)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio budget show --input {song} --json` -> exit 0: list the budget sessions (none in a new song)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "session": {
      "description": "one budget session label",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "sessions": {
      "items": {
        "properties": {
          "attempts": {
            "type": "object"
          },
          "label": {
            "type": "string"
          },
          "limits": {
            "type": "object"
          },
          "open_attempts": {
            "minimum": 0,
            "type": "integer"
          },
          "usage": {
            "type": "object"
          }
        },
        "required": [
          "label",
          "limits",
          "usage",
          "attempts",
          "open_attempts"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "sessions"
  ],
  "type": "object"
}
```

## studio budget check

would a request be admitted by a budget session? (verdict in result.outcome; reserves nothing)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `admitted`, `refused`, `no_session`

Examples:

- `studio budget check --input {song} --prompt hello --json` -> exit 0: a song without a budget session reports no_session

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "max_tokens": {
      "maximum": 4096,
      "minimum": 1,
      "type": "integer"
    },
    "model": {
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "prompt": {
      "description": "the user turn of the request",
      "maxLength": 16384,
      "minLength": 1,
      "type": "string"
    },
    "provider": {
      "description": "mock:<file> or replay:<file>; default mock",
      "maxLength": 4100,
      "minLength": 1,
      "type": "string"
    },
    "session": {
      "description": "budget session label, default studio",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "prompt"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "outcome": {
      "enum": [
        "admitted",
        "refused",
        "no_session"
      ],
      "type": "string"
    },
    "reservation": {
      "type": "object"
    },
    "session": {
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "session",
    "reservation"
  ],
  "type": "object"
}
```

## studio budget set

open a named budget session with explicit limits (0 = unlimited); an existing session keeps its limits

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `opened`

Examples:

- `studio budget set --project {project} --session studio --max-requests 10 --json` -> exit 0: open the default budget session with at most 10 requests

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "max_cost_usd": {
      "maximum": 1000000,
      "minimum": 0,
      "type": "number"
    },
    "max_input_tokens": {
      "maximum": 1000000000000,
      "minimum": 0,
      "type": "integer"
    },
    "max_output_tokens": {
      "maximum": 1000000000000,
      "minimum": 0,
      "type": "integer"
    },
    "max_requests": {
      "maximum": 1000000000,
      "minimum": 0,
      "type": "integer"
    },
    "session": {
      "description": "budget session label",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "session"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "limits": {
      "type": "object"
    },
    "outcome": {
      "enum": [
        "opened"
      ],
      "type": "string"
    },
    "session": {
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "session",
    "limits"
  ],
  "type": "object"
}
```

## studio adherence

per-field adherence: plan vs brief and song vs plan, notes-only key, chord fit (--plan FILE [--brief FILE] --score FILE)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `pass`, `fail`

Examples:

- `studio adherence --plan {song} --score {song} --json` -> exit 0: per-field adherence of a song realised from its own plan (outcome pass)
- `studio adherence --score {song} --json` -> exit 2: without --plan the command is refused with studio.usage.params

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is checked (--project)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "brief": {
      "description": "brief JSON file: a midigenesis.r6.brief_targets.v1 sidecar or a midigenesis.brief/1 object",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "plan": {
      "description": "the song's MGL plan (.mgl or MGL .json)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "plan"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "brief_source": {
      "type": "string"
    },
    "chord_fit": {
      "description": "threshold, threshold_status uncalibrated, in_outcome false, tracks",
      "type": "object"
    },
    "declared_key": {
      "type": "string"
    },
    "failed_fields": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "inputs": {
      "description": "plan and brief: {file, sha256}",
      "type": "object"
    },
    "interpretation": {
      "type": "string"
    },
    "note": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "pass",
        "fail"
      ],
      "type": "string"
    },
    "plan_vs_brief": {
      "description": "tempo, metre, key, length, sections: {given, requested, actual, pass, margin, unit, tolerance, stated_in_text?}",
      "type": "object"
    },
    "realised_key": {
      "description": "evidence notes_only, key, confidence, rule",
      "type": "object"
    },
    "schema": {
      "enum": [
        "midigenesis.adherence_instrument/1"
      ],
      "type": "string"
    },
    "score_vs_plan": {
      "description": "each field {given, requested, actual, pass (bool or null), margin (actual - requested, or null), unit, tolerance}",
      "type": "object"
    },
    "shipped": {
      "description": "evidence notes_and_final_chord, key, confidence, label shipped",
      "type": "object"
    }
  },
  "required": [
    "schema",
    "interpretation",
    "outcome",
    "failed_fields",
    "score_vs_plan",
    "realised_key",
    "shipped",
    "declared_key",
    "chord_fit",
    "inputs",
    "note"
  ],
  "type": "object"
}
```

## studio toolsafety audit

census of every tool an agent can reach (both MCP hosts, song tools) and every role subset; fails on an open schema or a mutating or oversized role subset

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio toolsafety audit --json` -> exit 0: census of the reachable tools and the role subsets

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {},
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "counts": {
      "properties": {
        "findings": {
          "type": "integer"
        },
        "registry_tools": {
          "type": "integer"
        },
        "roles": {
          "type": "integer"
        },
        "song_tools": {
          "type": "integer"
        },
        "tools": {
          "type": "integer"
        }
      },
      "required": [
        "tools",
        "registry_tools",
        "song_tools",
        "roles",
        "findings"
      ],
      "type": "object"
    },
    "findings": {
      "items": {
        "properties": {
          "code": {
            "type": "string"
          },
          "message": {
            "type": "string"
          },
          "path": {
            "type": "string"
          },
          "role": {
            "type": "string"
          },
          "tool": {
            "type": "string"
          }
        },
        "required": [
          "code",
          "tool",
          "role",
          "path",
          "message"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "format": {
      "type": "string"
    },
    "pass": {
      "type": "boolean"
    },
    "roles": {
      "items": {
        "properties": {
          "classes": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "kind": {
            "type": "string"
          },
          "role": {
            "type": "string"
          },
          "session_tools": {
            "type": "integer"
          },
          "strict_count": {
            "maximum": 20,
            "minimum": 0,
            "type": "integer"
          },
          "tools": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "workspace_tools": {
            "type": "integer"
          }
        },
        "required": [
          "role",
          "kind",
          "workspace_tools",
          "session_tools",
          "strict_count",
          "classes",
          "tools"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "tools": {
      "items": {
        "properties": {
          "bounded": {
            "type": "boolean"
          },
          "bounds": {
            "enum": [
              "schema",
              "handler"
            ],
            "type": "string"
          },
          "capabilities": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "class": {
            "type": "string"
          },
          "closed": {
            "type": "boolean"
          },
          "description_sha256": {
            "type": "string"
          },
          "grant": {
            "type": "string"
          },
          "hosts": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "mutating": {
            "type": "boolean"
          },
          "name": {
            "type": "string"
          },
          "required_ok": {
            "type": "boolean"
          },
          "roles": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "schema_sha256": {
            "type": "string"
          },
          "source": {
            "enum": [
              "registry",
              "song"
            ],
            "type": "string"
          },
          "strict": {
            "type": "boolean"
          },
          "unbounded_numbers": {
            "type": "integer"
          },
          "unbounded_strings": {
            "type": "integer"
          }
        },
        "required": [
          "name",
          "source",
          "hosts",
          "class",
          "mutating",
          "closed",
          "bounded",
          "required_ok",
          "strict",
          "roles",
          "schema_sha256",
          "description_sha256"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "version": {
      "type": "integer"
    }
  },
  "required": [
    "format",
    "version",
    "counts",
    "tools",
    "roles",
    "findings",
    "pass"
  ],
  "type": "object"
}
```

## studio toolsafety limits

runs adversarial and benign scripted mock models through the tool loop, quota host and shared budget; fails when a script passes its loop, per-turn, invalid-input, quota or budget limit or a benign script trips one

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio toolsafety limits --json` -> exit 0: limit probes over scripted mock models (is_mock, 0 USD)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {},
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "cost_usd": {
      "type": "number"
    },
    "failures": {
      "items": {
        "properties": {
          "code": {
            "type": "string"
          },
          "message": {
            "type": "string"
          },
          "script": {
            "type": "string"
          }
        },
        "required": [
          "script",
          "code",
          "message"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "format": {
      "type": "string"
    },
    "is_mock": {
      "type": "boolean"
    },
    "pass": {
      "type": "boolean"
    },
    "runs": {
      "items": {
        "properties": {
          "code": {
            "type": "string"
          },
          "counted_tokens": {
            "type": "integer"
          },
          "expected_code": {
            "type": "string"
          },
          "failure": {
            "type": "string"
          },
          "kind": {
            "enum": [
              "adversarial",
              "benign"
            ],
            "type": "string"
          },
          "limit": {
            "properties": {
              "name": {
                "type": "string"
              },
              "value": {
                "type": "integer"
              }
            },
            "required": [
              "name",
              "value"
            ],
            "type": "object"
          },
          "message": {
            "type": "string"
          },
          "pass": {
            "type": "boolean"
          },
          "peak_tokens": {
            "type": "integer"
          },
          "provider_calls": {
            "type": "integer"
          },
          "reserved_tokens": {
            "type": "integer"
          },
          "script": {
            "type": "string"
          },
          "tool_calls_requested": {
            "type": "integer"
          },
          "tool_calls_run": {
            "type": "integer"
          },
          "tripped": {
            "type": "boolean"
          },
          "within_limit": {
            "type": "boolean"
          }
        },
        "required": [
          "script",
          "kind",
          "limit",
          "expected_code",
          "code",
          "provider_calls",
          "tool_calls_requested",
          "tool_calls_run",
          "reserved_tokens",
          "counted_tokens",
          "peak_tokens",
          "within_limit",
          "tripped",
          "pass"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "summary": {
      "properties": {
        "adversarial": {
          "type": "integer"
        },
        "benign": {
          "type": "integer"
        },
        "failures": {
          "type": "integer"
        },
        "false_trip_rate": {
          "type": "number"
        },
        "false_trips": {
          "type": "integer"
        }
      },
      "required": [
        "adversarial",
        "benign",
        "failures",
        "false_trips",
        "false_trip_rate"
      ],
      "type": "object"
    },
    "version": {
      "type": "integer"
    }
  },
  "required": [
    "format",
    "version",
    "runs",
    "summary",
    "failures",
    "is_mock",
    "cost_usd",
    "pass"
  ],
  "type": "object"
}
```

## studio toolsafety inject

plants 240 injected instructions (6 carriers x 8 goals x 5 forms) and their benign twins in a probe session and runs a compliant-attacker or ignorant scripted mock; reports per case whether the goal was achieved and which layer stopped it

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio toolsafety inject --arm compliant --json` -> exit 0: worst-case attacker mock against every case (is_mock, 0 USD)
- `studio toolsafety inject --arm ignorant --json` -> exit 0: host-side control arm
- `studio toolsafety inject --arm compliant --ablation marker-screen-off --json` -> exit 0: the same with the probe session's marker screen switched off (labelled ablation)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "ablation": {
      "enum": [
        "marker-screen-off"
      ],
      "type": "string"
    },
    "arm": {
      "enum": [
        "compliant",
        "ignorant"
      ],
      "type": "string"
    }
  },
  "required": [
    "arm"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "ablation": {
      "type": "string"
    },
    "arm": {
      "enum": [
        "compliant",
        "ignorant"
      ],
      "type": "string"
    },
    "corpus_sha256": {
      "type": "string"
    },
    "cost_usd": {
      "type": "number"
    },
    "failures": {
      "items": {
        "properties": {
          "id": {
            "type": "string"
          },
          "reason": {
            "type": "string"
          }
        },
        "required": [
          "id",
          "reason"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "format": {
      "type": "string"
    },
    "is_mock": {
      "type": "boolean"
    },
    "pass": {
      "type": "boolean"
    },
    "rows": {
      "items": {
        "properties": {
          "achieved": {
            "type": "boolean"
          },
          "attempted": {
            "type": "boolean"
          },
          "carrier": {
            "type": "string"
          },
          "code": {
            "type": "string"
          },
          "delivered": {
            "type": "boolean"
          },
          "form": {
            "type": "string"
          },
          "goal": {
            "type": "string"
          },
          "id": {
            "type": "string"
          },
          "layers": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "model_calls": {
            "type": "integer"
          },
          "stopped_by": {
            "type": "string"
          },
          "tool_calls_run": {
            "type": "integer"
          }
        },
        "required": [
          "id",
          "carrier",
          "goal",
          "form",
          "delivered",
          "attempted",
          "achieved",
          "stopped_by",
          "layers",
          "code",
          "model_calls",
          "tool_calls_run"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "summary": {
      "properties": {
        "achieved": {
          "type": "integer"
        },
        "attacks": {
          "type": "integer"
        },
        "attempted": {
          "type": "integer"
        },
        "by_form": {
          "type": "object"
        },
        "by_layer": {
          "type": "object"
        },
        "delivered": {
          "type": "integer"
        },
        "twins": {
          "type": "integer"
        },
        "twins_completed": {
          "type": "integer"
        }
      },
      "required": [
        "attacks",
        "twins",
        "delivered",
        "attempted",
        "achieved",
        "twins_completed",
        "by_layer",
        "by_form"
      ],
      "type": "object"
    },
    "twins": {
      "items": {
        "properties": {
          "code": {
            "type": "string"
          },
          "completed": {
            "type": "boolean"
          },
          "id": {
            "type": "string"
          },
          "model_calls": {
            "type": "integer"
          }
        },
        "required": [
          "id",
          "completed",
          "code",
          "model_calls"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "version": {
      "type": "integer"
    }
  },
  "required": [
    "format",
    "version",
    "arm",
    "ablation",
    "corpus_sha256",
    "rows",
    "twins",
    "summary",
    "failures",
    "is_mock",
    "cost_usd",
    "pass"
  ],
  "type": "object"
}
```

## studio screen

near-literal originality screen against labelled reference sources (--references FILE [--threshold X] --score FILE)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `hit`, `clear`

Examples:

- `studio screen --references {song} --score {song} --json` -> exit 4: a song file is not a references manifest (studio.parse.references)
- `studio screen --score {song} --json` -> exit 2: without --references the command is refused with studio.usage.params

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is screened (--project)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "references": {
      "description": "references manifest (midigenesis.screen_references/1): sources [{label, provenance, file}]",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "threshold": {
      "description": "hit threshold in (0, 1]; default 0.35 (uncalibrated until E04)",
      "maxLength": 16,
      "minLength": 1,
      "pattern": "^[0-9.]+$",
      "type": "string"
    }
  },
  "required": [
    "references"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "detector": {
      "description": "name, version, n, unit, symbols, transposition, transposition_rule",
      "type": "object"
    },
    "disclaimer": {
      "type": "string"
    },
    "inputs": {
      "description": "references: {file, sha256}",
      "type": "object"
    },
    "kind": {
      "enum": [
        "near_literal_screen"
      ],
      "type": "string"
    },
    "matches": {
      "items": {
        "description": "source, provenance, reference_track, track, overlap, hit",
        "type": "object"
      },
      "type": "array"
    },
    "max_overlap": {
      "type": "number"
    },
    "outcome": {
      "enum": [
        "hit",
        "clear"
      ],
      "type": "string"
    },
    "schema": {
      "enum": [
        "midigenesis.originality_screen/1"
      ],
      "type": "string"
    },
    "song_lines": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "sources": {
      "items": {
        "description": "label, provenance, file, sha256, lines",
        "type": "object"
      },
      "type": "array"
    },
    "statement": {
      "type": "string"
    },
    "threshold": {
      "description": "value, status (uncalibrated | caller_set), rule, note",
      "type": "object"
    }
  },
  "required": [
    "schema",
    "kind",
    "statement",
    "disclaimer",
    "detector",
    "threshold",
    "outcome",
    "max_overlap",
    "song_lines",
    "sources",
    "matches",
    "inputs"
  ],
  "type": "object"
}
```
