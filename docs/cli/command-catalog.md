# Studio command catalog

Generated from the studio registration table by `mg_core_tests r6_studio_catalog_check docs docs/cli/command-catalog.md --write` (MG-684, R6-062); do not edit by hand. `governance.r6_studio_catalog_docs` fails when this page is stale.

The same catalog is machine-readable: `midigenesis_ws studio --help --json` or `midigenesis_studio_core studio --help --json` (one `mg.studio.cli/1` envelope, command `help`, result schema [studio-catalog.schema.json](schema/studio-catalog.schema.json)); `studio <group> --help --json` lists one group.

Catalog version: mg.studio.catalog/1 minor 4

Commands: 4. Parameters that do not match a command's parameter schema are refused with `studio.usage.params` (exit 2) before anything runs.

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
      "description": "number of seeds, 1..100 (seeds 1..N)",
      "maxLength": 3,
      "maximum": 100,
      "minLength": 1,
      "minimum": 1,
      "type": [
        "string",
        "integer"
      ]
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
        "properties": {
          "ci_high": {
            "type": [
              "number",
              "null"
            ]
          },
          "ci_low": {
            "type": [
              "number",
              "null"
            ]
          },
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
          "mean": {
            "type": [
              "number",
              "null"
            ]
          },
          "sd": {
            "type": [
              "number",
              "null"
            ]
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
          "unknown_all",
          "mean",
          "sd",
          "ci_low",
          "ci_high"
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
      "const": "mg.analyze_seeds.v1",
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
