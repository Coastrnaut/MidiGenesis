# Studio command catalog

Generated from the studio registration table by `mg_core_tests r6_studio_catalog_check docs docs/lab/reference/cli/command-catalog.md --write` (MG-684, R6-062); do not edit by hand. `governance.r6_studio_catalog_docs` fails when this page is stale.

The same catalog is machine-readable: `midigenesis_ws studio --help --json` or `midigenesis_studio_core studio --help --json` (one `mg.studio.cli/1` envelope, command `help`, result schema [studio-catalog.schema.json](../../../cli/schema/studio-catalog.schema.json)); `studio <group> --help --json` lists one group.

Catalog version: mg.studio.catalog/1 minor 8

Commands: 8. Parameters that do not match a command's parameter schema are refused with `studio.usage.params` (exit 2) before anything runs.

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

## studio bench run

headless benchmark of engines, MGL compile, analyze-all, critic, exports and the song pipeline (no song needed)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `ok`, `stage_failed`

Examples:

- `studio bench run --out {song} --json` -> exit 7: an output file that already exists is refused (studio.output.exists) before anything is timed
- `studio bench run --out {outdir}/missing-folder/report.json --json` -> exit 3: an output folder that does not exist is refused (studio.io.output) before anything is timed
- `studio bench run smoke --json` -> exit 2: positional words are refused (studio.usage.params); the grid, warm-ups, iterations and merge files go in --params

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "grid": {
      "description": "smoke: bars 8,16 x tracks 1,2; full: bars 8..512 x tracks 1..16",
      "enum": [
        "smoke",
        "full"
      ],
      "type": "string"
    },
    "iterations": {
      "description": "measured runs per timing (default 10; never one)",
      "maximum": 100,
      "minimum": 2,
      "type": "integer"
    },
    "merge": {
      "description": "report files of earlier invocations (same grid, counts and build) for invocation-level medians",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 9,
      "minItems": 1,
      "type": "array"
    },
    "out": {
      "description": "write the report (JSON) to this file",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing output file",
      "type": "boolean"
    },
    "warmup": {
      "description": "untimed runs before the measured ones (default 2)",
      "maximum": 10,
      "minimum": 0,
      "type": "integer"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "bars": {
      "items": {
        "type": "integer"
      },
      "type": "array"
    },
    "build": {
      "description": "compiler, build_type, preset, fp_mode, engine_version, source_commit",
      "type": "object"
    },
    "cells": {
      "items": {
        "description": "bars, tracks, notes, stages {name: timing}",
        "type": "object"
      },
      "type": "array"
    },
    "comparable": {
      "type": "boolean"
    },
    "engines": {
      "items": {
        "description": "id plus a timing",
        "type": "object"
      },
      "type": "array"
    },
    "failed_stages": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "grid": {
      "enum": [
        "smoke",
        "full"
      ],
      "type": "string"
    },
    "host": {
      "description": "cpu, logical_processors, ram_bytes, os (no user or machine name)",
      "type": "object"
    },
    "invocation": {
      "minimum": 1,
      "type": "integer"
    },
    "invocations": {
      "minimum": 1,
      "type": "integer"
    },
    "iterations": {
      "type": "integer"
    },
    "load": {
      "type": "object"
    },
    "outcome": {
      "enum": [
        "ok",
        "stage_failed"
      ],
      "type": "string"
    },
    "output": {
      "description": "format, bytes, sha256, written (with --out)",
      "type": "object"
    },
    "peak_working_set_bytes": {
      "minimum": 0,
      "type": "integer"
    },
    "schema": {
      "enum": [
        "mg.bench.v1"
      ],
      "type": "string"
    },
    "seed": {
      "type": "integer"
    },
    "summary": {
      "description": "invocation-level medians (with merge)",
      "type": "object"
    },
    "tracks": {
      "items": {
        "type": "integer"
      },
      "type": "array"
    },
    "warmup": {
      "type": "integer"
    },
    "warnings": {
      "items": {
        "type": "string"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "grid",
    "bars",
    "tracks",
    "warmup",
    "iterations",
    "seed",
    "build",
    "host",
    "comparable",
    "load",
    "cells",
    "engines",
    "peak_working_set_bytes",
    "invocation",
    "invocations",
    "outcome",
    "failed_stages",
    "warnings"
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
