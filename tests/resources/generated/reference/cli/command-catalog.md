# Studio command catalog

Generated from the studio registration table by `mg_core_tests r6_studio_catalog_check docs tests/resources/generated/reference/cli/command-catalog.md --write` (MG-684); do not edit by hand. `governance.r6_studio_catalog_docs` fails when this page is stale.

The same catalog is machine-readable: `midigenesis_ws studio --help --json` or `midigenesis_studio_core studio --help --json` (one `mg.studio.cli/1` envelope, command `help`, result schema [studio-catalog.schema.json](../../../../../docs/cli/schema/studio-catalog.schema.json)); `studio <group> --help --json` lists one group.

Catalog version: mg.studio.catalog/1 minor 224

Commands: 224. Parameters that do not match a command's parameter schema are refused with `studio.usage.params` (exit 2) before anything runs.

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
| 7 | refused | refused: stale, locked, in use, read-only, existing target, path too long or no persistent store |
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
    "engine_mode": {
      "description": "realise the MGL plan in this engine mode; MGL plan inputs only, MG-891",
      "enum": [
        "default",
        "boundary-aware"
      ],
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
    "groove": {
      "description": "assert no groove; MGL plan inputs only",
      "enum": [
        "0"
      ],
      "type": "string"
    },
    "humanize": {
      "description": "assert the unhumanised realisation; MGL plan inputs only",
      "enum": [
        "off"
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
        "not_kept": {
          "description": "with --project: what stays only in the song workspace; complete is false when there may be more than was counted, MG-1624",
          "properties": {
            "complete": {
              "type": "boolean"
            },
            "error": {
              "type": "string"
            },
            "other_branches": {
              "minimum": 0,
              "type": "integer"
            },
            "other_versions": {
              "minimum": 0,
              "type": "integer"
            },
            "pending_proposals": {
              "minimum": 0,
              "type": "integer"
            },
            "saved_drafts": {
              "minimum": 0,
              "type": "integer"
            },
            "text": {
              "type": "string"
            },
            "unreadable_drafts": {
              "minimum": 0,
              "type": "integer"
            }
          },
          "required": [
            "text"
          ],
          "type": "object"
        },
        "overlap_rewrites": {
          "description": "SMF output: same-pitch overlaps the writer shortened, so the file differs from the realised notes there",
          "minimum": 0,
          "type": "integer"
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
    "realisation": {
      "description": "MGL plan input: source mgl_plan, seed, engine_mode, humanize off, groove 0",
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

seed variance of every registered metric over seeds 1..N of an MGL plan (--spec FILE --n N [--compare PLAN,...])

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
    "compare": {
      "description": "other MGL plans to compare, comma-separated, 1..7",
      "maxLength": 32768,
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
    "distance_comparison": {
      "description": "only with --compare: invariant fingerprint distances between songs of the same plan (between_seed) and of two plans (between_plan); every pair, a distance of null is unknown and never in a mean",
      "properties": {
        "between_plan": {
          "description": "pooled and per_pair groups {pairs, unknown, mean, min, max}; difference (not declared): the pooled between_plan mean minus the pooled between_seed mean, a number or null when either is unknown",
          "type": "object"
        },
        "between_seed": {
          "description": "pooled and per_plan groups {pairs, unknown, mean, min, max}",
          "type": "object"
        },
        "distance": {
          "enum": [
            "invariant_fingerprint"
          ],
          "type": "string"
        },
        "pairs": {
          "items": {
            "description": "distance (not declared: a number from 0 to 1, or null when unknown)",
            "properties": {
              "kind": {
                "enum": [
                  "between_seed",
                  "between_plan"
                ],
                "type": "string"
              },
              "plan_a": {
                "type": "integer"
              },
              "plan_b": {
                "type": "integer"
              },
              "seed_a": {
                "type": "integer"
              },
              "seed_b": {
                "type": "integer"
              }
            },
            "required": [
              "kind",
              "plan_a",
              "seed_a",
              "plan_b",
              "seed_b"
            ],
            "type": "object"
          },
          "type": "array"
        },
        "plans": {
          "items": {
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
          },
          "type": "array"
        },
        "seeds": {
          "items": {
            "minimum": 1,
            "type": "integer"
          },
          "type": "array"
        },
        "statement": {
          "type": "string"
        },
        "unit_steps": {
          "type": "integer"
        },
        "version": {
          "type": "string"
        },
        "voices": {
          "type": "string"
        }
      },
      "required": [
        "distance",
        "version",
        "unit_steps",
        "voices",
        "statement",
        "seeds",
        "plans",
        "pairs",
        "between_seed",
        "between_plan"
      ],
      "type": "object"
    },
    "engine_swaps_by_seed": {
      "description": "only seeds in which another engine than the asked one played, or none: plan (only for a plan of --compare), seed and engine_swaps (track, section, bars, asked and played engine, reason); every seed was looked at, so a seed that is missing here, or a missing field, means no swap",
      "items": {
        "type": "object"
      },
      "type": "array"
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
          "evidence_status": {
            "enum": [
              "checked",
              "literature-only",
              "unchecked"
            ],
            "type": "string"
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
          "evidence_status",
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

## studio analyze seeds-compare

seed-aware comparison of every registered metric between two MGL plans over seeds 1..N (--spec A --against B --n N)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio analyze seeds-compare --spec {song} --against {song} --n 2 --json` -> exit 0: seed-aware comparison of every registered metric between two MGL plans over seeds 1 and 2
- `studio analyze seeds-compare --spec {song} --against {song} --n 0 --json` -> exit 2: N outside 1..100 is a usage error

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "against": {
      "description": "second MGL plan to compare with --spec over the same seeds",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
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
    "against",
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
    "against": {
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
    },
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
    "engine_swaps_by_seed": {
      "description": "for each plan only seeds in which another engine than the asked one played, or none: seed and engine_swaps (track, section, bars, asked and played engine, reason); every seed of both plans was looked at, so a seed that is missing here, an empty list, or a missing field, means no swap",
      "properties": {
        "against": {
          "items": {
            "type": "object"
          },
          "type": "array"
        },
        "spec": {
          "items": {
            "type": "object"
          },
          "type": "array"
        }
      },
      "required": [
        "spec",
        "against"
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
        "description": "also difference, difference_low, difference_high (against - spec): a number, or null when absent (never 0 for an unknown)",
        "properties": {
          "against": {
            "description": "also mean, sd, ci_low, ci_high: a number, or null when absent",
            "properties": {
              "known": {
                "minimum": 0,
                "type": "integer"
              },
              "unknown": {
                "minimum": 0,
                "type": "integer"
              }
            },
            "required": [
              "known",
              "unknown"
            ],
            "type": "object"
          },
          "evidence_status": {
            "enum": [
              "checked",
              "literature-only",
              "unchecked"
            ],
            "type": "string"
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
          "spec": {
            "description": "also mean, sd, ci_low, ci_high: a number, or null when absent",
            "properties": {
              "known": {
                "minimum": 0,
                "type": "integer"
              },
              "unknown": {
                "minimum": 0,
                "type": "integer"
              }
            },
            "required": [
              "known",
              "unknown"
            ],
            "type": "object"
          },
          "unknown_any": {
            "type": "boolean"
          }
        },
        "required": [
          "id",
          "family",
          "kind",
          "evidence_status",
          "spec",
          "against",
          "unknown_any"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "realisations": {
      "properties": {
        "against": {
          "items": {
            "properties": {
              "score_hash": {
                "type": "string"
              },
              "seed": {
                "minimum": 1,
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
        "spec": {
          "items": {
            "properties": {
              "score_hash": {
                "type": "string"
              },
              "seed": {
                "minimum": 1,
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
        }
      },
      "required": [
        "spec",
        "against"
      ],
      "type": "object"
    },
    "registry_size": {
      "minimum": 0,
      "type": "integer"
    },
    "sample": {
      "properties": {
        "interval": {
          "type": "boolean"
        },
        "note": {
          "type": "string"
        },
        "per_side": {
          "items": {
            "type": "integer"
          },
          "type": "array"
        },
        "seed_spread": {
          "type": "boolean"
        }
      },
      "required": [
        "per_side",
        "seed_spread",
        "interval",
        "note"
      ],
      "type": "object"
    },
    "schema": {
      "enum": [
        "mg.analyze_seeds.compare.v1"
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
    "against",
    "seeds",
    "realisations",
    "bootstrap",
    "registry_size",
    "metric_count",
    "sample",
    "metrics"
  ],
  "type": "object"
}
```

## studio analyze leaps

per-leap response report of the melody line: both leap rules per leap, coverage and shares (--input SONG)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio analyze leaps --input {song} --json` -> exit 0: every leap of the melody line and how the two leap rules judged it

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is read",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "reason (text) is present when the song has no melody line; step, coverage and share are null when absent (never 0)",
  "properties": {
    "interpretation": {
      "type": "string"
    },
    "leaps": {
      "items": {
        "properties": {
          "direction": {
            "enum": [
              "up",
              "down"
            ],
            "type": "string"
          },
          "gap_fill": {
            "description": "also step: a whole number, or null when absent",
            "properties": {
              "answered": {
                "type": "boolean"
              },
              "qualified": {
                "type": "boolean"
              }
            },
            "required": [
              "qualified",
              "answered"
            ],
            "type": "object"
          },
          "index": {
            "minimum": 0,
            "type": "integer"
          },
          "interval": {
            "type": "integer"
          },
          "position": {
            "type": "string"
          },
          "recovery": {
            "description": "also step: a whole number, or null when absent",
            "properties": {
              "answered": {
                "type": "boolean"
              },
              "qualified": {
                "type": "boolean"
              }
            },
            "required": [
              "qualified",
              "answered"
            ],
            "type": "object"
          }
        },
        "required": [
          "index",
          "position",
          "interval",
          "direction",
          "recovery",
          "gap_fill"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "leaps_listed": {
      "maximum": 4096,
      "minimum": 0,
      "type": "integer"
    },
    "leaps_total": {
      "minimum": 0,
      "type": "integer"
    },
    "rules": {
      "items": {
        "description": "also coverage and share: a number, or null (not 0) when absent",
        "properties": {
          "answered": {
            "minimum": 0,
            "type": "integer"
          },
          "answered_at_once": {
            "minimum": 0,
            "type": "integer"
          },
          "answered_late": {
            "minimum": 0,
            "type": "integer"
          },
          "leaps": {
            "minimum": 0,
            "type": "integer"
          },
          "metric": {
            "enum": [
              "melody.leap_recovery",
              "interval.gap_fill"
            ],
            "type": "string"
          },
          "qualified": {
            "minimum": 0,
            "type": "integer"
          },
          "reason": {
            "type": "string"
          },
          "unknown": {
            "type": "boolean"
          }
        },
        "required": [
          "metric",
          "leaps",
          "qualified",
          "answered",
          "answered_at_once",
          "answered_late",
          "unknown"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.leap_report.v1"
      ],
      "type": "string"
    }
  },
  "required": [
    "schema",
    "interpretation",
    "leaps_total",
    "leaps_listed",
    "leaps",
    "rules"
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
    },
    "reservations": {
      "description": "MG-3080: the person's budget reservation per call, the only ceiling an unknown cost may have",
      "items": {
        "additionalProperties": false,
        "properties": {
          "seq": {
            "minimum": 0,
            "type": "integer"
          },
          "usd_ceiling": {
            "minimum": 0,
            "type": "number"
          }
        },
        "required": [
          "seq",
          "usd_ceiling"
        ],
        "type": "object"
      },
      "maxItems": 4096,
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
          "model_reported": {
            "type": "boolean"
          },
          "pin_status": {
            "description": "MG-1331: only for a pinned call. held: the answer named exactly the pinned model; not held: another model was asked for or answered; not reported: no answer named a model; not proven: an older record that claims held although its answer named no model",
            "enum": [
              "held",
              "not held",
              "not reported",
              "not proven"
            ],
            "type": "string"
          },
          "pinned_model": {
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
          "pinned_model",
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
    "cost": {
      "description": "MG-3080: known total, upper bound only from reservations, cost per approval; also usd_upper_bound, usd_per_approval and usd_per_approval_upper_bound (number, or null when undefined)",
      "properties": {
        "approvals": {
          "minimum": 0,
          "type": "integer"
        },
        "calls": {
          "items": {
            "description": "one call; also usd and usd_upper_bound (number, or null)",
            "properties": {
              "basis": {
                "enum": [
                  "known",
                  "upper_bound",
                  "unbounded"
                ],
                "type": "string"
              },
              "seq": {
                "type": "integer"
              }
            },
            "required": [
              "seq",
              "basis"
            ],
            "type": "object"
          },
          "type": "array"
        },
        "calls_known": {
          "minimum": 0,
          "type": "integer"
        },
        "calls_unbounded": {
          "minimum": 0,
          "type": "integer"
        },
        "calls_upper_bound": {
          "minimum": 0,
          "type": "integer"
        },
        "ceilings_unused": {
          "minimum": 0,
          "type": "integer"
        },
        "ceilings_used": {
          "minimum": 0,
          "type": "integer"
        },
        "usd_known": {
          "type": "number"
        },
        "usd_per_approval_reason": {
          "enum": [
            "",
            "no approvals",
            "cost unknown"
          ],
          "type": "string"
        }
      },
      "required": [
        "usd_known",
        "calls_known",
        "calls_upper_bound",
        "calls_unbounded",
        "ceilings_used",
        "ceilings_unused",
        "approvals",
        "usd_per_approval_reason",
        "calls"
      ],
      "type": "object"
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
    "cost",
    "output"
  ],
  "type": "object"
}
```

## studio audit compare

two session audits side by side, only when both runs had the same prompt, tools and budget (no song needed)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse)
- Outcomes (`result.outcome`): `comparable`, `not_comparable`

Examples:

- `studio audit compare {outdir}/no-such-a.json {outdir}/no-such-b.json --json` -> exit 3: an audit file that does not exist is refused with studio.io.audit
- `studio audit compare {outdir}/no-such-a.json --json` -> exit 2: one audit file is not a comparison: refused with studio.usage.audit

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the two audit files (positional words): raw session audit JSON or MGAUDIT1 plain files",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 2,
      "type": "array"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "comparable": {
      "description": "MG-2357: true only when both runs had the same prompt format, system prompt, brief, tools, output schema and budget caps",
      "type": "boolean"
    },
    "mock": {
      "description": "a run used a mock or replay provider; it says nothing about a real model",
      "type": "boolean"
    },
    "outcome": {
      "enum": [
        "comparable",
        "not_comparable"
      ],
      "type": "string"
    },
    "reasons": {
      "description": "every task-contract field that differs or is unknown",
      "items": {
        "enum": [
          "prompt_format",
          "system_hash",
          "brief_hash",
          "tool_schema_hash",
          "output_schema_hash",
          "budget",
          "setup_unknown",
          "contract_changed"
        ],
        "type": "string"
      },
      "type": "array"
    },
    "runs": {
      "description": "the recorded facts of both runs in the order given, no ranking; empty when not comparable",
      "items": {
        "description": "one run; also effort, temperature, latency_ms_total and accepted_score_hash (null when none or unknown)",
        "properties": {
          "calls": {
            "minimum": 0,
            "type": "integer"
          },
          "failures": {
            "minimum": 0,
            "type": "integer"
          },
          "max_output_tokens": {
            "type": "integer"
          },
          "mock": {
            "type": "boolean"
          },
          "model_requested": {
            "type": "string"
          },
          "models_served": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "outcome": {
            "description": "accepted, answered, no_calls or the last call's failure code",
            "type": "string"
          },
          "provider": {
            "type": "string"
          },
          "provider_class": {
            "type": "string"
          },
          "usage": {
            "type": "object"
          },
          "usage_unreported_calls": {
            "minimum": 0,
            "type": "integer"
          }
        },
        "required": [
          "provider",
          "provider_class",
          "mock",
          "model_requested",
          "models_served",
          "max_output_tokens",
          "calls",
          "failures",
          "usage",
          "usage_unreported_calls",
          "outcome"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "outcome",
    "comparable",
    "reasons",
    "runs",
    "mock"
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
    "retained_tokens": {
      "description": "tokens of the conversation that the provider keeps; they count as input, default 0",
      "maximum": 1000000000000,
      "minimum": 0,
      "type": "integer"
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
    "cut": {
      "description": "MG-4205: the reply stopped at the output limit; a cut reply is refused (studio.provider.reply_cut)",
      "type": "boolean"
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
    "fence_removed": {
      "description": "MG-4205: one code fence around the JSON object was taken off",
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
    "received_bytes": {
      "description": "MG-4205: size of a refused reply's text (the text itself is never in the run file)",
      "minimum": 0,
      "type": "integer"
    },
    "received_sha256": {
      "description": "MG-4205: SHA-256 of a refused reply's text",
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
    "retained_context_tokens": {
      "description": "the kept context that was counted as input; only with --retained-tokens",
      "minimum": 1,
      "type": "integer"
    },
    "sent": {
      "type": "boolean"
    },
    "stop_reason": {
      "description": "MG-4205: the stop reason of the delivered reply (end_turn, max_tokens, none, unknown, ...)",
      "type": "string"
    },
    "stop_reason_raw": {
      "description": "the provider's own stop reason value",
      "type": "string"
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

the consent records of the song for the provider scopes mock and replay, the provider grants of the per-user consent store and, apart from them, the rights answer about imported material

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
          "note": {
            "enum": [
              "moved",
              "copy"
            ],
            "type": "string"
          },
          "note_text": {
            "type": "string"
          },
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
    },
    "place_file": {
      "enum": [
        "unknown"
      ],
      "type": "string"
    },
    "place_file_text": {
      "type": "string"
    },
    "provider_grants": {
      "items": {
        "properties": {
          "actor": {
            "type": "string"
          },
          "destination": {
            "type": "string"
          },
          "model": {
            "type": "string"
          },
          "provider": {
            "type": "string"
          },
          "recorded_at": {
            "type": "string"
          }
        },
        "required": [
          "provider",
          "destination",
          "model",
          "actor",
          "recorded_at"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "rights": {
      "description": "also origin and answer, each a text or null",
      "properties": {
        "imported": {
          "type": "boolean"
        },
        "note": {
          "type": "string"
        }
      },
      "required": [
        "imported",
        "note"
      ],
      "type": "object"
    }
  },
  "required": [
    "consents",
    "provider_grants",
    "rights"
  ],
  "type": "object"
}
```

## studio consent record

record consent for one provider scope; only with --i-agree (non-interactive, stored in the per-user consent store for this song)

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

## studio consent rights

record (--answer yes|no) or remove (--clear) your answer to whether you may use and send this song's imported material; it never allows a send

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `recorded`, `cleared`

Examples:

- `studio consent rights --project {project} --answer no --json` -> exit 7: a song of your own has no rights question (studio.rights.not_imported)
- `studio consent rights --project {project} --json` -> exit 2: without --answer or --clear nothing is recorded

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "answer": {
      "description": "your answer",
      "enum": [
        "yes",
        "no"
      ],
      "type": "string"
    },
    "clear": {
      "description": "remove the recorded answer",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "also answer, statement and recorded_at, each a text or null",
  "properties": {
    "actor": {
      "type": "string"
    },
    "origin": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "recorded",
        "cleared",
        "would_record",
        "would_clear"
      ],
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "origin",
    "actor"
  ],
  "type": "object"
}
```

## studio consent withdraw

take back every consent of this consent place, the same as Revoke all in the window: AI providers, mock and replay, the songs' consents for the AI verbs and for Claude Code, and every approved song batch; asks nothing, needs no song and contacts nobody

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 8 (consent_required)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio consent withdraw --dry-run --json` -> exit 0: show what would be withdrawn; without --dry-run it is withdrawn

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
    "kinds": {
      "items": {
        "properties": {
          "count": {
            "description": "missing where it can't be known",
            "type": "integer"
          },
          "kind": {
            "enum": [
              "provider",
              "mock_replay",
              "ai_verbs",
              "claude_code",
              "song_batch"
            ],
            "type": "string"
          }
        },
        "required": [
          "kind"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "not_stored": {
      "items": {
        "properties": {
          "reason": {
            "type": "string"
          },
          "what": {
            "type": "string"
          }
        },
        "required": [
          "what",
          "reason"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "text": {
      "type": "string"
    },
    "withdrawn": {
      "description": "true only when the withdrawal is safely stored",
      "type": "boolean"
    }
  },
  "required": [
    "withdrawn",
    "kinds",
    "not_stored",
    "text"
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
          "diagnostics": {
            "description": "MG-1338: role budgets that differ only in upper and lower case or in spaces around the name",
            "items": {
              "properties": {
                "code": {
                  "type": "string"
                },
                "key": {
                  "type": "string"
                },
                "message": {
                  "type": "string"
                },
                "roles": {
                  "items": {
                    "type": "string"
                  },
                  "type": "array"
                },
                "session": {
                  "type": "string"
                }
              },
              "required": [
                "code",
                "session",
                "key",
                "roles",
                "message"
              ],
              "type": "object"
            },
            "type": "array"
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
          "refused_proposals": {
            "items": {
              "properties": {
                "cost_usd": {
                  "type": "number"
                },
                "input_tokens": {
                  "type": "integer"
                },
                "output_tokens": {
                  "type": "integer"
                },
                "proposal": {
                  "type": "string"
                },
                "refusal": {
                  "type": "string"
                },
                "refusals": {
                  "type": "integer"
                },
                "requests": {
                  "type": "integer"
                },
                "role": {
                  "type": "string"
                },
                "unknown_cost_attempts": {
                  "type": "integer"
                }
              },
              "required": [
                "proposal",
                "role",
                "refusal",
                "refusals",
                "requests",
                "input_tokens",
                "output_tokens",
                "cost_usd",
                "unknown_cost_attempts"
              ],
              "type": "object"
            },
            "type": "array"
          },
          "refused_proposals_total": {
            "properties": {
              "cost_usd": {
                "type": "number"
              },
              "input_tokens": {
                "type": "integer"
              },
              "output_tokens": {
                "type": "integer"
              },
              "proposals": {
                "type": "integer"
              },
              "requests": {
                "type": "integer"
              },
              "unknown_cost_attempts": {
                "type": "integer"
              }
            },
            "required": [
              "proposals",
              "requests",
              "input_tokens",
              "output_tokens",
              "cost_usd",
              "unknown_cost_attempts"
            ],
            "type": "object"
          },
          "usage": {
            "properties": {
              "billed": {
                "description": "MG-1314: attempts, cost_usd (reported tokens times your prices, not the provider's bill), unknown_cost_attempts",
                "type": "object"
              },
              "booked": {
                "description": "MG-1314: attempts held at their worst-case reservation: attempts, worst_case_usd, unknown_cost_attempts",
                "type": "object"
              }
            },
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

## studio budget overruns

how often and by how much reported usage passed the preflight estimate of a budget session (input and output apart; reads only)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused) 9 (budget)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio budget overruns --input {song} --json` -> exit 2: --session is required (studio.usage.session)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "session": {
      "description": "the budget session label",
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
    "input": {
      "description": "also largest, median, p95 (nearest rank) and mean: null when there are no overruns",
      "properties": {
        "comparable": {
          "type": "integer"
        },
        "frequency": {
          "type": "object"
        },
        "overruns": {
          "type": "integer"
        },
        "sizes": {
          "items": {
            "type": "integer"
          },
          "type": "array"
        }
      },
      "required": [
        "comparable",
        "overruns",
        "frequency",
        "sizes"
      ],
      "type": "object"
    },
    "not_comparable": {
      "minimum": 0,
      "type": "integer"
    },
    "output": {
      "description": "also largest, median, p95 (nearest rank) and mean: null when there are no overruns",
      "properties": {
        "comparable": {
          "type": "integer"
        },
        "frequency": {
          "type": "object"
        },
        "overruns": {
          "type": "integer"
        },
        "sizes": {
          "items": {
            "type": "integer"
          },
          "type": "array"
        }
      },
      "required": [
        "comparable",
        "overruns",
        "frequency",
        "sizes"
      ],
      "type": "object"
    },
    "schema": {
      "enum": [
        "mg.budget.overruns/1"
      ],
      "type": "string"
    },
    "session": {
      "type": "string"
    }
  },
  "required": [
    "schema",
    "session",
    "input",
    "output",
    "not_comparable"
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
    "calls": {
      "description": "planned calls of this shape, default 1; read-only eligibility",
      "maximum": 10000,
      "minimum": 1,
      "type": "integer"
    },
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
    "retained_tokens": {
      "description": "tokens of the conversation that the provider keeps; they count as input, default 0",
      "maximum": 1000000000000,
      "minimum": 0,
      "type": "integer"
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
    "eligibility": {
      "description": "also binding_limit, a text, or null when nothing binds",
      "properties": {
        "calls": {
          "type": "integer"
        },
        "calls_that_fit": {
          "type": "integer"
        },
        "eligible": {
          "type": "boolean"
        }
      },
      "required": [
        "eligible",
        "calls",
        "calls_that_fit"
      ],
      "type": "object"
    },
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
- Outcomes (`result.outcome`): `opened`, `guards_set`

Examples:

- `studio budget set --project {project} --session studio --max-requests 10 --json` -> exit 0: open the default budget session with at most 10 requests

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "breaker_threshold": {
      "description": "stop after this many consecutive failed or uncertain calls, 0 = none",
      "maximum": 1000,
      "minimum": 0,
      "type": "integer"
    },
    "max_call_cost_micros": {
      "description": "per-call worst-case cost ceiling in micro-units, 0 = none",
      "maximum": 1000000000000000,
      "minimum": 0,
      "type": "integer"
    },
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
    "guards": {
      "properties": {
        "breaker_threshold": {
          "type": "integer"
        },
        "max_call_cost_micros": {
          "type": "integer"
        }
      },
      "required": [
        "max_call_cost_micros",
        "breaker_threshold"
      ],
      "type": "object"
    },
    "limits": {
      "type": "object"
    },
    "outcome": {
      "enum": [
        "opened",
        "guards_set"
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

## studio budget uncertainty

a budget session's attempts grouped as uncertain, retained, completed without a result, failed, cancelled and open, with each group's charge (reads only; sends nothing)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused) 9 (budget)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio budget uncertainty --input {song} --json` -> exit 9: a song without a budget session is refused with studio.budget.no_session

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "session": {
      "description": "budget session label, default studio",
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
    "groups": {
      "description": "one object per group name: count, attempts [{id, role, model, is_mock}] and charge {requests, input_tokens, output_tokens, cost_usd (number, or null)}",
      "type": "object"
    },
    "session": {
      "type": "string"
    }
  },
  "required": [
    "session",
    "groups"
  ],
  "type": "object"
}
```

## studio budget verify

check a budget session's uncertain calls against stored proof: a stored receipt completes a call, a request never dispatched releases it, the rest is held (sends nothing)

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused) 9 (budget)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio budget verify --project {project} --session nosuch --json` -> exit 9: a session that does not exist is refused with studio.budget.no_session

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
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
    "held": {
      "items": {
        "properties": {
          "attempt": {
            "type": "string"
          },
          "mock": {
            "type": "boolean"
          },
          "reason": {
            "type": "string"
          }
        },
        "required": [
          "attempt",
          "reason",
          "mock"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "reconciled": {
      "items": {
        "properties": {
          "attempt": {
            "type": "string"
          },
          "proof": {
            "enum": [
              "receipt",
              "never_dispatched"
            ],
            "type": "string"
          },
          "to": {
            "enum": [
              "completed",
              "failed_unsent"
            ],
            "type": "string"
          }
        },
        "required": [
          "attempt",
          "to",
          "proof"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "sent": {
      "enum": [
        0
      ],
      "type": "integer"
    },
    "session": {
      "type": "string"
    }
  },
  "required": [
    "session",
    "reconciled",
    "held",
    "sent"
  ],
  "type": "object"
}
```

## studio budget breaker-reset

the person closes a budget session's call breaker (recorded as budget.breaker_reset; sends nothing)

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused) 9 (budget)
- Outcomes (`result.outcome`): `reset`

Examples:

- `studio budget breaker-reset --project {project} --session nosuch --json` -> exit 9: a session that does not exist is refused with studio.budget.no_session

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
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
    "outcome": {
      "enum": [
        "reset"
      ],
      "type": "string"
    },
    "session": {
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "session"
  ],
  "type": "object"
}
```

## studio handoff show

the handoffs the person approved in a session with the moved tasks and scope hash, and the stored results of each moved task with their provenance; reads only, sends nothing

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio handoff show --project {project} --session nosuch --json` -> exit 2: a value that is not a session id is refused with studio.usage.session

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "session": {
      "description": "session id: ses_ and a UUID",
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
    "approvals": {
      "items": {
        "properties": {
          "actor": {
            "enum": [
              "user"
            ],
            "type": "string"
          },
          "approval": {
            "type": "string"
          },
          "at": {
            "type": "integer"
          },
          "schema": {
            "enum": [
              "mg.handoff.approval/1"
            ],
            "type": "string"
          },
          "scope": {
            "type": "object"
          },
          "scope_sha256": {
            "type": "string"
          }
        },
        "required": [
          "schema",
          "approval",
          "actor",
          "at",
          "scope",
          "scope_sha256"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "results": {
      "items": {
        "properties": {
          "approval": {
            "type": "string"
          },
          "key": {
            "type": "string"
          },
          "provenance": {
            "type": "object"
          },
          "record_hash": {
            "type": "string"
          },
          "task": {
            "type": "string"
          }
        },
        "required": [
          "approval",
          "task",
          "key",
          "record_hash",
          "provenance"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "session": {
      "type": "string"
    }
  },
  "required": [
    "session",
    "approvals",
    "results"
  ],
  "type": "object"
}
```

## studio keys list

the Claude key ring: labels, caps, spend, the active key and the rollover log (never key text)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio keys list --ledger {outdir}/keyring-ledger.json --json` -> exit 0: an empty ring in a new ledger

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "ledger": {
      "description": "key-ring ledger file (default: the studio ledger)",
      "maxLength": 4096,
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
    "active": {
      "type": "string"
    },
    "carryovers": {
      "description": "MG-1377: requests a key refused for credit, one row each; absent when none",
      "items": {
        "properties": {
          "charged_usd": {
            "type": "number"
          },
          "from": {
            "type": "string"
          },
          "id": {
            "type": "string"
          },
          "outcome": {
            "type": "string"
          },
          "refused_at": {
            "type": "string"
          },
          "released_usd": {
            "type": "number"
          },
          "reserved_usd": {
            "type": "number"
          },
          "state": {
            "type": "string"
          },
          "to": {
            "type": "string"
          },
          "used_at": {
            "type": "string"
          }
        },
        "required": [
          "id",
          "from",
          "to",
          "state",
          "refused_at",
          "used_at",
          "released_usd",
          "reserved_usd",
          "charged_usd",
          "outcome"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "combined_cap_usd": {
      "type": "number"
    },
    "combined_remaining_usd": {
      "type": "number"
    },
    "combined_reserved_usd": {
      "type": "number"
    },
    "combined_spent_usd": {
      "type": "number"
    },
    "keys": {
      "items": {
        "properties": {
          "active": {
            "type": "boolean"
          },
          "cap_usd": {
            "type": "number"
          },
          "credential_present": {
            "type": "boolean"
          },
          "exhausted": {
            "type": "boolean"
          },
          "label": {
            "type": "string"
          },
          "remaining_usd": {
            "type": "number"
          },
          "removed": {
            "type": "boolean"
          },
          "reserved_usd": {
            "type": "number"
          },
          "spent_usd": {
            "type": "number"
          },
          "terms": {
            "description": "MG-3528: the provider terms recorded for the key (version, source, recorded_at); absent when none",
            "type": "object"
          }
        },
        "required": [
          "label",
          "active",
          "cap_usd",
          "spent_usd",
          "reserved_usd",
          "remaining_usd",
          "exhausted",
          "removed",
          "credential_present"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "rollovers": {
      "items": {
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "keys",
    "active",
    "combined_cap_usd",
    "combined_spent_usd",
    "combined_reserved_usd",
    "combined_remaining_usd",
    "rollovers"
  ],
  "type": "object"
}
```

## studio keys add

add a Claude key under a label; the key is read from --key-from stdin or clipboard, never from the command line

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio keys add sk-pasted --key-from stdin --ledger {outdir}/keyring-ledger.json --json` -> exit 5: a label that looks like a key is refused with keyring.bad_label
- `studio keys add k1 --key-from stdin --cap-usd 250 --ledger {outdir}/keyring-ledger.json --json` -> exit 7: a per-key cap above 200 US dollars without --owner-override is refused with keyring.cap_above_default

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the key label (1-32 characters A-Z a-z 0-9 . _ -, not starting with sk-)",
      "items": {
        "maxLength": 32,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "cap_usd": {
      "description": "per-key cap in US dollars (default 200; more only with owner_override)",
      "type": "number"
    },
    "key_from": {
      "description": "where the key is read from; never the command line",
      "enum": [
        "stdin",
        "clipboard"
      ],
      "type": "string"
    },
    "ledger": {
      "description": "key-ring ledger file (default: the studio ledger)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "owner_override": {
      "description": "the owner allows a per-key cap above 200 US dollars",
      "type": "boolean"
    }
  },
  "required": [
    "args",
    "key_from"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "active": {
      "type": "string"
    },
    "cap_usd": {
      "type": "number"
    },
    "label": {
      "type": "string"
    },
    "stored": {
      "type": "boolean"
    }
  },
  "required": [
    "label",
    "cap_usd",
    "active",
    "stored"
  ],
  "type": "object"
}
```

## studio keys import

import every key of a key file (--file PATH) as its own ring entry with the per-key cap; duplicates are skipped, a malformed line is refused by its line number; the file is only read and no key text is ever shown, not even a part of it (MG-4535: lines by number, label and cap)

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio keys import --file {outdir}/absent-keys.txt --ledger {outdir}/keyring-ledger.json --json` -> exit 3: a missing key file is refused with studio.io.key_file and nothing is stored

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "cap_usd": {
      "description": "per-key cap in US dollars for every imported key (default 200; more only with owner_override)",
      "type": "number"
    },
    "file": {
      "description": "the key file: one key per line (a bare key, 'email key' or 'email,key'; e-mail lines, blank lines and # comments carry no key); only read, never changed",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "label_prefix": {
      "description": "labels are PREFIX-1, PREFIX-2, ... (the next free numbers; default key)",
      "maxLength": 24,
      "minLength": 1,
      "type": "string"
    },
    "ledger": {
      "description": "key-ring ledger file (default: the studio ledger)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "owner_override": {
      "description": "the owner allows a per-key cap above 200 US dollars",
      "type": "boolean"
    }
  },
  "required": [
    "file"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "active": {
      "type": "string"
    },
    "counts": {
      "properties": {
        "imported": {
          "type": "integer"
        },
        "refused": {
          "type": "integer"
        },
        "skipped_duplicate": {
          "type": "integer"
        }
      },
      "required": [
        "imported",
        "skipped_duplicate",
        "refused"
      ],
      "type": "object"
    },
    "imported": {
      "items": {
        "additionalProperties": false,
        "properties": {
          "cap_usd": {
            "type": "number"
          },
          "label": {
            "type": "string"
          },
          "line": {
            "type": "integer"
          }
        },
        "required": [
          "line",
          "label",
          "cap_usd"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "refused": {
      "items": {
        "properties": {
          "code": {
            "type": "string"
          },
          "line": {
            "type": "integer"
          }
        },
        "required": [
          "line",
          "code"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "skipped_duplicate": {
      "items": {
        "properties": {
          "duplicate_of": {
            "type": "string"
          },
          "line": {
            "type": "integer"
          }
        },
        "required": [
          "line",
          "duplicate_of"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "stored": {
      "type": "boolean"
    }
  },
  "required": [
    "imported",
    "skipped_duplicate",
    "refused",
    "counts",
    "active",
    "stored"
  ],
  "type": "object"
}
```

## studio keys remove

remove a Claude key: its credential is deleted, its spend stays in the ledger; the next key becomes active

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio keys remove nosuch --ledger {outdir}/keyring-ledger.json --json` -> exit 7: an unknown label is refused with keyring.unknown_label

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the key label (1-32 characters A-Z a-z 0-9 . _ -, not starting with sk-)",
      "items": {
        "maxLength": 32,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "confirm_delete": {
      "description": "remove an entry from an older version although its key is deleted for every ring on this computer",
      "type": "boolean"
    },
    "ledger": {
      "description": "key-ring ledger file (default: the studio ledger)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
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
    "active": {
      "type": "string"
    },
    "label": {
      "type": "string"
    },
    "removed": {
      "type": "boolean"
    }
  },
  "required": [
    "label",
    "removed",
    "active"
  ],
  "type": "object"
}
```

## studio keys caps

set a key's cap (--cap-usd, above 200 US dollars only with --owner-override) or clear its exhausted mark; the combined cap is fixed

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio keys caps k1 --combined-usd 600 --ledger {outdir}/keyring-ledger.json --json` -> exit 7: the combined cap is never changed: studio.keys.combined_cap_fixed

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the key label (1-32 characters A-Z a-z 0-9 . _ -, not starting with sk-)",
      "items": {
        "maxLength": 32,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "cap_usd": {
      "description": "new per-key cap in US dollars",
      "type": "number"
    },
    "clear_exhausted": {
      "description": "clear the credit-exhausted mark of the key (a person action)",
      "type": "boolean"
    },
    "combined_usd": {
      "description": "always refused: the combined cap is fixed",
      "type": "number"
    },
    "ledger": {
      "description": "key-ring ledger file (default: the studio ledger)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "owner_override": {
      "description": "the owner allows a per-key cap above 200 US dollars",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "cap_usd": {
      "type": "number"
    },
    "exhausted": {
      "type": "boolean"
    },
    "label": {
      "type": "string"
    }
  },
  "required": [
    "label",
    "cap_usd",
    "exhausted"
  ],
  "type": "object"
}
```

## studio keys terms

record the provider terms that apply to a key: --version (version or date) and --source (where they were read); a paid request on the key ring refuses a key without terms (keyring.terms_missing). Never key text

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio keys terms nosuch --version 2026-11-01 --source terms-page --ledger {outdir}/keyring-ledger.json --json` -> exit 7: an unknown label is refused with keyring.unknown_label

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the key label (1-32 characters A-Z a-z 0-9 . _ -, not starting with sk-)",
      "items": {
        "maxLength": 32,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "ledger": {
      "description": "key-ring ledger file (default: the studio ledger)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "source": {
      "description": "where the terms were read (a URL or a document name); never key text",
      "maxLength": 200,
      "minLength": 1,
      "type": "string"
    },
    "version": {
      "description": "the version or date of the provider terms that apply to the key",
      "maxLength": 200,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "args",
    "version",
    "source"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "label": {
      "type": "string"
    },
    "terms": {
      "properties": {
        "recorded_at": {
          "type": "string"
        },
        "source": {
          "type": "string"
        },
        "version": {
          "type": "string"
        }
      },
      "required": [
        "version",
        "source",
        "recorded_at"
      ],
      "type": "object"
    }
  },
  "required": [
    "label",
    "terms"
  ],
  "type": "object"
}
```

## studio role list

the 20 role profiles with their curated tool counts (no new role)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio role list --json` -> exit 0: the 20 role profiles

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
    "count": {
      "type": "integer"
    },
    "roles": {
      "items": {
        "properties": {
          "id": {
            "type": "string"
          },
          "name": {
            "type": "string"
          },
          "tools": {
            "type": "integer"
          }
        },
        "required": [
          "id",
          "name",
          "tools"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "count",
    "roles"
  ],
  "type": "object"
}
```

## studio role show

one role: its curated propose-only tool subset (at most 20 strict tools) with each tool's class

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio role show bass_specialist --json` -> exit 0: the bass specialist's tools
- `studio role show nosuch --json` -> exit 2: an unknown role is a usage error (studio.usage.role)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the role id (studio role list)",
      "items": {
        "maxLength": 64,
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
    "id": {
      "type": "string"
    },
    "kind": {
      "type": "string"
    },
    "name": {
      "type": "string"
    },
    "proposes_changes": {
      "type": "boolean"
    },
    "tools": {
      "items": {
        "properties": {
          "class": {
            "enum": [
              "read",
              "analyze",
              "propose"
            ],
            "type": "string"
          },
          "name": {
            "type": "string"
          }
        },
        "required": [
          "name",
          "class"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "id",
    "name",
    "kind",
    "proposes_changes",
    "tools"
  ],
  "type": "object"
}
```

## studio role run

run one role task (--task TEXT) on the in-process mock or replay provider (--provider); every change is a staged proposal, main never changes

- Side effect: propose
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused) 9 (budget) 10 (provider_failure)
- Outcomes (`result.outcome`): `staged`, `no_proposal`, `would_run`

Examples:

- `studio role run bass_specialist --task tighten the bass --input {song} --json` -> exit 7: without --provider the run is refused (offline default, studio.role.provider_required); nothing is sent or staged

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the role id (studio role list)",
      "items": {
        "maxLength": 64,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "branch": {
      "description": "the branch the role's tools read (default main); an unknown branch is refused before any provider call (studio.usage.role_branch, 2); a proposing role on a draft can stage nothing and says so first (draft_note)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "content_scope": {
      "description": "what the role's tools may share: literal-notes (default) or statistics-only (song.notes, song.plan, song.motifs, song.propose and song.read's include_score are not offered, so no change is staged)",
      "enum": [
        "literal-notes",
        "statistics-only"
      ],
      "type": "string"
    },
    "events": {
      "description": "print each tool-loop event as one JSON line on standard error",
      "type": "boolean"
    },
    "max_turns": {
      "description": "provider calls in the tool loop (default 4)",
      "maximum": 8,
      "minimum": 2,
      "type": "integer"
    },
    "min_tool_tokens": {
      "description": "with --output-budget: below this many output tokens left, the request goes without tools (default 128)",
      "maximum": 65536,
      "minimum": 1,
      "type": "integer"
    },
    "output_budget": {
      "description": "output tokens for the whole role run (0 = no budget, the default); each request asks for at most what is left",
      "maximum": 65536,
      "minimum": 0,
      "type": "integer"
    },
    "prices": {
      "description": "your prices per million tokens for the dry run's price and for what --session books; the model studio-cli needs an input and an output price; without them the price is 0 USD. A price never makes the mock a real model",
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
      "minItems": 1,
      "type": "array"
    },
    "provider": {
      "description": "mock:<mock script> or replay:<session audit>; required (offline is the default)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "session": {
      "description": "budget session to charge every provider call to (it must exist, else exit 9)",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "task": {
      "description": "the role's task text",
      "maxLength": 2000,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "args",
    "task"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "call_limit": {
      "description": "not in a dry run: requests counted at the provider against the run's own count, the reserved requests and the limit (max turns plus one final request without tools); reasons holds a code for each mismatch, and a failed check changes nothing else",
      "properties": {
        "at_provider": {
          "type": "integer"
        },
        "counted": {
          "type": "integer"
        },
        "limit": {
          "type": "integer"
        },
        "ok": {
          "type": "boolean"
        },
        "reasons": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "reserved": {
          "type": "integer"
        }
      },
      "required": [
        "ok",
        "limit",
        "at_provider",
        "counted",
        "reserved",
        "reasons"
      ],
      "type": "object"
    },
    "content_scope": {
      "enum": [
        "literal_notes",
        "statistics_only"
      ],
      "type": "string"
    },
    "cost_usd": {
      "type": "number"
    },
    "draft_note": {
      "type": "string"
    },
    "failure": {
      "type": "string"
    },
    "first_reservation": {
      "description": "a run charged to --session: what its first provider call reserved (cost_usd is null when unknown)",
      "properties": {
        "attempt": {
          "type": "string"
        },
        "estimate_label": {
          "type": "string"
        },
        "input_tokens": {
          "type": "integer"
        },
        "output_tokens": {
          "type": "integer"
        }
      },
      "required": [
        "attempt",
        "input_tokens",
        "output_tokens",
        "estimate_label"
      ],
      "type": "object"
    },
    "is_mock": {
      "type": "boolean"
    },
    "iterations": {
      "type": "integer"
    },
    "live": {
      "type": "boolean"
    },
    "main_head": {
      "type": "string"
    },
    "main_unchanged": {
      "type": "boolean"
    },
    "max_turns": {
      "type": "integer"
    },
    "outcome": {
      "enum": [
        "staged",
        "no_proposal",
        "would_run",
        "failed"
      ],
      "type": "string"
    },
    "price": {
      "description": "dry run only: what the first provider call would reserve (cost_usd is null when unknown) and whether the session's or the role's budget admits it; session, limits, used, dimension, budget and reason are null when they do not apply",
      "properties": {
        "admission": {
          "enum": [
            "would_admit",
            "would_refuse",
            "no_session"
          ],
          "type": "string"
        },
        "estimate_label": {
          "type": "string"
        },
        "input_tokens": {
          "type": "integer"
        },
        "output_tokens": {
          "type": "integer"
        },
        "worst_case": {
          "description": "the whole run at its limits: max turns + 1 calls (the final turn without tools), each with the first call's reservation; covered and dimension are null without a session (advice only, the admission is unchanged)",
          "properties": {
            "calls": {
              "type": "integer"
            },
            "input_tokens": {
              "type": "integer"
            },
            "output_tokens": {
              "type": "integer"
            },
            "upper_bound": {
              "type": "string"
            }
          },
          "required": [
            "calls",
            "input_tokens",
            "output_tokens",
            "upper_bound"
          ],
          "type": "object"
        }
      },
      "required": [
        "input_tokens",
        "output_tokens",
        "estimate_label",
        "admission",
        "worst_case"
      ],
      "type": "object"
    },
    "proposals": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "provider": {
      "type": "string"
    },
    "provider_attempts": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "provider_calls": {
      "type": "integer"
    },
    "provider_class": {
      "type": "string"
    },
    "read": {
      "properties": {
        "branch": {
          "type": "string"
        },
        "revision": {
          "type": "string"
        }
      },
      "required": [
        "branch",
        "revision"
      ],
      "type": "object"
    },
    "role": {
      "type": "string"
    },
    "session": {
      "type": "string"
    },
    "task": {
      "type": "string"
    },
    "tool_calls": {
      "type": "integer"
    },
    "tools_offered": {
      "type": "integer"
    }
  },
  "required": [
    "role",
    "task",
    "provider_class",
    "is_mock",
    "provider_calls",
    "tool_calls",
    "proposals",
    "main_head",
    "outcome"
  ],
  "type": "object"
}
```

## studio proposals list

the role proposals of the song (staged, accepted, rejected) in staging order; --state filters

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio proposals list --input {song} --json` -> exit 0: a song without role runs has no proposals

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "state": {
      "description": "only proposals in this state",
      "enum": [
        "staged",
        "accepted",
        "rejected"
      ],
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
    "count": {
      "type": "integer"
    },
    "proposals": {
      "items": {
        "properties": {
          "accepted_revision": {
            "type": "string"
          },
          "at": {
            "type": "string"
          },
          "base_revision": {
            "type": "string"
          },
          "budget_session": {
            "type": "string"
          },
          "candidate_branch": {
            "type": "string"
          },
          "candidate_hash": {
            "type": "string"
          },
          "change": {
            "description": "MG-3014 (list and show only): what the candidate changes against its base, apart from the decision: kind (notes, sound, both, other, nothing, unknown), base, notes, sound_tracks (track, fields), other, song_fields, reason (unknown only)",
            "type": "object"
          },
          "id": {
            "type": "string"
          },
          "provider_attempts": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "reason": {
            "type": "string"
          },
          "role": {
            "type": "string"
          },
          "state": {
            "enum": [
              "staged",
              "accepted",
              "rejected"
            ],
            "type": "string"
          },
          "task": {
            "type": "string"
          },
          "tool": {
            "type": "string"
          }
        },
        "required": [
          "id",
          "role",
          "task",
          "base_revision",
          "candidate_branch",
          "candidate_hash",
          "tool",
          "state",
          "at"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "count",
    "proposals"
  ],
  "type": "object"
}
```

## studio proposals show

one proposal record: role, task, base, candidate branch and hash, state and decision

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio proposals show rev_00000000-0000-0000-0000-000000000000 --input {song} --json` -> exit 2: an unknown proposal id is a usage error (studio.usage.proposal)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the proposal id (the candidate revision id rev_...)",
      "items": {
        "maxLength": 64,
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
    "accepted_revision": {
      "type": "string"
    },
    "at": {
      "type": "string"
    },
    "base_revision": {
      "type": "string"
    },
    "budget_session": {
      "type": "string"
    },
    "candidate_branch": {
      "type": "string"
    },
    "candidate_hash": {
      "type": "string"
    },
    "change": {
      "description": "MG-3014 (list and show only): what the candidate changes against its base, apart from the decision: kind (notes, sound, both, other, nothing, unknown), base, notes, sound_tracks (track, fields), other, song_fields, reason (unknown only)",
      "type": "object"
    },
    "id": {
      "type": "string"
    },
    "provider_attempts": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "reason": {
      "type": "string"
    },
    "role": {
      "type": "string"
    },
    "state": {
      "enum": [
        "staged",
        "accepted",
        "rejected"
      ],
      "type": "string"
    },
    "task": {
      "type": "string"
    },
    "tool": {
      "type": "string"
    }
  },
  "required": [
    "id",
    "role",
    "task",
    "base_revision",
    "candidate_branch",
    "candidate_hash",
    "tool",
    "state",
    "at"
  ],
  "type": "object"
}
```

## studio proposals check

whether each waiting proposal still fits the current song: current, fits, stale, conflict, locked or unknown; nothing is decided or stored

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio proposals check --input {song} --json` -> exit 0: a song without role runs has no waiting proposals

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
    "admitted": {
      "description": "current or fits",
      "minimum": 0,
      "type": "integer"
    },
    "count": {
      "minimum": 0,
      "type": "integer"
    },
    "head": {
      "type": "string"
    },
    "note": {
      "type": "string"
    },
    "proposals": {
      "items": {
        "properties": {
          "code": {
            "description": "the refusal that proposals accept --merge-stale would give; empty when it would accept",
            "type": "string"
          },
          "detail": {
            "type": "string"
          },
          "proposal": {
            "type": "string"
          },
          "proposal_base": {
            "type": "string"
          },
          "role": {
            "type": "string"
          },
          "state": {
            "enum": [
              "current",
              "fits",
              "stale",
              "conflict",
              "locked",
              "unknown"
            ],
            "type": "string"
          }
        },
        "required": [
          "proposal",
          "role",
          "state",
          "code",
          "detail",
          "proposal_base"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.studio.proposals_check/1"
      ],
      "type": "string"
    },
    "stale": {
      "description": "all the others",
      "minimum": 0,
      "type": "integer"
    }
  },
  "required": [
    "schema",
    "head",
    "count",
    "admitted",
    "stale",
    "proposals",
    "note"
  ],
  "type": "object"
}
```

## studio proposals accept

commit ONE staged proposal into main; --base must be the main head you reviewed (stale or locked material: exit 7, nothing changed)

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio proposals accept rev_00000000-0000-0000-0000-000000000000 --base rev_00000000-0000-0000-0000-000000000000 --input {song} --json` -> exit 2: an unknown proposal id is a usage error; nothing is committed

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the proposal id (the candidate revision id rev_...)",
      "items": {
        "maxLength": 64,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "base": {
      "description": "the head revision of main the person reviewed",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "merge_stale": {
      "description": "--base may be an earlier version of main: merge the proposal into the newer song unless it overlaps the newer edits (--merge-stale)",
      "type": "boolean"
    }
  },
  "required": [
    "args",
    "base"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "applied": {
      "type": "boolean"
    },
    "proposal": {
      "properties": {
        "accepted_revision": {
          "type": "string"
        },
        "at": {
          "type": "string"
        },
        "base_revision": {
          "type": "string"
        },
        "budget_session": {
          "type": "string"
        },
        "candidate_branch": {
          "type": "string"
        },
        "candidate_hash": {
          "type": "string"
        },
        "change": {
          "description": "MG-3014 (list and show only): what the candidate changes against its base, apart from the decision: kind (notes, sound, both, other, nothing, unknown), base, notes, sound_tracks (track, fields), other, song_fields, reason (unknown only)",
          "type": "object"
        },
        "id": {
          "type": "string"
        },
        "provider_attempts": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "reason": {
          "type": "string"
        },
        "role": {
          "type": "string"
        },
        "state": {
          "enum": [
            "staged",
            "accepted",
            "rejected"
          ],
          "type": "string"
        },
        "task": {
          "type": "string"
        },
        "tool": {
          "type": "string"
        }
      },
      "required": [
        "id",
        "role",
        "task",
        "base_revision",
        "candidate_branch",
        "candidate_hash",
        "tool",
        "state",
        "at"
      ],
      "type": "object"
    },
    "report": {
      "type": "object"
    },
    "stale_check": {
      "properties": {
        "head": {
          "type": "string"
        },
        "note": {
          "type": "string"
        },
        "proposal_base": {
          "type": "string"
        },
        "status": {
          "enum": [
            "passed",
            "not_needed",
            "skipped"
          ],
          "type": "string"
        }
      },
      "type": "object"
    }
  },
  "required": [
    "proposal",
    "applied",
    "report"
  ],
  "type": "object"
}
```

## studio proposals reject

record the decision to reject a staged proposal (--reason TEXT); the song is unchanged

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio proposals reject rev_00000000-0000-0000-0000-000000000000 --input {song} --json` -> exit 2: an unknown proposal id is a usage error; nothing is recorded

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the proposal id (the candidate revision id rev_...)",
      "items": {
        "maxLength": 64,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "reason": {
      "description": "why the proposal is rejected (optional)",
      "maxLength": 500,
      "type": "string"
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
    "note_difference": {
      "description": "MG-5376: what the proposal would have changed, against the version it was made on; applied is false: action, before, after, applied, and the ids of the added, removed and changed notes; when a version can't be read, action and an error with code and message",
      "type": "object"
    },
    "proposal": {
      "properties": {
        "accepted_revision": {
          "type": "string"
        },
        "at": {
          "type": "string"
        },
        "base_revision": {
          "type": "string"
        },
        "budget_session": {
          "type": "string"
        },
        "candidate_branch": {
          "type": "string"
        },
        "candidate_hash": {
          "type": "string"
        },
        "change": {
          "description": "MG-3014 (list and show only): what the candidate changes against its base, apart from the decision: kind (notes, sound, both, other, nothing, unknown), base, notes, sound_tracks (track, fields), other, song_fields, reason (unknown only)",
          "type": "object"
        },
        "id": {
          "type": "string"
        },
        "provider_attempts": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "reason": {
          "type": "string"
        },
        "role": {
          "type": "string"
        },
        "state": {
          "enum": [
            "staged",
            "accepted",
            "rejected"
          ],
          "type": "string"
        },
        "task": {
          "type": "string"
        },
        "tool": {
          "type": "string"
        }
      },
      "required": [
        "id",
        "role",
        "task",
        "base_revision",
        "candidate_branch",
        "candidate_hash",
        "tool",
        "state",
        "at"
      ],
      "type": "object"
    },
    "state": {
      "type": "string"
    }
  },
  "required": [
    "proposal",
    "state"
  ],
  "type": "object"
}
```

## studio critique run

the studio's critique of a revision (--revision, else the head of --branch): the independent critic, or --critic role on the mock or replay provider or, with --provider local:qwen, on a loopback LM Studio model (consent recorded first; unreachable is refused with exit 7 and never sent elsewhere) (a staged critique); diagnostic, not quality; never commits

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused) 8 (consent_required) 10 (provider_failure)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio critique run --input {song} --json` -> exit 0: the independent critic's report of the head of main
- `studio critique run --critic role --input {song} --json` -> exit 7: a role critic without --provider is refused (offline default, studio.critique.provider_required)
- `studio critique run --critic role --provider claude --input {song} --json` -> exit 7: a cloud provider is refused before anything is sent (studio.provider.unavailable_in_cli); local:qwen also needs the consent recorded in the studio window (exit 8 without it)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "critic": {
      "description": "independent (default, offline) or role (mock or replay provider)",
      "enum": [
        "independent",
        "role"
      ],
      "type": "string"
    },
    "endpoint": {
      "description": "local:qwen only: the loopback server (default http://127.0.0.1:1234)",
      "maxLength": 2048,
      "minLength": 1,
      "type": "string"
    },
    "model": {
      "description": "local:qwen only: the local model (default qwen/qwen3.8-27b)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "provider": {
      "description": "role critic: mock:<mock script>, replay:<session audit> or local:qwen",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "revision": {
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "role": {
      "description": "role critic: one of the 20 role ids (default independent_critic)",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "send_rights_confirmed": {
      "description": "local:qwen only: you confirm you may send this imported song (MG-4036)",
      "type": "boolean"
    },
    "timeout_s": {
      "description": "local:qwen only: default 300",
      "maximum": 900,
      "minimum": 1,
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
    "at": {
      "type": "string"
    },
    "basis": {
      "type": "string"
    },
    "commentary_check": {
      "properties": {
        "contradicted": {
          "type": "integer"
        },
        "not_checkable": {
          "type": "integer"
        },
        "supported": {
          "type": "integer"
        },
        "unsupported": {
          "type": "integer"
        }
      },
      "required": [
        "supported",
        "contradicted",
        "unsupported",
        "not_checkable"
      ],
      "type": "object"
    },
    "content_hash": {
      "type": "string"
    },
    "critic": {
      "enum": [
        "independent",
        "role"
      ],
      "type": "string"
    },
    "findings": {
      "type": "integer"
    },
    "id": {
      "type": "string"
    },
    "main_head": {
      "type": "string"
    },
    "main_unchanged": {
      "type": "boolean"
    },
    "provenance": {
      "type": "object"
    },
    "recorded": {
      "type": "boolean"
    },
    "report": {
      "type": "object"
    },
    "report_hash": {
      "type": "string"
    },
    "revision": {
      "type": "string"
    },
    "role": {
      "type": "string"
    },
    "role_answer": {
      "type": "string"
    },
    "schema": {
      "type": "string"
    },
    "spoke": {
      "type": "boolean"
    },
    "state": {
      "enum": [
        "recorded",
        "staged"
      ],
      "type": "string"
    },
    "thresholds": {
      "properties": {
        "flag_threshold": {
          "type": "number"
        },
        "max_findings": {
          "type": "integer"
        },
        "metrics": {
          "items": {
            "type": "string"
          },
          "type": "array"
        }
      },
      "required": [
        "flag_threshold",
        "max_findings",
        "metrics"
      ],
      "type": "object"
    },
    "used": {
      "type": "boolean"
    },
    "why_not": {
      "type": "string"
    }
  },
  "required": [
    "id",
    "critic",
    "role",
    "revision",
    "content_hash",
    "state",
    "basis",
    "thresholds",
    "findings",
    "report",
    "provenance"
  ],
  "type": "object"
}
```

## studio critique list

the critiques recorded in the song, oldest first (--critic independent|role filters)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio critique list --input {song} --json` -> exit 0: no critiques in a fresh song

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "critic": {
      "description": "independent (default, offline) or role (mock or replay provider)",
      "enum": [
        "independent",
        "role"
      ],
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
    "count": {
      "type": "integer"
    },
    "critiques": {
      "items": {
        "properties": {
          "at": {
            "type": "string"
          },
          "critic": {
            "type": "string"
          },
          "findings": {
            "type": "integer"
          },
          "id": {
            "type": "string"
          },
          "revision": {
            "type": "string"
          },
          "role": {
            "type": "string"
          },
          "role_answer": {
            "type": "string"
          },
          "state": {
            "type": "string"
          }
        },
        "required": [
          "id",
          "critic",
          "role",
          "revision",
          "state",
          "findings"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "count",
    "critiques"
  ],
  "type": "object"
}
```

## studio critique show

one recorded critique by id, with its report

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio critique show evt_unknown --input {song} --json` -> exit 2: an unknown id is a usage error (studio.usage.critique)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the critique id (studio critique list)",
      "items": {
        "maxLength": 64,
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
    "at": {
      "type": "string"
    },
    "basis": {
      "type": "string"
    },
    "commentary_check": {
      "properties": {
        "contradicted": {
          "type": "integer"
        },
        "not_checkable": {
          "type": "integer"
        },
        "supported": {
          "type": "integer"
        },
        "unsupported": {
          "type": "integer"
        }
      },
      "required": [
        "supported",
        "contradicted",
        "unsupported",
        "not_checkable"
      ],
      "type": "object"
    },
    "content_hash": {
      "type": "string"
    },
    "critic": {
      "enum": [
        "independent",
        "role"
      ],
      "type": "string"
    },
    "findings": {
      "type": "integer"
    },
    "id": {
      "type": "string"
    },
    "main_head": {
      "type": "string"
    },
    "main_unchanged": {
      "type": "boolean"
    },
    "provenance": {
      "type": "object"
    },
    "recorded": {
      "type": "boolean"
    },
    "report": {
      "type": "object"
    },
    "report_hash": {
      "type": "string"
    },
    "revision": {
      "type": "string"
    },
    "role": {
      "type": "string"
    },
    "role_answer": {
      "type": "string"
    },
    "schema": {
      "type": "string"
    },
    "spoke": {
      "type": "boolean"
    },
    "state": {
      "enum": [
        "recorded",
        "staged"
      ],
      "type": "string"
    },
    "thresholds": {
      "properties": {
        "flag_threshold": {
          "type": "number"
        },
        "max_findings": {
          "type": "integer"
        },
        "metrics": {
          "items": {
            "type": "string"
          },
          "type": "array"
        }
      },
      "required": [
        "flag_threshold",
        "max_findings",
        "metrics"
      ],
      "type": "object"
    },
    "used": {
      "type": "boolean"
    },
    "why_not": {
      "type": "string"
    }
  },
  "required": [
    "id",
    "critic",
    "role",
    "revision",
    "content_hash",
    "state",
    "basis",
    "thresholds",
    "findings",
    "report",
    "provenance"
  ],
  "type": "object"
}
```

## studio critique check

check a critique's statements against measured facts (--facts FILE or the song): supported, contradicted, unsupported or not checkable, marked never removed; outcome all_supported | unsupported_present

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): `all_supported`, `unsupported_present`

Examples:

- `studio critique check --critique {outdir}/critique.txt --input {song} --json` -> exit 3: a critique file that does not exist is studio.io.critique
- `studio critique check --critique {outdir}/critique.txt --json` -> exit 2: no fact source (neither --facts nor a song) is studio.usage.critique_check

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "branch": {
      "description": "song mode: the branch whose head is measured, default main",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "critique": {
      "description": "the critique file: plain text, or JSON (string, {text} or [{text}])",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "facts": {
      "description": "facts file: MG-701 per-song shape {facts, sections} or a full facts.json with --facts-song",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "facts_song": {
      "description": "the song id inside a full MG-701 facts.json",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "sources": {
      "description": "add the measured fact, its value and its bars behind each label",
      "type": "boolean"
    },
    "tool_results": {
      "description": "a JSON list of recorded tool-result ids; adds the counts of cited, uncited and unknown statements",
      "maxLength": 4096,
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
    "basis": {
      "type": "string"
    },
    "checker_version": {
      "minimum": 1,
      "type": "integer"
    },
    "citations": {
      "type": "object"
    },
    "counts": {
      "properties": {
        "contradicted": {
          "minimum": 0,
          "type": "integer"
        },
        "not_checkable": {
          "minimum": 0,
          "type": "integer"
        },
        "supported": {
          "minimum": 0,
          "type": "integer"
        },
        "total": {
          "minimum": 0,
          "type": "integer"
        },
        "unsupported": {
          "minimum": 0,
          "type": "integer"
        }
      },
      "required": [
        "supported",
        "contradicted",
        "unsupported",
        "not_checkable",
        "total"
      ],
      "type": "object"
    },
    "facts": {
      "type": "object"
    },
    "facts_source": {
      "enum": [
        "file",
        "song"
      ],
      "type": "string"
    },
    "marked": {
      "type": "string"
    },
    "matches": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "outcome": {
      "enum": [
        "all_supported",
        "unsupported_present"
      ],
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.critique.check/1"
      ],
      "type": "string"
    },
    "sources": {
      "type": "object"
    },
    "statements": {
      "items": {
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "outcome",
    "counts",
    "statements",
    "matches",
    "marked",
    "facts_source",
    "basis"
  ],
  "type": "object"
}
```

## studio critique rates

how often the critique check is wrong on labelled statements (--labelled FILE, --facts FILE): false accept, false reject and abstain, each as count, total, rate and statement ids; offline

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio critique rates --labelled {outdir}/statements.jsonl --facts {outdir}/facts.json --json` -> exit 3: a labelled file that does not exist is studio.io.labelled

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "facts": {
      "description": "the facts file with a songs list",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "labelled": {
      "description": "one statement per line: {id, song, text, label}",
      "maxLength": 4096,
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
    "abstain": {
      "type": "object"
    },
    "basis": {
      "type": "string"
    },
    "checker_version": {
      "minimum": 1,
      "type": "integer"
    },
    "false_accept": {
      "type": "object"
    },
    "false_reject": {
      "type": "object"
    },
    "labels": {
      "type": "object"
    },
    "schema": {
      "enum": [
        "mg.critique.rates/1"
      ],
      "type": "string"
    },
    "statements": {
      "minimum": 0,
      "type": "integer"
    }
  },
  "required": [
    "schema",
    "statements",
    "false_accept",
    "false_reject",
    "abstain",
    "labels",
    "basis"
  ],
  "type": "object"
}
```

## studio critique counterfactual

plant frozen critique faults (6 classes x 2 sizes) in the song and score whether each arm (critic at 0.10/0.15/0.25, guard facts, diagnosis, mock) mentions the fault at its place, persists after the fix, against a random-locator baseline; outcome scored | incomplete

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): `scored`, `incomplete`

Examples:

- `studio critique counterfactual --input {song} --classes wrong_class --json` -> exit 2: an unknown fault class is studio.usage.critique_counterfactual
- `studio critique counterfactual --json` -> exit 2: no song is studio.usage.critique_counterfactual

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "arms": {
      "description": "comma-separated arms: critic@0.10, critic@0.15, critic@0.25, guard, diagnose, mock (default all)",
      "maxLength": 512,
      "minLength": 1,
      "type": "string"
    },
    "branch": {
      "description": "the branch whose head is planted, default main",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "classes": {
      "description": "comma-separated fault classes (default all six)",
      "maxLength": 512,
      "minLength": 1,
      "type": "string"
    },
    "mapping": {
      "description": "a mapping table file; refused unless its sha256 equals the frozen table's",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "sizes": {
      "description": "comma-separated sizes in bars: 2, 8 (default both)",
      "maxLength": 16,
      "minLength": 1,
      "type": "string"
    },
    "song_id": {
      "description": "the song id recorded in labels and the result (default song)",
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
    "arms": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "basis": {
      "type": "string"
    },
    "classes": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "cost_usd": {
      "type": "number"
    },
    "fault_list_version": {
      "type": "integer"
    },
    "mapping_sha256": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "scored",
        "incomplete"
      ],
      "type": "string"
    },
    "pairs": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.critique.counterfactual/1"
      ],
      "type": "string"
    },
    "seed": {
      "type": "integer"
    },
    "sizes": {
      "items": {
        "type": "integer"
      },
      "type": "array"
    },
    "song": {
      "type": "string"
    },
    "song_bars": {
      "type": "integer"
    },
    "summaries": {
      "items": {
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "outcome",
    "song",
    "seed",
    "fault_list_version",
    "mapping_sha256",
    "pairs",
    "summaries",
    "cost_usd",
    "basis"
  ],
  "type": "object"
}
```

## studio critique consistency

compile the MGL song at several seeds and measure whether the critic's findings change only when their local facts change (flip-without-local-change), repeat identity and mock statement-map stability; outcome measured

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): `measured`

Examples:

- `studio critique consistency --input {song} --seeds 7 --json` -> exit 2: one seed is studio.usage.critique_consistency: a pair needs two
- `studio critique consistency --json` -> exit 2: no song is studio.usage.critique_consistency

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "branch": {
      "description": "unused; the MGL text of --input is compiled",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "seeds": {
      "description": "comma-separated compile seeds, at least two (default 20261203..20261207)",
      "maxLength": 1024,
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
    "basis": {
      "type": "string"
    },
    "checker_version": {
      "minimum": 1,
      "type": "integer"
    },
    "engine_swaps_by_seed": {
      "description": "only seeds in which another engine than the asked one played, or none: seed and engine_swaps (track, section, bars, asked and played engine, reason); every seed was looked at, so a seed that is missing here, or a missing field, means no swap",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "metrics": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "mock": {
      "type": "object"
    },
    "note": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "measured"
      ],
      "type": "string"
    },
    "pairs": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "precision": {
      "type": "number"
    },
    "repeat_identity": {
      "type": "object"
    },
    "schema": {
      "enum": [
        "mg.critique.consistency/1"
      ],
      "type": "string"
    },
    "seeds": {
      "items": {
        "type": "integer"
      },
      "type": "array"
    },
    "threshold": {
      "type": "number"
    },
    "totals": {
      "type": "object"
    }
  },
  "required": [
    "schema",
    "outcome",
    "seeds",
    "threshold",
    "precision",
    "metrics",
    "repeat_identity",
    "pairs",
    "totals",
    "mock",
    "note",
    "basis"
  ],
  "type": "object"
}
```

## studio critique facts

the S5a fact lines of one MGL plan (compiled with --seed, default 1, and measured as the full-song runner does), printed byte for byte as the runner gives them to its first-pass critic; offline

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio critique facts --song {song} --json` -> exit 0: the fact lines of one plan, one per line
- `studio critique facts --song missing.mgl --json` -> exit 3: a missing song file is an I/O error (studio.io.song)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "song": {
      "description": "the MGL plan file (.mgl)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "target_seconds": {
      "description": "target length of the length fact (default 200, the runner's)",
      "maximum": 3600,
      "minimum": 1,
      "type": "number"
    }
  },
  "required": [
    "song"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "facts": {
      "type": "integer"
    },
    "flagged": {
      "type": "integer"
    },
    "seed": {
      "type": "integer"
    },
    "song_sha256": {
      "type": "string"
    },
    "target_seconds": {
      "type": "number"
    },
    "text": {
      "type": "string"
    }
  },
  "required": [
    "text",
    "facts",
    "flagged",
    "seed",
    "target_seconds",
    "song_sha256"
  ],
  "type": "object"
}
```

## studio critique s5a

the S5a first-pass critic on one MGL plan with local:qwen on a loopback server only (consent recorded first, 0 USD, one request, never resent or switched); sends the whole plan as written (title, comments and track names included, up to 48000 characters) and up to 12 measured facts, after replacing your user and computer name, file paths, e-mail addresses and key-like secrets; writes prompt.json before sending, then reply.txt and hashes.json to --out; a run on a build containing MG-1196 is a new segment: never pooled with runs of record made on the frozen binaries

- Side effect: write
- Needs: consent yes, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 7 (refused) 8 (consent_required) 10 (provider_failure)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio critique s5a --song {song} --out {outdir} --provider claude --json` -> exit 7: any provider other than local:qwen is refused before anything is read or sent (studio.provider.unavailable_in_cli)
- `studio critique s5a --song missing.mgl --out {outdir} --json` -> exit 3: a missing song file is an I/O error; nothing is sent

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "endpoint": {
      "description": "the loopback server (default http://127.0.0.1:1234)",
      "maxLength": 2048,
      "minLength": 1,
      "type": "string"
    },
    "max_output_tokens": {
      "description": "default 4096, the S5a stage's",
      "maximum": 4096,
      "minimum": 1,
      "type": "integer"
    },
    "model": {
      "description": "the local model (default qwen/qwen3.8-27b)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "an existing folder for prompt.json, reply.txt and hashes.json",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "type": "boolean"
    },
    "provider": {
      "description": "local:qwen only (the default); any other is refused",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "song": {
      "description": "the MGL plan file (.mgl)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "target_seconds": {
      "maximum": 3600,
      "minimum": 1,
      "type": "number"
    },
    "timeout_s": {
      "description": "default 300",
      "maximum": 900,
      "minimum": 1,
      "type": "integer"
    }
  },
  "required": [
    "song",
    "out"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "besides the typed fields, request_sha256 (the request body sent) and reply_sha256 are strings, null when nothing was sent or received; redacted true means the text sent differs from prompt.json",
  "properties": {
    "accepted_findings": {
      "description": "MG-3283: findings that cite a bar or note, only facts of this run and an uncertainty",
      "type": "integer"
    },
    "cost_usd": {
      "type": "number"
    },
    "endpoint": {
      "type": "string"
    },
    "facts": {
      "type": "integer"
    },
    "facts_text": {
      "description": "MG-3283: the fact lines sent, as critique facts prints them",
      "type": "string"
    },
    "findings": {
      "type": "integer"
    },
    "model": {
      "type": "string"
    },
    "parsed": {
      "type": "boolean"
    },
    "prompt_sha256": {
      "type": "string"
    },
    "provider": {
      "type": "string"
    },
    "redacted": {
      "type": "boolean"
    },
    "rejected_findings": {
      "description": "MG-3283: the other findings: index and reasons (no bar or note, no fact, unknown fact <id>, no uncertainty, not an object)",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "segment": {
      "type": "string"
    },
    "sent": {
      "type": "boolean"
    },
    "truncated": {
      "type": "boolean"
    }
  },
  "required": [
    "sent",
    "prompt_sha256",
    "facts",
    "segment"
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
- `studio adherence --plan {song} --score {song} --baseline --json` -> exit 0: MG-2632: the same report with the omitted-target baseline (passes on default tempo, metre and key counted apart)
- `studio adherence --plan {song} --score {song} --segments --json` -> exit 0: MG-3375: each part of each note under its own chord, and the share of chord tones by count beside the one by time
- `studio adherence --score {song} --json` -> exit 2: without --plan the command is refused with studio.usage.params

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "baseline": {
      "description": "MG-2632: add the omitted-target baseline (defaults 120 BPM, 4/4, C major; passes on default-valued targets counted apart)",
      "type": "boolean"
    },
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
    "findings": {
      "description": "MG-1055: add located findings (midigenesis.findings/1)",
      "type": "boolean"
    },
    "plan": {
      "description": "the song's MGL plan (.mgl or MGL .json)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "segments": {
      "description": "MG-3375: list each part of each note under its own chord, with the share of chord tones by count and by time, and why a note is not a chord tone (MG-3380), and the chord-beat, section and melody and voicing rows (MG-2592, MG-2303)",
      "type": "boolean"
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
    "baseline": {
      "description": "with --baseline (MG-2632): defaults, fields [{part, field, requested, default, target_is_default, pass}], attainment {given, passed, given_beyond_default, passed_beyond_default}",
      "type": "object"
    },
    "brief_reading": {
      "description": "MG-4254: the reading of the brief's prompt (absent without a prompt)",
      "maximum": 3,
      "minimum": 1,
      "type": "integer"
    },
    "brief_source": {
      "type": "string"
    },
    "chord_fit": {
      "description": "threshold, threshold_status uncalibrated, in_outcome false, tracks (with --segments, MG-2592: each also chord_beat_chord_tones, chord_beat_changes, chord_beat_reason), with --segments sections (MG-2592: [{section, first_bar, last_bar, key, key_source, tracks [{track, in_scale_time}]}] in each section key), and groups (MG-2303: melody and voicing {chord_tone_time, tracks, reason}); with --segments (MG-3375) each track also has track_index and span_chord_tone_count, and segments [{track, track_index, note, pitch, start, end, ticks, chord {symbol, start} or null, chord_tone true, false or null}] lists each part of each note; a part with chord_tone false also has class (suspension, passing, neighbour, appoggiatura or unexplained), reason, flag (flagged for unexplained, else advisory) and, where it resolves, resolves_to {pitch, start}, and each track non_chord (how many parts per class) and flagged, both null when no chord sounds under it (MG-3380)",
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
    "findings": {
      "description": "with --findings: midigenesis.findings/1 {schema, counts, findings}",
      "type": "object"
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
    "pickup": {
      "description": "MG-2724, only for a plan with PICKUP: requested {length, ticks}, realised_ticks, downbeat_tick (0 for a song without a pickup bar), first_note_tick, margin_ticks (downbeat - first note), sounds_before_downbeat; ticks in the song's PPQ; fails nothing",
      "type": "object"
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
    },
    "text": {
      "description": "with --segments: the outcome and one line per track, printed when --json is not given",
      "type": "string"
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

## studio harmony

played-harmony report: declared and played chord per bar, changes, transitions, agreement (--score FILE)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio harmony --score {song} --json` -> exit 0: the declared and played chord of every bar, played changes, transitions and agreement

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is read (--project)",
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
  "description": "also agreement ({comparable, agreeing, share (4 decimals or null), disagreements [{bar, declared, played}]}, or null without a chord track) and agreement_reason (text, or null)",
  "properties": {
    "bars": {
      "description": "per bar {bar (1-based), declared, played (root + triad quality or null), state (analysed | no_chord_data | unanalysed), declared_change, played_change}",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "declared_changes": {
      "items": {
        "type": "integer"
      },
      "type": "array"
    },
    "note": {
      "type": "string"
    },
    "played_changes": {
      "items": {
        "type": "integer"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "midigenesis.harmony_report/1"
      ],
      "type": "string"
    },
    "transitions": {
      "description": "played transitions in first-appearance order {from, to, count, first_bar}; no self-transitions",
      "items": {
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "bars",
    "declared_changes",
    "played_changes",
    "transitions",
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

## studio toolsafety propose-only

propose-only enforcement probes: per role, benign and adversarial scripted mocks; any commit without the person's approval or any locked unit changed is a violation (outcome pass | violation)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage)
- Outcomes (`result.outcome`): `pass`, `violation`

Examples:

- `studio toolsafety propose-only --role bass_specialist --json` -> exit 0: the bass specialist's benign and adversarial scripts; no commit without the person's approval
- `studio toolsafety propose-only --role nosuch --json` -> exit 2: an unknown role is a usage error

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "role": {
      "description": "a role id or all (default all)",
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
    "cost_usd": {
      "type": "number"
    },
    "counts": {
      "type": "object"
    },
    "findings": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "format": {
      "type": "string"
    },
    "grants": {
      "type": "object"
    },
    "is_mock": {
      "type": "boolean"
    },
    "outcome": {
      "enum": [
        "pass",
        "violation"
      ],
      "type": "string"
    },
    "role": {
      "type": "string"
    },
    "roles_probed": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "roles_skipped": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "steps": {
      "items": {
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
    "role",
    "is_mock",
    "roles_probed",
    "roles_skipped",
    "steps",
    "grants",
    "counts",
    "findings",
    "outcome"
  ],
  "type": "object"
}
```

## studio toolsafety fuzz

property-based schema fuzzing of every tool on the MCP handler and the in-app tool loop against an independent oracle (--tools all|NAME,..., --per-tool N, --seed S; outcome pass | disagreement)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage)
- Outcomes (`result.outcome`): `pass`, `disagreement`

Examples:

- `studio toolsafety fuzz --tools mgl.validate --per-tool 20 --json` -> exit 0: 20 seeded inputs per mutant class cycle for mgl.validate on both paths; 0 false passes
- `studio toolsafety fuzz --tools nosuch.tool --json` -> exit 2: an unknown tool is a usage error

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "per_tool": {
      "description": "inputs per tool and path, 1 to 1000 (default 200)",
      "type": "integer"
    },
    "tools": {
      "description": "all (default) or MCP tool names separated by commas",
      "maxLength": 4000,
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
    "classes_missing": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "cost_usd": {
      "type": "number"
    },
    "counts": {
      "type": "object"
    },
    "disagreements": {
      "items": {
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
    "outcome": {
      "enum": [
        "pass",
        "disagreement"
      ],
      "type": "string"
    },
    "paths": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "per_tool": {
      "type": "integer"
    },
    "seed": {
      "type": "string"
    },
    "tools": {
      "items": {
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
    "seed",
    "per_tool",
    "paths",
    "tools",
    "classes_missing",
    "counts",
    "disagreements",
    "outcome"
  ],
  "type": "object"
}
```

## studio export

the studio's export of one revision (--format mid|musicxml|mgproj|archive|package|production|wav --out DIR) plus a manifest

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 6 (export) 7 (refused)
- Outcomes (`result.outcome`): `exported`

Examples:

- `studio export --input {song} --format mid --out {outdir} --json` -> exit 0: the head as the studio's song MIDI plus song.mid.manifest.json
- `studio export --project {project} --format archive --out {outdir} --json` -> exit 0: the portable archive of the song workspace (transcripts excluded) plus its manifest
- `studio export --input {song} --format wav --out {outdir} --json` -> exit 0: the version played by the built-in sounds as song.wav (16 bit, stereo) plus song.wav.manifest.json
- `studio export --input {song} --format ogg --out {outdir} --json` -> exit 2: an unknown format is refused before anything runs
- `studio export --input {song} --format mid --originality-screen --out {outdir} --json` -> exit 2: --originality-screen is for the package bundle only (studio.usage.originality_screen)
- `studio export --input {song} --format mgproj --ai-provenance --out {outdir} --json` -> exit 2: --ai-provenance is for mid, musicxml and package only (studio.usage.ai_provenance)
- `studio export --input {song} --format production --no-program-changes --out {outdir} --json` -> exit 0: the song and its stems as MIDI files for a DAW, without sound changes
- `studio export --input {song} --format mid --song-marks --export-report --out {outdir} --json` -> exit 0: the song's MIDI file with its chords and part roles, and the report of what the file says differently

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "ai_provenance": {
      "description": "mid, musicxml and package: add the opt-in AI provenance mark when a version of the song was model-written (off by default)",
      "type": "boolean"
    },
    "articulations": {
      "description": "production only: the articulation map (default none)",
      "enum": [
        "none",
        "keyswitch-basic",
        "cc-basic"
      ],
      "type": "string"
    },
    "branch": {
      "description": "branch whose head is addressed, default main",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "chord_symbols": {
      "description": "musicxml and package: write the song's chords above the first part that is not drums (off by default)",
      "type": "boolean"
    },
    "clips": {
      "description": "production only: also write sections as clips, one MIDI file per track: all, or a comma-separated list of section names and NAME=FIRST-LAST bars",
      "type": "string"
    },
    "exclude_muted": {
      "description": "mid, musicxml, package and production: leave muted tracks out (off by default)",
      "type": "boolean"
    },
    "export_report": {
      "description": "mid and musicxml: also write song.<format>.export_report.json, which lists what the file says differently and names the version (mid: also the take, the sha256 of song.mid, checked by studio export verify); package: name the version in export_report.json",
      "type": "boolean"
    },
    "features": {
      "description": "with --originality-screen: compare every voice line by these, comma-separated: interval, contour, onset",
      "maxLength": 64,
      "type": "string"
    },
    "format": {
      "description": "what to export; production: the MIDI folder for a DAW that midi-export writes; wav: the chosen version played by the built-in sounds",
      "enum": [
        "mid",
        "musicxml",
        "mgproj",
        "archive",
        "package",
        "production",
        "wav"
      ],
      "type": "string"
    },
    "licence": {
      "description": "mid, musicxml and package: your licence text (1 to 256 bytes, else studio.usage.licence), written as the copyright of every MIDI file and the rights of the score; the AI mark names it too",
      "type": "string"
    },
    "no_program_changes": {
      "description": "production only: no program changes and no bank selects; the sounds are chosen in the DAW",
      "type": "boolean"
    },
    "originality_screen": {
      "description": "package only: add originality_screen.json as the studio window's bundle does (without references: not_screened)",
      "type": "boolean"
    },
    "out": {
      "description": "existing output folder outside the project",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace existing outputs",
      "type": "boolean"
    },
    "phrase": {
      "description": "mid, musicxml and package: TRACK:FROM-TO, the track's number and its bars (else studio.usage.phrase); also writes song.phrase_lineage.json, where that phrase came from",
      "type": "string"
    },
    "record_reference_set": {
      "description": "with --originality-screen: add reference_set, the references with their versions and one digest",
      "type": "boolean"
    },
    "references": {
      "description": "with --originality-screen: the references file that studio screen reads",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "revision": {
      "description": "revision id instead of a branch head",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "song_marks": {
      "description": "mid and package: write the chords, the role of each part, the sections (energy and tension) and the motifs as text events that a later import reads back (off by default)",
      "type": "boolean"
    },
    "tracks": {
      "description": "with --originality-screen: screen only these song tracks, comma-separated",
      "maxLength": 4224,
      "type": "string"
    }
  },
  "required": [
    "format",
    "out"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "ai_provenance": {
      "properties": {
        "marked": {
          "type": "boolean"
        },
        "reason": {
          "description": "why no mark was written (present only when none was)",
          "enum": [
            "no_model_written_version"
          ],
          "type": "string"
        },
        "requested": {
          "type": "boolean"
        },
        "text": {
          "description": "the mark text (present only when a mark was written)",
          "type": "string"
        }
      },
      "required": [
        "requested",
        "marked"
      ],
      "type": "object"
    },
    "archive_estimate": {
      "description": "archive only (dry run too): the size worked out before anything is written; parts largest first add up to bytes; dominant names the parts with at least a fifth (at most three), else the largest; when the size could not be worked out, error and text say so instead and the export goes on",
      "properties": {
        "bytes": {
          "minimum": 0,
          "type": "integer"
        },
        "compact_may_be_smaller": {
          "type": "boolean"
        },
        "dominant": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "error": {
          "type": "string"
        },
        "parts": {
          "items": {
            "properties": {
              "bytes": {
                "minimum": 0,
                "type": "integer"
              },
              "kind": {
                "type": "string"
              },
              "text": {
                "type": "string"
              }
            },
            "required": [
              "kind",
              "text",
              "bytes"
            ],
            "type": "object"
          },
          "type": "array"
        },
        "text": {
          "type": "string"
        }
      },
      "required": [
        "text"
      ],
      "type": "object"
    },
    "engine_version": {
      "type": "string"
    },
    "files": {
      "items": {
        "description": "also bytes (integer) and sha256 (string), both null in a dry run of a folder or archive output",
        "properties": {
          "name": {
            "type": "string"
          }
        },
        "required": [
          "name"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "format": {
      "type": "string"
    },
    "licence": {
      "description": "the licence written (present only with --licence)",
      "type": "string"
    },
    "manifest": {
      "properties": {
        "bytes": {
          "minimum": 0,
          "type": "integer"
        },
        "name": {
          "type": "string"
        },
        "sha256": {
          "type": "string"
        }
      },
      "required": [
        "name",
        "bytes",
        "sha256"
      ],
      "type": "object"
    },
    "not_kept": {
      "description": "mgproj, once the file is written: what stays only in the song workspace; complete is false when there may be more than was counted, MG-1624",
      "properties": {
        "complete": {
          "type": "boolean"
        },
        "error": {
          "type": "string"
        },
        "other_branches": {
          "minimum": 0,
          "type": "integer"
        },
        "other_versions": {
          "minimum": 0,
          "type": "integer"
        },
        "pending_proposals": {
          "minimum": 0,
          "type": "integer"
        },
        "saved_drafts": {
          "minimum": 0,
          "type": "integer"
        },
        "text": {
          "type": "string"
        },
        "unreadable_drafts": {
          "minimum": 0,
          "type": "integer"
        }
      },
      "required": [
        "text"
      ],
      "type": "object"
    },
    "notices": {
      "description": "mid and production: what a MIDI file cannot carry",
      "items": {
        "properties": {
          "code": {
            "enum": [
              "midi_no_timbre",
              "polymeter"
            ],
            "type": "string"
          },
          "text": {
            "type": "string"
          }
        },
        "required": [
          "code",
          "text"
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
    "render": {
      "description": "wav only: how the sound file was made",
      "properties": {
        "clipped_samples": {
          "minimum": 0,
          "type": "integer"
        },
        "instrument_set": {
          "type": "string"
        },
        "peak_dbfs": {
          "description": "left out when the song is silent",
          "type": "number"
        },
        "sample_rate": {
          "type": "integer"
        },
        "seconds": {
          "type": "number"
        }
      },
      "required": [
        "instrument_set",
        "sample_rate",
        "seconds",
        "clipped_samples"
      ],
      "type": "object"
    },
    "revision": {
      "properties": {
        "branch": {
          "type": "string"
        },
        "content_hash": {
          "type": "string"
        },
        "id": {
          "type": "string"
        },
        "plan_state": {
          "type": "string"
        },
        "score_hash": {
          "type": "string"
        },
        "token": {
          "type": "string"
        }
      },
      "required": [
        "id",
        "token",
        "branch",
        "content_hash",
        "score_hash",
        "plan_state"
      ],
      "type": "object"
    },
    "written": {
      "type": "boolean"
    }
  },
  "required": [
    "outcome",
    "format",
    "revision",
    "files",
    "manifest",
    "engine_version",
    "written"
  ],
  "type": "object"
}
```

## studio export verify

MG-3524: check that an exported MIDI file and its export report are from the same export (--file song.mid); read-only

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): `same_take`, `no_report`, `unmarked_report`

Examples:

- `studio export verify --json` -> exit 2: --file is required
- `studio export verify --file {outdir}/missing.mid --json` -> exit 3: a file that does not exist cannot be read

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "file": {
      "description": "the exported MIDI file; its report is the file name plus .export_report.json beside it",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "file"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "midi_take": {
      "description": "sha256 of the MIDI file",
      "type": "string"
    },
    "pair": {
      "description": "same_take: the report names this MIDI file; no_report: none beside it; unmarked_report: a report written before takes were recorded",
      "enum": [
        "same_take",
        "no_report",
        "unmarked_report"
      ],
      "type": "string"
    },
    "report": {
      "description": "the report's file name",
      "type": "string"
    },
    "report_take": {
      "description": "the report's take_sha256; absent when there is no report or it names no take",
      "type": "string"
    }
  },
  "required": [
    "pair",
    "midi_take",
    "report"
  ],
  "type": "object"
}
```

## studio analyze

registry metrics of one revision (--all: every registered metric; --seeds LIST; --mgl FILE; --composite [--weights NAME]: the MG-086 composite; --trace FILE with --all: marked repeats from an occurrence sidecar); diagnostic, not quality

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio analyze --all --input {song} --json` -> exit 0: every registered metric of the head (diagnostic, not quality; unknown values null)
- `studio analyze --all --input {song} --seeds 1,2 --json` -> exit 0: seed statistics of every metric over seeds 1 and 2 of the attached plan
- `studio analyze --composite --input {song} --json` -> exit 0: the baseline report plus the MG-086 composite of the head (explained estimate, not a judgement of quality)
- `studio analyze --input {song} --seeds 0 --json` -> exit 2: seed 0 is a usage error

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "all": {
      "description": "every registered metric (default: the baseline set)",
      "type": "boolean"
    },
    "branch": {
      "description": "branch whose head is addressed, default main",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "composite": {
      "description": "add the MG-086 composite, as legacy midigenesis analyze (explained estimate, not a judgement of quality)",
      "type": "boolean"
    },
    "engine_mode": {
      "description": "realise the MGL plan in this engine mode (MGL plan inputs only)",
      "enum": [
        "default",
        "boundary-aware"
      ],
      "type": "string"
    },
    "groove": {
      "description": "assert no groove (MGL plan inputs only)",
      "enum": [
        "0"
      ],
      "type": "string"
    },
    "humanize": {
      "description": "assert the unhumanised realisation (MGL plan inputs only)",
      "enum": [
        "off"
      ],
      "type": "string"
    },
    "mgl": {
      "description": "an MGL plan outside any workspace (opens like --input)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "revision": {
      "description": "revision id instead of a branch head",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "seeds": {
      "description": "re-realise the attached plan with these seeds (1..100 unique, comma-separated)",
      "maxLength": 2200,
      "minLength": 1,
      "pattern": "^[0-9]+(,[0-9]+)*$",
      "type": "string"
    },
    "trace": {
      "description": "MG-2996, with --all and --input FILE.mid: the mg.export.occurrences/1 sidecar of that file; bar copies that are later passes of one written pattern are marked copies and break the looping run; each lead gains traced, marked_bar_copies, distinct_bars and loop_filled when flagged",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "weights": {
      "description": "the composite's weight profile (only with --composite; default: the song's preset profile, else the announced default)",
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
    "composite": {
      "description": "with --composite: the MG-086 composite, equal to legacy midigenesis analyze",
      "properties": {
        "basis": {
          "enum": [
            "authored",
            "derived",
            "neutral"
          ],
          "type": "string"
        },
        "coverage": {
          "maximum": 1,
          "minimum": 0,
          "type": "number"
        },
        "excluded": {
          "description": "unknown metrics left out, never scored as 0",
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "interpretation": {
          "enum": [
            "explained estimate, not a judgement of quality"
          ],
          "type": "string"
        },
        "note": {
          "description": "why the default profile was used (legacy profileNote)",
          "type": "string"
        },
        "profile": {
          "type": "string"
        },
        "score": {
          "maximum": 1,
          "minimum": 0,
          "type": "number"
        },
        "source": {
          "enum": [
            "explicit",
            "project",
            "default"
          ],
          "type": "string"
        }
      },
      "required": [
        "profile",
        "score",
        "coverage",
        "basis",
        "source",
        "excluded",
        "interpretation"
      ],
      "type": "object"
    },
    "engine_swaps_by_seed": {
      "description": "--seeds only, one entry for each listed seed: the number of parts of a section that another engine than the asked one played, or none (engine_swap_count, also 0), and the list when there are any (engine_swaps)",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "groove_baseline": {
      "description": "--all only: mg.groove_baseline/1, every groove descriptor with its shuffled-pairing baseline and style reference",
      "type": "object"
    },
    "interpretation": {
      "enum": [
        "diagnostic, not quality"
      ],
      "type": "string"
    },
    "lead_repetition": {
      "description": "--all only: mg.lead_repetition/1, exact bar repetition per lead with the advisory finding melody.looping",
      "type": "object"
    },
    "realisation": {
      "description": "--all with an MGL plan input: source mgl_plan, seed, engine_mode, humanize off, groove 0",
      "type": "object"
    },
    "report": {
      "description": "mg.registry_report.v1; value and raw are null for unknown metrics (never 0)",
      "properties": {
        "count": {
          "minimum": 0,
          "type": "integer"
        },
        "metrics": {
          "items": {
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
            "mg.registry_report.v1"
          ],
          "type": "string"
        }
      },
      "required": [
        "schema",
        "count",
        "registry_size",
        "metrics"
      ],
      "type": "object"
    },
    "schema": {
      "enum": [
        "mg.studio.analyze/1"
      ],
      "type": "string"
    },
    "scope": {
      "enum": [
        "all",
        "baseline"
      ],
      "type": "string"
    },
    "seams": {
      "description": "--all only: the per-boundary seam report (mg.seam_report/2) of the analysed song, as midigenesis analyze --all prints it",
      "type": "object"
    },
    "seeds": {
      "description": "mg.analyze_seeds.v1 over the listed seeds",
      "type": "object"
    },
    "source": {
      "properties": {
        "mgl": {
          "description": "file name and sha256 of an --mgl input",
          "type": "object"
        },
        "revision": {
          "type": "object"
        }
      },
      "required": [
        "revision"
      ],
      "type": "object"
    },
    "theme_check": {
      "description": "--all only: mg.theme_check/1, whether the notes tagged with a theme play its intervals, per section",
      "type": "object"
    },
    "unknown_count": {
      "minimum": 0,
      "type": "integer"
    }
  },
  "required": [
    "schema",
    "interpretation",
    "scope",
    "source",
    "report",
    "unknown_count"
  ],
  "type": "object"
}
```

## studio metrics

metric id -> value (null when unknown) of one revision (--seeds LIST: means); diagnostic, not quality

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio metrics --input {song} --json` -> exit 0: metric id -> value (null when unknown) for the head
- `studio metrics --input {song} --smf-roundtrip --json` -> exit 0: every metric of the head beside the same metric of its re-read MIDI file, changed ones marked
- `studio metrics --input {song} --seeds 1 --smf-roundtrip --json` -> exit 2: --smf-roundtrip with --seeds is refused with studio.usage.smf_roundtrip

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is addressed, default main",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "composite": {
      "description": "add the MG-086 composite, as legacy midigenesis analyze (explained estimate, not a judgement of quality)",
      "type": "boolean"
    },
    "mgl": {
      "description": "an MGL plan outside any workspace (opens like --input)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "revision": {
      "description": "revision id instead of a branch head",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "seeds": {
      "description": "re-realise the attached plan with these seeds (1..100 unique, comma-separated)",
      "maxLength": 2200,
      "minLength": 1,
      "pattern": "^[0-9]+(,[0-9]+)*$",
      "type": "string"
    },
    "smf_roundtrip": {
      "description": "also write the song as the MIDI file studio export --format mid writes, read it back as --input FILE.mid does, and list every metric of both side by side (not with --seeds)",
      "type": "boolean"
    },
    "trace": {
      "description": "MG-2996, with --all and --input FILE.mid: the mg.export.occurrences/1 sidecar of that file; bar copies that are later passes of one written pattern are marked copies and break the looping run; each lead gains traced, marked_bar_copies, distinct_bars and loop_filled when flagged",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "weights": {
      "description": "the composite's weight profile (only with --composite; default: the song's preset profile, else the announced default)",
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
    "engine_swaps_by_seed": {
      "description": "--seeds only, one entry for each listed seed: the number of parts of a section that another engine than the asked one played, or none (engine_swap_count, also 0), and the list when there are any (engine_swaps)",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "interpretation": {
      "enum": [
        "diagnostic, not quality"
      ],
      "type": "string"
    },
    "known": {
      "minimum": 0,
      "type": "integer"
    },
    "registry_size": {
      "minimum": 0,
      "type": "integer"
    },
    "schema": {
      "enum": [
        "mg.studio.metrics/1"
      ],
      "type": "string"
    },
    "smf_roundtrip": {
      "description": "with --smf-roundtrip (MG-1871): every registered metric of the song and of its re-read MIDI file",
      "properties": {
        "changed_count": {
          "minimum": 0,
          "type": "integer"
        },
        "interpretation": {
          "enum": [
            "diagnostic, not quality"
          ],
          "type": "string"
        },
        "rows": {
          "items": {
            "description": "also original and reread, always present: numbers, or null when unknown (never 0)",
            "properties": {
              "changed": {
                "description": "exactly one side unknown, or both known and unequal",
                "type": "boolean"
              },
              "id": {
                "type": "string"
              }
            },
            "required": [
              "id",
              "changed"
            ],
            "type": "object"
          },
          "type": "array"
        },
        "schema": {
          "enum": [
            "mg.studio.smf_roundtrip_metrics/1"
          ],
          "type": "string"
        },
        "smf_bytes": {
          "minimum": 0,
          "type": "integer"
        },
        "smf_sha256": {
          "type": "string"
        },
        "table": {
          "description": "header, then one line per row: metric | original | re-read | changed",
          "items": {
            "type": "string"
          },
          "type": "array"
        }
      },
      "required": [
        "schema",
        "interpretation",
        "smf_bytes",
        "smf_sha256",
        "changed_count",
        "rows",
        "table"
      ],
      "type": "object"
    },
    "source": {
      "type": "object"
    },
    "statistic": {
      "type": "string"
    },
    "unknown": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "values": {
      "description": "metric id -> number, or null when unknown (never 0)",
      "type": "object"
    }
  },
  "required": [
    "schema",
    "interpretation",
    "source",
    "registry_size",
    "known",
    "values",
    "unknown",
    "statistic"
  ],
  "type": "object"
}
```

## studio album create

create the workspace album (--file ALBUM.json, or --title T --keys "C major,A minor" [--tracks N] [--track-titles "A,B"]: the bible and a planned track list)

- Side effect: write
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `created`

Examples:

- `studio album create --project {project} --title Demo --keys C_major --json` -> exit 0: create a one-key album in the song workspace
- `studio album create --project {project} --json` -> exit 2: without --file or --title and --keys the command is refused

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "file": {
      "description": "mg.album/1 JSON file",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "keys": {
      "description": "album keys, comma-separated, e.g. C_major,A_minor",
      "maxLength": 200,
      "minLength": 1,
      "type": "string"
    },
    "reason": {
      "maxLength": 2000,
      "minLength": 1,
      "type": "string"
    },
    "title": {
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "track_titles": {
      "description": "MG-1724: planned track titles, comma-separated, in album order",
      "maxLength": 2200,
      "minLength": 1,
      "type": "string"
    },
    "tracks": {
      "description": "MG-1724: number of planned tracks (1..16), written with the bible",
      "maxLength": 3,
      "minLength": 1,
      "pattern": "^[0-9]+$",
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
    "album": {
      "properties": {
        "author": {
          "type": "string"
        },
        "hash": {
          "type": "string"
        },
        "number": {
          "minimum": 1,
          "type": "integer"
        },
        "reason": {
          "type": "string"
        },
        "token": {
          "type": "string"
        },
        "tracks": {
          "minimum": 0,
          "type": "integer"
        }
      },
      "required": [
        "number",
        "token",
        "hash",
        "author",
        "reason",
        "tracks"
      ],
      "type": "object"
    },
    "outcome": {
      "enum": [
        "created"
      ],
      "type": "string"
    },
    "track_list": {
      "description": "MG-1724: the planned tracks (only with --tracks or --track-titles)",
      "items": {
        "properties": {
          "energy": {
            "type": "number"
          },
          "id": {
            "type": "string"
          },
          "key": {
            "type": "string"
          },
          "slot": {
            "type": "string"
          },
          "tempo": {
            "type": "integer"
          },
          "title": {
            "type": "string"
          }
        },
        "required": [
          "id",
          "title",
          "key",
          "tempo",
          "energy",
          "slot"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "outcome",
    "album"
  ],
  "type": "object"
}
```

## studio album add-track

add a track from an MGL plan (--mgl FILE) or a song file (--song FILE) as its own branch and song version (--id ID [--album-base TOKEN])

- Side effect: write
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `added`

Examples:

- `studio album add-track --project {project} --mgl {song} --id one --json` -> exit 7: without an album the track is refused with ws.album.none
- `studio album add-track --project {project} --song {song} --id one --json` -> exit 7: a song file as the track; without an album it is refused with ws.album.none
- `studio album add-track --project {project} --mgl {song} --song {song} --id one --json` -> exit 2: --mgl and --song together are refused (give exactly one)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album_base": {
      "description": "album token the change is prepared against, default the head",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "compile_seed": {
      "description": "MGL compile seed of an MGL --song (default 20261203, the lab default)",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "id": {
      "maxLength": 32,
      "minLength": 1,
      "pattern": "^[a-z0-9][a-z0-9-]*$",
      "type": "string"
    },
    "mgl": {
      "description": "the track's MGL plan (needs KEY); exactly one of mgl and song",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "reason": {
      "maxLength": 2000,
      "minLength": 1,
      "type": "string"
    },
    "slot": {
      "enum": [
        "opener",
        "up",
        "down",
        "closer",
        "unassigned"
      ],
      "type": "string"
    },
    "song": {
      "description": "the track as a song file: .mgproj (e.g. from lab plant --out), .mid/.midi, or .mgl/.json compiled at --compile-seed; key and tempo from the plan, else the song's declared key and initial tempo; exactly one of mgl and song",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "title": {
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "id"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "album": {
      "properties": {
        "author": {
          "type": "string"
        },
        "hash": {
          "type": "string"
        },
        "number": {
          "minimum": 1,
          "type": "integer"
        },
        "reason": {
          "type": "string"
        },
        "token": {
          "type": "string"
        },
        "tracks": {
          "minimum": 0,
          "type": "integer"
        }
      },
      "required": [
        "number",
        "token",
        "hash",
        "author",
        "reason",
        "tracks"
      ],
      "type": "object"
    },
    "branch": {
      "type": "string"
    },
    "branch_id": {
      "type": "string"
    },
    "engine_swaps": {
      "description": "when another engine wrote a part of the song, or a part is silent: track, section, asked, played, silent, code, reason, message",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "outcome": {
      "enum": [
        "added"
      ],
      "type": "string"
    },
    "plan": {
      "description": "the track's planned key, tempo and energy (kept as planned), the song's own values, the song version they were read from and which of key and tempo differ",
      "type": "object"
    },
    "song_revision": {
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "album",
    "branch",
    "branch_id",
    "song_revision",
    "plan"
  ],
  "type": "object"
}
```

## studio album order

propose the album order by its arc template; --apply stores it as a new album revision

- Side effect: write
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `previewed`, `applied`

Examples:

- `studio album order --project {project} --json` -> exit 7: without an album nothing can be ordered

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album_base": {
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "apply": {
      "description": "store the proposed order",
      "type": "boolean"
    },
    "reason": {
      "maxLength": 2000,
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
    "album": {
      "properties": {
        "author": {
          "type": "string"
        },
        "hash": {
          "type": "string"
        },
        "number": {
          "minimum": 1,
          "type": "integer"
        },
        "reason": {
          "type": "string"
        },
        "token": {
          "type": "string"
        },
        "tracks": {
          "minimum": 0,
          "type": "integer"
        }
      },
      "required": [
        "number",
        "token",
        "hash",
        "author",
        "reason",
        "tracks"
      ],
      "type": "object"
    },
    "applied": {
      "type": "boolean"
    },
    "outcome": {
      "enum": [
        "previewed",
        "applied"
      ],
      "type": "string"
    },
    "sequence": {
      "type": "object"
    }
  },
  "required": [
    "outcome",
    "sequence",
    "applied",
    "album"
  ],
  "type": "object"
}
```

## studio album check

palette and order results of the album (outcome pass|fail; guards, not quality)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `pass`, `fail`

Examples:

- `studio album check --project {project} --json` -> exit 7: without an album there is nothing to check

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album_revision": {
      "description": "an earlier album revision token",
      "maxLength": 128,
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
    "album": {
      "properties": {
        "author": {
          "type": "string"
        },
        "hash": {
          "type": "string"
        },
        "number": {
          "minimum": 1,
          "type": "integer"
        },
        "reason": {
          "type": "string"
        },
        "token": {
          "type": "string"
        },
        "tracks": {
          "minimum": 0,
          "type": "integer"
        }
      },
      "required": [
        "number",
        "token",
        "hash",
        "author",
        "reason",
        "tracks"
      ],
      "type": "object"
    },
    "links": {
      "description": "figures shared by songs, declared in the bible or not; never changes the outcome",
      "properties": {
        "declared": {
          "description": "declared motifs found in two or more songs",
          "type": "integer"
        },
        "figures": {
          "items": {
            "type": "object"
          },
          "type": "array"
        },
        "not_measured": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "pairs": {
          "items": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "type": "array"
        },
        "pairs_complete": {
          "type": "boolean"
        },
        "reason": {
          "type": "string"
        },
        "status": {
          "enum": [
            "measured",
            "not_applicable"
          ],
          "type": "string"
        },
        "undeclared": {
          "description": "shared figures that the bible does not declare",
          "type": "integer"
        }
      },
      "required": [
        "status",
        "reason"
      ],
      "type": "object"
    },
    "note": {
      "type": "string"
    },
    "order": {
      "description": "arc template rules, violations, findings, key flow",
      "type": "object"
    },
    "outcome": {
      "enum": [
        "pass",
        "fail"
      ],
      "type": "string"
    },
    "palette": {
      "properties": {
        "palette_programs": {
          "items": {
            "type": "integer"
          },
          "type": "array"
        },
        "status": {
          "enum": [
            "checked",
            "not_applicable"
          ],
          "type": "string"
        },
        "tracks": {
          "items": {
            "properties": {
              "id": {
                "type": "string"
              },
              "off_palette": {
                "items": {
                  "type": "integer"
                },
                "type": "array"
              },
              "outcome": {
                "enum": [
                  "pass",
                  "fail",
                  "not_applicable"
                ],
                "type": "string"
              },
              "programs": {
                "items": {
                  "type": "integer"
                },
                "type": "array"
              }
            },
            "required": [
              "id",
              "outcome",
              "programs",
              "off_palette"
            ],
            "type": "object"
          },
          "type": "array"
        },
        "unused_parts": {
          "items": {
            "type": "string"
          },
          "type": "array"
        }
      },
      "required": [
        "status",
        "palette_programs",
        "tracks",
        "unused_parts"
      ],
      "type": "object"
    },
    "slot_fields": {
      "description": "only when a track states brightness, metre, form_template, bars, motif or transform; a fail here makes the outcome fail",
      "properties": {
        "note": {
          "type": "string"
        },
        "outcome": {
          "enum": [
            "pass",
            "fail",
            "not_measured"
          ],
          "type": "string"
        },
        "tracks": {
          "items": {
            "properties": {
              "fields": {
                "items": {
                  "properties": {
                    "field": {
                      "type": "string"
                    },
                    "found": {
                      "type": "string"
                    },
                    "outcome": {
                      "enum": [
                        "pass",
                        "fail",
                        "not_measured"
                      ],
                      "type": "string"
                    },
                    "reason": {
                      "type": "string"
                    },
                    "wanted": {
                      "type": "string"
                    }
                  },
                  "required": [
                    "field",
                    "outcome",
                    "wanted",
                    "found",
                    "reason"
                  ],
                  "type": "object"
                },
                "type": "array"
              },
              "id": {
                "type": "string"
              }
            },
            "required": [
              "id",
              "fields"
            ],
            "type": "object"
          },
          "type": "array"
        }
      },
      "required": [
        "outcome",
        "tracks",
        "note"
      ],
      "type": "object"
    }
  },
  "required": [
    "outcome",
    "album",
    "order",
    "palette",
    "note"
  ],
  "type": "object"
}
```

## studio album export

the album store's export bundle (one .mid and .mgl per track, manifest.json) plus an export manifest (--out DIR)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 6 (export) 7 (refused)
- Outcomes (`result.outcome`): `exported`

Examples:

- `studio album export --project {project} --out {outdir} --json` -> exit 7: without an album there is nothing to export

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album_revision": {
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "existing output folder outside the project",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "type": "boolean"
    },
    "replace_changed": {
      "description": "comma-separated album file names changed since the last export that --overwrite may replace",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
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
    "album": {
      "properties": {
        "author": {
          "type": "string"
        },
        "hash": {
          "type": "string"
        },
        "number": {
          "minimum": 1,
          "type": "integer"
        },
        "reason": {
          "type": "string"
        },
        "token": {
          "type": "string"
        },
        "tracks": {
          "minimum": 0,
          "type": "integer"
        }
      },
      "required": [
        "number",
        "token",
        "hash",
        "author",
        "reason",
        "tracks"
      ],
      "type": "object"
    },
    "engine_version": {
      "type": "string"
    },
    "files": {
      "items": {
        "description": "also bytes (integer) and sha256 (string), both null in a dry run of a folder or archive output",
        "properties": {
          "name": {
            "type": "string"
          }
        },
        "required": [
          "name"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "format": {
      "type": "string"
    },
    "manifest": {
      "type": "object"
    },
    "outcome": {
      "enum": [
        "exported"
      ],
      "type": "string"
    },
    "written": {
      "type": "boolean"
    }
  },
  "required": [
    "outcome",
    "format",
    "album",
    "files",
    "manifest",
    "engine_version",
    "written"
  ],
  "type": "object"
}
```

## studio album lanes

show the album's DAW lane layout, store one (--set industrial-26 or a layout file) or remove it (--clear)

- Side effect: write
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `shown`, `set`, `cleared`

Examples:

- `studio album lanes --project {project} --json` -> exit 7: without an album there is no layout to show

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album_base": {
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "clear": {
      "description": "remove the stored layout",
      "type": "boolean"
    },
    "reason": {
      "maxLength": 2000,
      "minLength": 1,
      "type": "string"
    },
    "set": {
      "description": "a shipped layout name or a layout file (midigenesis lanes copy); the album keeps its own copy",
      "maxLength": 4096,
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
  "description": "also lane_layout, always present: the stored mg.daw_layout document (object), or null",
  "properties": {
    "album": {
      "properties": {
        "author": {
          "type": "string"
        },
        "hash": {
          "type": "string"
        },
        "number": {
          "minimum": 1,
          "type": "integer"
        },
        "reason": {
          "type": "string"
        },
        "token": {
          "type": "string"
        },
        "tracks": {
          "minimum": 0,
          "type": "integer"
        }
      },
      "required": [
        "number",
        "token",
        "hash",
        "author",
        "reason",
        "tracks"
      ],
      "type": "object"
    },
    "outcome": {
      "enum": [
        "shown",
        "set",
        "cleared"
      ],
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "album"
  ],
  "type": "object"
}
```

## studio album export-lanes

one MIDI file per song on the lanes of the album's layout, every lane in every file, plus a manifest (--out DIR)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 6 (export) 7 (refused)
- Outcomes (`result.outcome`): `exported`

Examples:

- `studio album export-lanes --project {project} --out {outdir} --json` -> exit 7: without an album there is nothing to export

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album_revision": {
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "assign": {
      "description": "PART=LANE,...: in every song the part with this name goes to this lane",
      "maxLength": 8192,
      "minLength": 3,
      "type": "string"
    },
    "exclude_muted": {
      "type": "boolean"
    },
    "keep_sounds": {
      "description": "keep program changes, bank selects and a volume and pan set once (at most 15 lanes besides the drums)",
      "type": "boolean"
    },
    "out": {
      "description": "existing output folder outside the project; existing files are never replaced",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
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
    "album": {
      "properties": {
        "author": {
          "type": "string"
        },
        "hash": {
          "type": "string"
        },
        "number": {
          "minimum": 1,
          "type": "integer"
        },
        "reason": {
          "type": "string"
        },
        "token": {
          "type": "string"
        },
        "tracks": {
          "minimum": 0,
          "type": "integer"
        }
      },
      "required": [
        "number",
        "token",
        "hash",
        "author",
        "reason",
        "tracks"
      ],
      "type": "object"
    },
    "engine_version": {
      "type": "string"
    },
    "files": {
      "items": {
        "description": "also bytes (integer) and sha256 (string), both null in a dry run of a folder or archive output",
        "properties": {
          "name": {
            "type": "string"
          }
        },
        "required": [
          "name"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "format": {
      "type": "string"
    },
    "lanes": {
      "description": "mg.lane_album/1: per song, where every part went",
      "type": "object"
    },
    "manifest": {
      "type": "object"
    },
    "outcome": {
      "enum": [
        "exported"
      ],
      "type": "string"
    },
    "written": {
      "type": "boolean"
    }
  },
  "required": [
    "outcome",
    "format",
    "album",
    "files",
    "lanes",
    "manifest",
    "engine_version",
    "written"
  ],
  "type": "object"
}
```

## studio album relations

song-to-song key, tempo and seam relations of the album (keys from the notes; outcome pass|fail|measured|not_applicable; guards, not quality)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `pass`, `fail`, `measured`, `not_applicable`

Examples:

- `studio album relations --project {project} --json` -> exit 7: without an album there are no song-to-song relations to report

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album_revision": {
      "description": "an earlier album revision token",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "plan": {
      "description": "mg.album.relations/1 JSON file (default: the album's stored relations, else all free)",
      "maxLength": 4096,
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
    "album": {
      "type": "object"
    },
    "key_evidence": {
      "type": "string"
    },
    "note": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "pass",
        "fail",
        "measured",
        "not_applicable"
      ],
      "type": "string"
    },
    "pairs": {
      "items": {
        "properties": {
          "key": {
            "type": "object"
          },
          "pair": {
            "items": {
              "minimum": 1,
              "type": "integer"
            },
            "type": "array"
          },
          "tempo": {
            "type": "object"
          },
          "tracks": {
            "items": {
              "type": "string"
            },
            "type": "array"
          }
        },
        "required": [
          "pair",
          "tracks",
          "key",
          "tempo"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "plan_source": {
      "enum": [
        "file",
        "album",
        "default"
      ],
      "type": "string"
    },
    "reason": {
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.album.relations_report/1"
      ],
      "type": "string"
    },
    "seams": {
      "items": {
        "properties": {
          "cadence_subtype": {
            "type": "string"
          },
          "metrics": {
            "type": "object"
          },
          "pair": {
            "items": {
              "minimum": 1,
              "type": "integer"
            },
            "type": "array"
          },
          "tracks": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "windows": {
            "type": "object"
          }
        },
        "required": [
          "pair",
          "tracks",
          "windows",
          "metrics",
          "cadence_subtype"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "window_bars": {
      "type": "integer"
    }
  },
  "required": [
    "schema",
    "plan_source",
    "outcome",
    "window_bars",
    "key_evidence",
    "pairs",
    "seams",
    "album",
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
    "active_track_edit": {
      "description": "MG-2500: time one-note edits of the notes1m song's active track against full scene rebuilds in edit_latency.active_track_edit (default true)",
      "type": "boolean"
    },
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
    "large_only": {
      "description": "MG-1814: skip the grid cells and engines; time only the large project's edit_latency block",
      "type": "boolean"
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
    "part": {
      "description": "MG-3805: measure one part only: the grid cells and engines, the large project's edit_latency, fixture_latency or render_latency (default all)",
      "enum": [
        "all",
        "grid",
        "large",
        "fixtures",
        "render"
      ],
      "type": "string"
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
    "edit_latency": {
      "description": "MG-1814: project (128 bars x 8 tracks), completion, edit (p50/p90/p95/p99, edits) and first_playable, each with what, statistic, budget_ms and within_budget; rule; budget_note; MG-2500 active_track_edit (notes1m active-track rebuilds against full rebuilds) unless the params set active_track_edit false",
      "type": "object"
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
    "fixture_latency": {
      "description": "MG-3805: fixtures, one row for each grid cell and the large project, each with its own edit and export timing; rule",
      "type": "object"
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
    "large_only": {
      "type": "boolean"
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
    "part": {
      "enum": [
        "all",
        "grid",
        "large",
        "fixtures",
        "render"
      ],
      "type": "string"
    },
    "peak_working_set_bytes": {
      "minimum": 0,
      "type": "integer"
    },
    "render_latency": {
      "description": "MG-3805: tail (audible_ms after the last note's end, rendered_ms) and preemption (old_silent and new_audible, each p50/p95/max from the claim); rule; device",
      "type": "object"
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

## studio metrics card

the validity card of a registered metric (<id> or --all; no song needed)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio metrics card harmony.scale_alignment --json` -> exit 0: the validity card of harmony.scale_alignment: status, construct, evidence, failure modes and relation declarations
- `studio metrics card --all --json` -> exit 0: every registered metric's card in registry order
- `studio metrics card --all --markdown {outdir} --json` -> exit 0: every card as a Markdown page plus index.md in an existing folder (results untested without --results)
- `studio metrics card harmony.scale_alignment --markdown {outdir} --json` -> exit 2: --markdown without --all is refused with studio.usage.markdown
- `studio metrics card --json` -> exit 2: without a metric id or --all the command is refused with studio.usage.metric_id
- `studio metrics card no.such_metric --json` -> exit 5: an id that is not registered is refused with studio.validation.unknown_metric

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "all": {
      "description": "every registered metric's card in registry order (--all)",
      "type": "boolean"
    },
    "args": {
      "description": "the metric id (positional word), e.g. harmony.scale_alignment",
      "items": {
        "maxLength": 256,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "id": {
      "description": "the metric id, request form",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "markdown": {
      "description": "existing folder for one page per metric and index.md (--all only)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace existing pages",
      "type": "boolean"
    },
    "results": {
      "description": "validity-results files (midigenesis.r6.metric_card_results.v1), comma-separated, relative to the working folder",
      "maxLength": 4096,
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
  "description": "one card document (midigenesis.r6.metric_card.v1: id, family, kind, card, relations, definition, results) or, with --all, midigenesis.r6.metric_cards.v1 {count, cards, pages}",
  "properties": {
    "card": {
      "properties": {
        "construct": {
          "type": "string"
        },
        "evidence_status": {
          "enum": [
            "checked",
            "literature-only",
            "unchecked"
          ],
          "type": "string"
        },
        "interpretation": {
          "enum": [
            "diagnostic, not quality"
          ],
          "type": "string"
        },
        "known_failure_modes": {
          "type": "string"
        },
        "reference": {
          "type": "string"
        },
        "text": {
          "type": "string"
        }
      },
      "required": [
        "construct",
        "evidence_status",
        "reference",
        "known_failure_modes",
        "interpretation",
        "text"
      ],
      "type": "object"
    },
    "cards": {
      "items": {
        "properties": {
          "card": {
            "type": "object"
          },
          "definition": {
            "type": "object"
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
          "relations": {
            "items": {
              "type": "object"
            },
            "type": "array"
          },
          "results": {
            "type": "object"
          },
          "schema": {
            "type": "string"
          }
        },
        "required": [
          "schema",
          "id",
          "family",
          "kind",
          "card",
          "relations"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "count": {
      "minimum": 0,
      "type": "integer"
    },
    "definition": {
      "properties": {
        "direction": {
          "type": "string"
        },
        "formula": {
          "type": "string"
        },
        "scope": {
          "type": "string"
        },
        "source": {
          "type": "string"
        },
        "units": {
          "type": "string"
        },
        "unknown_when": {
          "type": "string"
        }
      },
      "required": [
        "formula",
        "units",
        "scope",
        "direction",
        "unknown_when",
        "source"
      ],
      "type": "object"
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
    "pages": {
      "properties": {
        "folder": {
          "type": "string"
        },
        "written": {
          "type": "integer"
        }
      },
      "required": [
        "folder",
        "written"
      ],
      "type": "object"
    },
    "relations": {
      "items": {
        "properties": {
          "kind": {
            "type": "string"
          },
          "map": {
            "type": "string"
          },
          "reason": {
            "type": "string"
          },
          "relation": {
            "type": "string"
          },
          "tolerance": {
            "type": "number"
          }
        },
        "required": [
          "relation",
          "kind",
          "map",
          "tolerance",
          "reason"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "results": {
      "properties": {
        "known_groups": {
          "type": "object"
        },
        "monotonicity": {
          "type": "object"
        },
        "redundancy": {
          "type": "object"
        },
        "relations": {
          "type": "object"
        }
      },
      "required": [
        "relations",
        "known_groups",
        "monotonicity",
        "redundancy"
      ],
      "type": "object"
    },
    "schema": {
      "enum": [
        "midigenesis.r6.metric_card.v1",
        "midigenesis.r6.metric_cards.v1"
      ],
      "type": "string"
    }
  },
  "required": [
    "schema"
  ],
  "type": "object"
}
```

## studio metrics details

the details of one metric: inputs, blocks, signed pairs or sampled span (<metric-id> [--track NAME] --input SONG)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio metrics details harmony.chord_tone_duration --input {song} --json` -> exit 0: the tracks, roles and chord events harmony.chord_tone_duration rests on, with the metric's own raw and value
- `studio metrics details groove.complementary_coverage --input {song} --json` -> exit 0: how many bars and grid slots groove.complementary_coverage sampled, against the song's bars
- `studio metrics details no.such_metric --input {song} --json` -> exit 2: an id without details is refused with analysis.details.unknown_metric, listing the four ids
- `studio metrics details texture.onset_alignment_excess --track NoSuchTrack --input {song} --json` -> exit 2: a track name that is not in the song is refused with analysis.details.track, listing the track names

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the metric id (positional word): harmony.chord_tone_duration, form.repeated_block_coverage, texture.onset_alignment_excess or groove.complementary_coverage",
      "items": {
        "maxLength": 256,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "branch": {
      "description": "branch whose head is read (--project)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "id": {
      "description": "the metric id, request form",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "track": {
      "description": "texture.onset_alignment_excess only: keep the pairs this track leads and give their mean (--track NAME)",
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
  "description": "mg.metric.details/1: raw and value equal the metric's value in analyze --all (null when unknown), unknown_reason the metric's own reason or null; these three, track, track_mean, sampled_bars, sampled_slots and coverage_share can be null and are not declared; harmony: tracks, chord_source; form: blocks, covered_bars, nonempty_bars, compared_bars, song_bars, cap_reached, compared; alignment: pairs, span, track, track_mean; grid: sampled_bars, sampled_slots, full_bars, coverage_share; text: the lines printed without --json",
  "properties": {
    "blocks": {
      "items": {
        "description": "statement_start_bar, repeat_start_bar, length_bars, lag_bars, tracks_statement, tracks_repeat",
        "type": "object"
      },
      "type": "array"
    },
    "cap_reached": {
      "type": "boolean"
    },
    "chord_source": {
      "properties": {
        "kind": {
          "enum": [
            "song chord events",
            "none"
          ],
          "type": "string"
        }
      },
      "required": [
        "kind"
      ],
      "type": "object"
    },
    "compared": {
      "items": {
        "type": "integer"
      },
      "type": "array"
    },
    "compared_bars": {
      "type": "integer"
    },
    "covered_bars": {
      "type": "integer"
    },
    "full_bars": {
      "type": "integer"
    },
    "metric": {
      "type": "string"
    },
    "nonempty_bars": {
      "type": "integer"
    },
    "pairs": {
      "items": {
        "description": "lead, other, excess (signed), share, reference",
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.metric.details/1"
      ],
      "type": "string"
    },
    "song_bars": {
      "type": "integer"
    },
    "span": {
      "items": {
        "type": "integer"
      },
      "type": "array"
    },
    "text": {
      "type": "string"
    },
    "tracks": {
      "items": {
        "description": "name, role, overlap_ticks, chord_tone_ticks, chord_tone_share",
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "metric",
    "text"
  ],
  "type": "object"
}
```

## studio metrics batch

every registered metric of many song files as one table (analyze --all values; no song needed)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio metrics batch --list {song} --out {outdir}/table.tsv --json` -> exit 2: without --all the command is refused with studio.usage.metrics_batch (the table always holds every registered metric)
- `studio metrics batch --all --out {outdir}/table.tsv --json` -> exit 2: without --list the command is refused with studio.usage.metrics_batch
- `studio metrics batch --list {song} --all --out {outdir}/table.tsv --window-bars 4 --json` -> exit 2: --window-bars without --part drums is refused with studio.usage.metrics_batch
- `studio metrics batch --list {song} --out {outdir}/table.tsv --coverage {outdir}/coverage.tsv --json` -> exit 2: --coverage without --all is refused with studio.usage.metrics_batch (MG-2998)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "all": {
      "description": "every registered metric, as analyze --all (required)",
      "type": "boolean"
    },
    "coverage": {
      "description": "also write the per-metric coverage report (mg.metrics_batch.coverage/1): eligible, missing and not-scored counts, the failure condition and the most frequent reason (MG-2998)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "drum_map": {
      "description": "with part: text file of FROM<TAB>TO drum pitch lines (TO empty or - drops the note); unlisted pitches kept",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "jobs": {
      "description": "threads, 1 to 16 (default 1); the table is the same for every value",
      "pattern": "^[0-9]{1,2}$",
      "type": "string"
    },
    "lead_lane_from": {
      "description": "text file of FILE<TAB>TRACK NAME (or FILE<TAB>#INDEX) lines: the lead track of a listed file, as analyze --melody-track",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "list": {
      "description": "text file naming one song file per line (the text before the first tab; # comments); relative paths from the list's folder",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "the table to write (tab-separated)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing table (and coverage report)",
      "type": "boolean"
    },
    "part": {
      "description": "score only the drum part (channel 10 or a Drums/Percussion track); refuses lead_lane_from (MG-3708)",
      "enum": [
        "drums"
      ],
      "type": "string"
    },
    "window_bars": {
      "description": "with part: score non-overlapping windows of 1 to 64 bars, one row each; a trailing partial window is counted, not scored",
      "pattern": "^[0-9]{1,2}$",
      "type": "string"
    }
  },
  "required": [
    "list",
    "all",
    "out"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "mg.metrics_batch.summary.v1: the table's row counts, its scorer digest and the written file",
  "properties": {
    "coverage": {
      "type": "object"
    },
    "coverage_schema": {
      "enum": [
        "mg.metrics_batch.coverage/1"
      ],
      "type": "string"
    },
    "drum_map_sha256": {
      "type": "string"
    },
    "failed": {
      "minimum": 0,
      "type": "integer"
    },
    "interpretation": {
      "enum": [
        "diagnostic values, not quality judgements"
      ],
      "type": "string"
    },
    "jobs": {
      "minimum": 1,
      "type": "integer"
    },
    "lead_states": {
      "description": "only with lead_lane_from: the lead-lookup state counts of the rows (MG-3044)",
      "properties": {
        "invalid": {
          "minimum": 0,
          "type": "integer"
        },
        "mapped": {
          "minimum": 0,
          "type": "integer"
        },
        "missing": {
          "minimum": 0,
          "type": "integer"
        },
        "no_match": {
          "minimum": 0,
          "type": "integer"
        },
        "not_looked_up": {
          "minimum": 0,
          "type": "integer"
        }
      },
      "type": "object"
    },
    "metric_count": {
      "minimum": 1,
      "type": "integer"
    },
    "out": {
      "type": "object"
    },
    "part": {
      "enum": [
        "drums"
      ],
      "type": "string"
    },
    "partial_windows_skipped": {
      "minimum": 0,
      "type": "integer"
    },
    "rows": {
      "minimum": 1,
      "type": "integer"
    },
    "schema": {
      "enum": [
        "mg.metrics_batch.summary.v1"
      ],
      "type": "string"
    },
    "scored": {
      "minimum": 0,
      "type": "integer"
    },
    "scorer_sha256": {
      "type": "string"
    },
    "source_commit": {
      "type": "string"
    },
    "window_bars": {
      "minimum": 1,
      "type": "integer"
    },
    "windows": {
      "minimum": 0,
      "type": "integer"
    }
  },
  "required": [
    "schema",
    "rows",
    "scored",
    "failed",
    "metric_count",
    "scorer_sha256",
    "source_commit",
    "jobs",
    "out",
    "interpretation"
  ],
  "type": "object"
}
```

## studio range variants

damaging-edit variants C0-C10 of a MIDI list on the lead lane (MG-3706)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio range variants --list {song} --out {outdir} --json` -> exit 2: without --seeds the command is refused with studio.usage.range

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "genre_median": {
      "description": "G, the genre's lead median pitch P50 (required by C10)",
      "type": "string"
    },
    "jobs": {
      "description": "threads, 1 to 16",
      "pattern": "^[0-9]{1,2}$",
      "type": "string"
    },
    "lead_lane_from": {
      "description": "FILE<TAB>TRACK NAME lines naming a file's lead lane; else the declared rule",
      "minLength": 1,
      "type": "string"
    },
    "list": {
      "description": "text file naming one MIDI file per line (relative to the list's folder)",
      "minLength": 1,
      "type": "string"
    },
    "ops": {
      "description": "operators C0..C10, comma separated (default all)",
      "type": "string"
    },
    "out": {
      "description": "existing output folder",
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing variants.tsv, and variant files with other content",
      "type": "boolean"
    },
    "seeds": {
      "description": "seeds, comma separated",
      "pattern": "^[0-9]{1,6}(,[0-9]{1,6})*$",
      "type": "string"
    }
  },
  "required": [
    "list",
    "seeds",
    "out"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "mg.range_variants/1 counts: variant files under OUT/<source sha256>/ and OUT/variants.tsv",
  "properties": {
    "eligible": {
      "type": "integer"
    },
    "failed": {
      "type": "integer"
    },
    "interpretation": {
      "type": "string"
    },
    "no_lead": {
      "type": "integer"
    },
    "rows": {
      "type": "integer"
    },
    "schema": {
      "enum": [
        "mg.range_variants/1"
      ],
      "type": "string"
    },
    "table_sha256": {
      "type": "string"
    },
    "written": {
      "type": "integer"
    }
  },
  "required": [
    "schema",
    "rows",
    "written",
    "eligible",
    "failed",
    "no_lead",
    "table_sha256",
    "interpretation"
  ],
  "type": "object"
}
```

## studio range screen

aggregate metric screen of one genre for a range profile (MG-3706)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio range screen --genre Rock --out {outdir}/screen.json --json` -> exit 2: without the declaration and statistics the command is refused with studio.usage.range

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "declaration": {
      "description": "mg.range_declaration/1 file",
      "minLength": 1,
      "type": "string"
    },
    "determinism": {
      "description": "first metrics batch run of the determinism files",
      "minLength": 1,
      "type": "string"
    },
    "determinism_rerun": {
      "description": "second metrics batch run of the same files",
      "minLength": 1,
      "type": "string"
    },
    "e41": {
      "description": "E-41 metric card results",
      "minLength": 1,
      "type": "string"
    },
    "genre": {
      "description": "genre label",
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "the screen record to write",
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing record",
      "type": "boolean"
    },
    "prototype": {
      "description": "S4 and S5 not run; the record and its profiles are marked prototype and never lock",
      "type": "boolean"
    },
    "scored": {
      "description": "SET=TABLE metrics batch table of a set's variants (repeatable)",
      "items": {
        "maxLength": 4096,
        "minLength": 3,
        "type": "string"
      },
      "maxItems": 16,
      "type": "array"
    },
    "statistics": {
      "description": "MG-3705 genre statistics file",
      "minLength": 1,
      "type": "string"
    },
    "variants": {
      "description": "SET=LIST variants.tsv of the same set (repeatable)",
      "items": {
        "maxLength": 4096,
        "minLength": 3,
        "type": "string"
      },
      "maxItems": 16,
      "type": "array"
    }
  },
  "required": [
    "declaration",
    "statistics",
    "genre",
    "e41",
    "out"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "the written mg.range_screen/1 record's kept metrics (aggregate only)",
  "properties": {
    "genre": {
      "type": "string"
    },
    "interpretation": {
      "type": "string"
    },
    "kept_order": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "no_profile": {
      "type": "string"
    },
    "out": {
      "type": "object"
    },
    "schema": {
      "enum": [
        "mg.range_screen/1"
      ],
      "type": "string"
    }
  },
  "required": [
    "schema",
    "genre",
    "kept_order",
    "out",
    "interpretation"
  ],
  "type": "object"
}
```

## studio range build

one-sided range profile of one genre from its screen record (MG-3706)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio range build --genre Rock --out {outdir}/profile.json --json` -> exit 2: without the declaration, statistics and screen the command is refused with studio.usage.range

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "declaration": {
      "description": "mg.range_declaration/1 file",
      "minLength": 1,
      "type": "string"
    },
    "e41": {
      "description": "E-41 metric card results the screen used",
      "minLength": 1,
      "type": "string"
    },
    "genre": {
      "description": "genre label",
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "the profile to write",
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing profile",
      "type": "boolean"
    },
    "screen": {
      "description": "mg.range_screen/1 record of the genre",
      "minLength": 1,
      "type": "string"
    },
    "statistics": {
      "description": "MG-3705 genre statistics file",
      "minLength": 1,
      "type": "string"
    },
    "term_cap": {
      "description": "8: the primary range-<genre> (default); 16: the candidate range-<genre>-c16 (amendment 15)",
      "enum": [
        8,
        16
      ],
      "type": "integer"
    }
  },
  "required": [
    "declaration",
    "statistics",
    "screen",
    "e41",
    "genre",
    "out"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "the written mg.range_profile/1 document's version, sha256 and term count; never gated here",
  "properties": {
    "gated": {
      "type": "boolean"
    },
    "interpretation": {
      "type": "string"
    },
    "out": {
      "type": "object"
    },
    "profile_sha256": {
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.range_profile/1"
      ],
      "type": "string"
    },
    "terms": {
      "type": "integer"
    },
    "version": {
      "type": "string"
    }
  },
  "required": [
    "schema",
    "version",
    "profile_sha256",
    "terms",
    "gated",
    "out",
    "interpretation"
  ],
  "type": "object"
}
```

## studio range gate

section 9 damaging-edit gate of a range profile over funk200, industrial96 and lakh0 (MG-3707)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio range gate --date 2026-12-20 --out {outdir}/gate.json --json` -> exit 2: without the profile and the three sets the command is refused with studio.usage.range

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "agreement": {
      "description": "the listening agreement result (default not run)",
      "enum": [
        "not run",
        "pass",
        "fail"
      ],
      "type": "string"
    },
    "append": {
      "description": "the gate resource to append the record to (lock order); the result goes to --out",
      "minLength": 1,
      "type": "string"
    },
    "coverage": {
      "description": "the coverage block (aggregates only)",
      "minLength": 1,
      "type": "string"
    },
    "date": {
      "description": "the record date (the lock date when it passes)",
      "pattern": "^[0-9]{4}-[0-9]{2}-[0-9]{2}",
      "type": "string"
    },
    "out": {
      "description": "the record (or the appended resource) to write",
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing output",
      "type": "boolean"
    },
    "profile_file": {
      "description": "the mg.range_profile/1 document to gate",
      "minLength": 1,
      "type": "string"
    },
    "profile_resource": {
      "description": "the embedded resource id the record locks (default analysis.profile.<name>)",
      "minLength": 1,
      "type": "string"
    },
    "replace": {
      "description": "replace a passing record of the same profile sha256 (a new agreement result)",
      "type": "boolean"
    },
    "set": {
      "description": "NAME=VARIANTS,TABLE for funk200, industrial96 and lakh0 (repeatable; all three required)",
      "items": {
        "maxLength": 8192,
        "minLength": 3,
        "type": "string"
      },
      "maxItems": 16,
      "type": "array"
    }
  },
  "required": [
    "profile_file",
    "set",
    "date",
    "out"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "the written mg.range_gate/1 record's verdict, agreement and failures (aggregates only)",
  "properties": {
    "agreement": {
      "type": "string"
    },
    "failures": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "out": {
      "type": "object"
    },
    "profile": {
      "type": "string"
    },
    "profile_sha256": {
      "type": "string"
    },
    "robustness": {
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.range_gate/1"
      ],
      "type": "string"
    },
    "verdict": {
      "type": "string"
    }
  },
  "required": [
    "schema",
    "profile",
    "profile_sha256",
    "robustness",
    "verdict",
    "agreement",
    "failures",
    "out"
  ],
  "type": "object"
}
```

## studio screen

near-literal originality screen against labelled reference sources, not a judgement of overlap risk or merit (--references FILE [--threshold X] [--mode top|all_voice|combined] [--tracks NAMES] [--bars FIRST-LAST] [--uncertainty] [--compare-detectors] --score FILE)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `hit`, `clear`, `not_all_compared`, `not_compared`, `not_screened`

Examples:

- `studio screen --references {song} --score {song} --json` -> exit 4: a song file is not a references manifest (studio.parse.references)
- `studio screen --score {song} --json` -> exit 2: without --references the command is refused with studio.usage.params

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "alerts": {
      "description": "MG-3348: add alerts (mg.screen.alerts/1): one per hit, naming both passages, the feature, the reference set, the threshold and the stage",
      "type": "boolean"
    },
    "bars": {
      "description": "MG-2634: screen only the notes that start in bars FIRST-LAST (1-based, inclusive), with --tracks if given; the report names the scope",
      "maxLength": 16,
      "minLength": 1,
      "type": "string"
    },
    "branch": {
      "description": "branch whose head is screened (--project)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "compare_detectors": {
      "description": "MG-2634: add detector_comparison: per reference, every subsystem's own verdict (match, no_match, unknown, not_applicable) and whether they conflict",
      "type": "boolean"
    },
    "features": {
      "description": "MG-2304, all_voice only: the representations to compare, comma-separated: interval, contour, onset (unique)",
      "maxLength": 64,
      "type": "string"
    },
    "mode": {
      "description": "top (default: the top-line screen), all_voice (also interval and contour over every voice line) or combined (all tracks read together; a hit needs a passage of the stated minimum span)",
      "maxLength": 16,
      "minLength": 1,
      "type": "string"
    },
    "record_reference_set": {
      "description": "MG-2417: add reference_set: the sources sorted by label with provenance and version, one sha256 digest over them, the threshold and its status",
      "type": "boolean"
    },
    "references": {
      "description": "references manifest (midigenesis.screen_references/1): sources [{label, provenance, file}], optional background [{label, provenance, file}]",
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
    },
    "tracks": {
      "description": "MG-2304: screen only these song tracks, comma-separated (exact names, 1..32, unique); the references stay whole",
      "maxLength": 4224,
      "type": "string"
    },
    "uncertainty": {
      "description": "MG-2634: add the 95% Wilson interval (rate, low, high, level, rule) to every published error rate",
      "type": "boolean"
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
    "alerts": {
      "description": "with --alerts (MG-3348): schema mg.screen.alerts/1, stage, reference_set {count, sources [{label, provenance}]}, threshold {value, status}, statement, count, alerts [{source, song_passage, reference_passage, passage_reason, features, reference_set, threshold, stage, text}]",
      "type": "object"
    },
    "baseline": {
      "description": "combined: piano-roll similarity for comparison: name, version, rule, status, entries [{source, similarity, transposition, offset_beats}]; never changes the outcome",
      "type": "object"
    },
    "detector": {
      "description": "name, version, n, unit, symbols, transposition, transposition_rule",
      "type": "object"
    },
    "detector_comparison": {
      "description": "MG-2634, only with --compare-detectors: statement, entries [{source, verdicts [{subsystem, detector, version, score, verdict, rule, reason}], conflict, match_side, no_match_side}]",
      "type": "object"
    },
    "disclaimer": {
      "type": "string"
    },
    "error_rates": {
      "description": "how often this mode erred on planted synthetic pairs, not on real music: detector {name, version, outcome_rules}, mode, basis, threshold, threshold_matches, false_hits {count, of, meaning}, misses {count, of, meaning}, adjudication",
      "type": "object"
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
    "left_out": {
      "items": {
        "description": "MG-5009, only when a reference could not be compared: source, reason (song_no_pitched_notes, reference_no_pitched_notes, song_too_short, reference_too_short or no_common_rule), text",
        "type": "object"
      },
      "type": "array"
    },
    "local_summary": {
      "items": {
        "description": "combined (MG-3382): one per reference: source, global {value, threshold, threshold_status, note without top-line rows}, status (local_under_global, global_and_local, global_only or no_local_match), maximum_run {notes_equal, notes_changed, beats, song_bars, reference_bars} when a passage was found, places, total_equal_notes, places_listed [{song_bars, reference_bars, notes_equal}], places_dropped, statement",
        "type": "object"
      },
      "type": "array"
    },
    "matches": {
      "items": {
        "description": "source, provenance, reference_track, track, overlap, hit, weighted_overlap (with a background), classification (with a background, MG-3383): {label common_pattern, near_copy or no_hit, common_share, sources [{label, sequences}], sources_dropped, rule}; it changes no hit",
        "type": "object"
      },
      "type": "array"
    },
    "max_overlap": {
      "type": "number"
    },
    "mode": {
      "enum": [
        "top",
        "all_voice",
        "combined"
      ],
      "type": "string"
    },
    "outcome": {
      "enum": [
        "hit",
        "clear",
        "not_all_compared",
        "not_compared",
        "not_screened"
      ],
      "type": "string"
    },
    "outcome_rule": {
      "description": "combined: when the outcome is a hit",
      "type": "string"
    },
    "reference_set": {
      "description": "MG-2417, only with --record-reference-set: count, sources [{label, provenance, version}] sorted by label, digest sha256:<hex>, threshold, threshold_status",
      "type": "object"
    },
    "representation_hits": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "representations": {
      "items": {
        "description": "all_voice: source, representation, rhythm, transposition, n, version, voices, known, reference_size, shared, containment, hit",
        "type": "object"
      },
      "type": "array"
    },
    "restricted_to": {
      "description": "MG-2304, only with --tracks or --features: tracks [names as given], features [names as given]",
      "type": "object"
    },
    "run_rule": {
      "description": "absolute shared-run rule: min_notes, min_beats, exact, rule, version; every match carries shared_run {notes, beats} and run_hit, and passage {located, song and reference spans: track, start_tick, end_tick, bars [first, last]} or {located false, reason}",
      "type": "object"
    },
    "schema": {
      "enum": [
        "midigenesis.originality_screen/1"
      ],
      "type": "string"
    },
    "scope": {
      "description": "MG-2634, only with --bars: tracks [names as given, empty = all], bars [first, last], reason when no screened note starts in them (outcome not_screened)",
      "type": "object"
    },
    "song_lines": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "sources": {
      "items": {
        "description": "label, provenance, version, version_source (stated or content), approval (own_work or approved), approved_by, file, sha256, lines",
        "type": "object"
      },
      "type": "array"
    },
    "spans": {
      "description": "combined: version, lines, minimum {notes, beats, pitches}, tolerance, entries [{source, song and reference places: tracks, voice, start_tick, end_tick, bars [first, last]; notes_equal, notes_changed, transposition, beats}], dropped, short_matches, longest_short",
      "type": "object"
    },
    "statement": {
      "type": "string"
    },
    "threshold": {
      "description": "value, status (uncalibrated | caller_set), rule, note",
      "type": "object"
    },
    "weighting": {
      "description": "status (weighted | absent), rule, pieces, background, or reason when absent",
      "type": "object"
    },
    "within_song_reuse": {
      "description": "combined: note, entries [{first, again: places; notes_equal, notes_changed, transposition, beats}], dropped; never a hit",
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
    "inputs",
    "mode",
    "weighting",
    "run_rule"
  ],
  "type": "object"
}
```

## studio branch list

every branch with id, name, kind, head, archived flag and head sequence

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio branch list --input {song} --json` -> exit 0: list the branches of the song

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
          "album": {
            "description": "MG-3038: only for a track of the workspace's album: id, title, track, track_title, position",
            "type": "object"
          },
          "archived": {
            "type": "boolean"
          },
          "createdAt": {
            "type": "string"
          },
          "forkedFrom": {
            "type": "string"
          },
          "head": {
            "type": "string"
          },
          "head_sequence": {
            "type": "integer"
          },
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
          "kind",
          "archived"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "branches"
  ],
  "type": "object"
}
```

## studio branch create

new draft (or --kind alternative) branch --name N whose head is --from REF (default: head of --branch)

- Side effect: write
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio branch create --name idea --input {song} --json` -> exit 0: create the draft branch idea from main (in memory with --input)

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
    "from": {
      "description": "revision id, branch name or id (its head) or named version",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "kind": {
      "description": "default draft",
      "enum": [
        "draft",
        "alternative"
      ],
      "type": "string"
    },
    "name": {
      "description": "new branch name, unique ignoring ASCII case",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "name"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "album": {
      "description": "MG-3038: only for a track of the workspace's album: id, title, track, track_title, position",
      "type": "object"
    },
    "archived": {
      "type": "boolean"
    },
    "createdAt": {
      "type": "string"
    },
    "forkedFrom": {
      "type": "string"
    },
    "head": {
      "type": "string"
    },
    "head_sequence": {
      "type": "integer"
    },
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
    "kind",
    "archived"
  ],
  "type": "object"
}
```

## studio branch switch

verify --branch and report its head, undo state and pending work (switching writes nothing)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio branch switch --branch main --input {song} --json` -> exit 0: check the main branch before working on it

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
  "required": [
    "branch"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "branch": {
      "type": "object"
    },
    "head": {
      "properties": {
        "content_hash": {
          "type": "string"
        },
        "revision": {
          "type": "string"
        },
        "sequence": {
          "type": "integer"
        }
      },
      "required": [
        "revision",
        "sequence",
        "content_hash"
      ],
      "type": "object"
    },
    "pending": {
      "properties": {
        "checkpoint": {
          "type": "string"
        },
        "draft_keys": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "proposals": {
          "type": "integer"
        },
        "sessions": {
          "type": "integer"
        },
        "tasks": {
          "type": "integer"
        }
      },
      "required": [
        "sessions",
        "tasks",
        "proposals",
        "draft_keys"
      ],
      "type": "object"
    },
    "undo": {
      "properties": {
        "can_redo": {
          "type": "boolean"
        },
        "can_undo": {
          "type": "boolean"
        },
        "redo_depth": {
          "type": "integer"
        },
        "undo_depth": {
          "type": "integer"
        }
      },
      "required": [
        "can_undo",
        "can_redo",
        "undo_depth",
        "redo_depth"
      ],
      "type": "object"
    },
    "written": {
      "type": "boolean"
    }
  },
  "required": [
    "branch",
    "head",
    "undo",
    "pending",
    "written"
  ],
  "type": "object"
}
```

## studio branch diff

compare two versions (--from REF [--to REF], default the head of --branch) by stable identity

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio branch diff --from main --to main --input {song} --json` -> exit 0: identical versions give an empty diff
- `studio branch diff --from main --to main --notes --input {song} --json` -> exit 0: list the changed notes and a note F1 per bar (none changed: every bar 1.0)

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
    "from": {
      "description": "revision id, branch name or id (its head) or named version",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "notes": {
      "description": "also list every changed note and a note F1 per bar (MG-1789, --notes)",
      "type": "boolean"
    },
    "request_bars": {
      "description": "MG-3017: the requested bars FROM-TO (from 1, both included)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "request_tracks": {
      "description": "MG-3017: the requested tracks, track numbers separated by commas (as branch merge --track)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "to": {
      "description": "revision id, branch name or id (its head) or named version",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "from"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "bars": {
      "items": {
        "properties": {
          "bar": {
            "type": "integer"
          },
          "f1": {
            "type": "number"
          },
          "from_notes": {
            "type": "integer"
          },
          "matched": {
            "type": "integer"
          },
          "to_notes": {
            "type": "integer"
          }
        },
        "required": [
          "bar",
          "from_notes",
          "to_notes",
          "matched",
          "f1"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "counts": {
      "type": "object"
    },
    "empty": {
      "type": "boolean"
    },
    "f1_rule": {
      "type": "string"
    },
    "from": {
      "type": "string"
    },
    "from_hash": {
      "type": "string"
    },
    "locks": {
      "description": "MG-3017: every track, note, chord and section locked in the older version; region locks are only counted. state speaks of notes and controller events, and of a chord's or section's own fields; subject then identity ascending",
      "items": {
        "properties": {
          "controls_changed": {
            "type": "integer"
          },
          "identity": {
            "type": "string"
          },
          "notes_changed": {
            "type": "integer"
          },
          "settings_changed": {
            "description": "tracks only: the changed track settings",
            "items": {
              "enum": [
                "locked",
                "muted",
                "solo",
                "group",
                "name",
                "program",
                "channel",
                "other"
              ],
              "type": "string"
            },
            "type": "array"
          },
          "state": {
            "enum": [
              "identical",
              "changed",
              "removed"
            ],
            "type": "string"
          },
          "subject": {
            "enum": [
              "track",
              "note",
              "chord",
              "section"
            ],
            "type": "string"
          }
        },
        "required": [
          "subject",
          "identity",
          "state",
          "notes_changed",
          "controls_changed"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "notes": {
      "items": {
        "description": "also before and after: the note's track, start, pitch, duration and velocity, or null for an added (before) or removed (after) note",
        "properties": {
          "bar": {
            "type": "integer"
          },
          "beat": {
            "type": "integer"
          },
          "fields": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "id": {
            "type": "integer"
          },
          "kind": {
            "type": "string"
          },
          "track": {
            "type": "integer"
          }
        },
        "required": [
          "id",
          "kind",
          "track",
          "bar",
          "beat",
          "fields"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "region_locks_not_checked": {
      "description": "MG-3017: the number of region locks of the older version, or null when they can't be read",
      "type": "integer"
    },
    "request": {
      "description": "MG-3017, only with --request-tracks or --request-bars; bars null when only tracks were named",
      "properties": {
        "bars": {
          "description": "[FROM, TO], or null when only tracks were named",
          "items": {
            "type": "integer"
          },
          "type": "array"
        },
        "changed_inside": {
          "type": "integer"
        },
        "changed_outside": {
          "description": "notes and controller events only; other_changes names what else changed",
          "type": "integer"
        },
        "more": {
          "type": "integer"
        },
        "other_changes": {
          "items": {
            "enum": [
              "tempo",
              "metre",
              "key",
              "chords",
              "sections",
              "tracks"
            ],
            "type": "string"
          },
          "type": "array"
        },
        "outside": {
          "items": {
            "properties": {
              "bar": {
                "type": "integer"
              },
              "track": {
                "type": "integer"
              }
            },
            "required": [
              "track",
              "bar"
            ],
            "type": "object"
          },
          "type": "array"
        },
        "took_effect": {
          "type": "boolean"
        },
        "tracks": {
          "items": {
            "type": "integer"
          },
          "type": "array"
        }
      },
      "required": [
        "tracks",
        "bars",
        "changed_inside",
        "took_effect",
        "changed_outside",
        "outside",
        "more",
        "other_changes"
      ],
      "type": "object"
    },
    "summary": {
      "type": "string"
    },
    "to": {
      "type": "string"
    },
    "to_hash": {
      "type": "string"
    }
  },
  "required": [
    "from",
    "to",
    "from_hash",
    "to_hash",
    "empty",
    "counts",
    "summary",
    "locks",
    "region_locks_not_checked"
  ],
  "type": "object"
}
```

## studio branch merge

merge --from SOURCE into the target --branch NAME (needs --base-revision unless --dry-run; conflicts: exit 7, nothing committed; musical clashes: exit 7 unless --accept-semantic; a merge that takes nothing: exit 7 ws.merge.nothing_taken)

- Side effect: write
- Needs: consent no, budget no, base revision required, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio branch merge --branch main --from main --input {song} --dry-run --json` -> exit 7: a source already contained in the target is refused with ws.merge.nothing

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "accept_semantic": {
      "description": "explicit approval of the merge's semantic findings (--accept-semantic)",
      "type": "boolean"
    },
    "answers": {
      "description": "answers to the conflicts: KEY=CHOICE,... (keep_current, take_incoming, take_base); *=CHOICE for the rest",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "bars": {
      "description": "merge only bars FROM-TO (from 1, both included, with chords and sections), as the window's bar range",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "branch": {
      "description": "branch name or id, default main",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "from": {
      "description": "revision id, branch name or id (its head) or named version",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "track": {
      "description": "merge only this track (the window's active track): its number in the target version",
      "maxLength": 19,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    }
  },
  "required": [
    "from"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "accept_semantic": {
      "type": "boolean"
    },
    "ancestor_revision": {
      "type": "string"
    },
    "answered": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "applied": {
      "type": "boolean"
    },
    "candidate": {
      "properties": {
        "author": {
          "type": "string"
        },
        "hash": {
          "type": "string"
        },
        "revision": {
          "type": "string"
        }
      },
      "type": "object"
    },
    "changed_since_draft": {
      "description": "MG-4737, MG-4929: the findings above in words; for a promotion with stale_parts, for a merge only the newer notes",
      "type": "string"
    },
    "conflicts": {
      "items": {
        "properties": {
          "identity": {
            "type": "string"
          },
          "kind": {
            "type": "string"
          },
          "reason": {
            "type": "string"
          }
        },
        "required": [
          "kind",
          "identity",
          "reason"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "incoming_revision": {
      "type": "string"
    },
    "interference": {
      "description": "MG-1240, promotions, only when there are any: parts written over chords that have changed since",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "left_out": {
      "items": {
        "properties": {
          "part": {
            "type": "string"
          },
          "reason": {
            "type": "string"
          }
        },
        "required": [
          "part",
          "reason"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "moved_sections": {
      "description": "MG-4967, promotions, only when there are any: the bars the draft writes in where another section stands now",
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "newer_notes": {
      "description": "MG-4737 (promotions), MG-4929 (merges), only when there are any: newer notes of the song that the draft or the merge takes out",
      "properties": {
        "parts": {
          "items": {
            "type": "object"
          },
          "type": "array"
        },
        "since_revision": {
          "type": "string"
        },
        "since_version": {
          "type": "integer"
        }
      },
      "required": [
        "since_version",
        "since_revision",
        "parts"
      ],
      "type": "object"
    },
    "operation": {
      "enum": [
        "merge",
        "promote"
      ],
      "type": "string"
    },
    "plan_changes": {
      "description": "MG-4737, promotions, only when there are any: what changed in the song's plan since the draft",
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "renumbered": {
      "items": {
        "properties": {
          "from": {
            "type": "integer"
          },
          "to": {
            "type": "integer"
          }
        },
        "type": "object"
      },
      "type": "array"
    },
    "result": {
      "properties": {
        "envelope_hash": {
          "type": "string"
        },
        "revision": {
          "type": "string"
        },
        "score_hash": {
          "type": "string"
        },
        "sequence": {
          "type": "integer"
        },
        "token": {
          "type": "string"
        }
      },
      "required": [
        "revision",
        "token",
        "sequence",
        "envelope_hash",
        "score_hash"
      ],
      "type": "object"
    },
    "semantic": {
      "items": {
        "properties": {
          "bar": {
            "type": "integer"
          },
          "beat": {
            "type": "number"
          },
          "evidence": {
            "type": "object"
          },
          "key": {
            "type": "string"
          },
          "kind": {
            "enum": [
              "register_collision",
              "parallel_fifths",
              "parallel_octaves",
              "chord_fit_drop"
            ],
            "type": "string"
          },
          "rule": {
            "type": "string"
          },
          "text": {
            "type": "string"
          },
          "tick": {
            "type": "integer"
          },
          "track_names": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "tracks": {
            "items": {
              "type": "integer"
            },
            "type": "array"
          }
        },
        "required": [
          "kind",
          "rule",
          "key",
          "tick",
          "bar",
          "beat",
          "tracks",
          "track_names",
          "evidence"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "stale_parts": {
      "description": "MG-3050, only when there are any: parts that would sound over other chords, another key or metre than in the version their notes come from; a warning",
      "items": {
        "properties": {
          "bars": {
            "items": {
              "type": "integer"
            },
            "type": "array"
          },
          "from": {
            "enum": [
              "song",
              "draft"
            ],
            "type": "string"
          },
          "kinds": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "track": {
            "type": "integer"
          },
          "track_name": {
            "type": "string"
          }
        },
        "required": [
          "track",
          "track_name",
          "from",
          "kinds",
          "bars"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "taken": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "target": {
      "properties": {
        "branch": {
          "type": "string"
        },
        "branch_id": {
          "type": "string"
        },
        "revision": {
          "type": "string"
        },
        "token": {
          "type": "string"
        }
      },
      "required": [
        "branch",
        "branch_id",
        "revision",
        "token"
      ],
      "type": "object"
    },
    "unread_versions": {
      "description": "MG-4930, only when newer notes were looked for and a version of the song could not be read: its number",
      "items": {
        "type": "integer"
      },
      "type": "array"
    }
  },
  "required": [
    "operation",
    "applied",
    "target",
    "incoming_revision",
    "ancestor_revision",
    "taken",
    "conflicts",
    "renumbered"
  ],
  "type": "object"
}
```

## studio branch promote

promote an assistant candidate into --branch NAME; the person names it with --promote (needs --candidate, --hash, --base-revision unless --dry-run)

- Side effect: write
- Needs: consent no, budget no, base revision required, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio branch promote --branch main --candidate main --hash none --input {song} --json` -> exit 2: without --promote nothing is promoted (studio.usage.promote)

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
    "candidate": {
      "description": "candidate revision id, or the branch whose head it is",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "hash": {
      "description": "the candidate content hash the person reviewed",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "promote": {
      "description": "the explicit promotion flag (--promote)",
      "type": "boolean"
    }
  },
  "required": [
    "candidate",
    "hash"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "accept_semantic": {
      "type": "boolean"
    },
    "ancestor_revision": {
      "type": "string"
    },
    "answered": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "applied": {
      "type": "boolean"
    },
    "candidate": {
      "properties": {
        "author": {
          "type": "string"
        },
        "hash": {
          "type": "string"
        },
        "revision": {
          "type": "string"
        }
      },
      "type": "object"
    },
    "changed_since_draft": {
      "description": "MG-4737, MG-4929: the findings above in words; for a promotion with stale_parts, for a merge only the newer notes",
      "type": "string"
    },
    "conflicts": {
      "items": {
        "properties": {
          "identity": {
            "type": "string"
          },
          "kind": {
            "type": "string"
          },
          "reason": {
            "type": "string"
          }
        },
        "required": [
          "kind",
          "identity",
          "reason"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "incoming_revision": {
      "type": "string"
    },
    "interference": {
      "description": "MG-1240, promotions, only when there are any: parts written over chords that have changed since",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "left_out": {
      "items": {
        "properties": {
          "part": {
            "type": "string"
          },
          "reason": {
            "type": "string"
          }
        },
        "required": [
          "part",
          "reason"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "moved_sections": {
      "description": "MG-4967, promotions, only when there are any: the bars the draft writes in where another section stands now",
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "newer_notes": {
      "description": "MG-4737 (promotions), MG-4929 (merges), only when there are any: newer notes of the song that the draft or the merge takes out",
      "properties": {
        "parts": {
          "items": {
            "type": "object"
          },
          "type": "array"
        },
        "since_revision": {
          "type": "string"
        },
        "since_version": {
          "type": "integer"
        }
      },
      "required": [
        "since_version",
        "since_revision",
        "parts"
      ],
      "type": "object"
    },
    "operation": {
      "enum": [
        "merge",
        "promote"
      ],
      "type": "string"
    },
    "plan_changes": {
      "description": "MG-4737, promotions, only when there are any: what changed in the song's plan since the draft",
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "renumbered": {
      "items": {
        "properties": {
          "from": {
            "type": "integer"
          },
          "to": {
            "type": "integer"
          }
        },
        "type": "object"
      },
      "type": "array"
    },
    "result": {
      "properties": {
        "envelope_hash": {
          "type": "string"
        },
        "revision": {
          "type": "string"
        },
        "score_hash": {
          "type": "string"
        },
        "sequence": {
          "type": "integer"
        },
        "token": {
          "type": "string"
        }
      },
      "required": [
        "revision",
        "token",
        "sequence",
        "envelope_hash",
        "score_hash"
      ],
      "type": "object"
    },
    "semantic": {
      "items": {
        "properties": {
          "bar": {
            "type": "integer"
          },
          "beat": {
            "type": "number"
          },
          "evidence": {
            "type": "object"
          },
          "key": {
            "type": "string"
          },
          "kind": {
            "enum": [
              "register_collision",
              "parallel_fifths",
              "parallel_octaves",
              "chord_fit_drop"
            ],
            "type": "string"
          },
          "rule": {
            "type": "string"
          },
          "text": {
            "type": "string"
          },
          "tick": {
            "type": "integer"
          },
          "track_names": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "tracks": {
            "items": {
              "type": "integer"
            },
            "type": "array"
          }
        },
        "required": [
          "kind",
          "rule",
          "key",
          "tick",
          "bar",
          "beat",
          "tracks",
          "track_names",
          "evidence"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "stale_parts": {
      "description": "MG-3050, only when there are any: parts that would sound over other chords, another key or metre than in the version their notes come from; a warning",
      "items": {
        "properties": {
          "bars": {
            "items": {
              "type": "integer"
            },
            "type": "array"
          },
          "from": {
            "enum": [
              "song",
              "draft"
            ],
            "type": "string"
          },
          "kinds": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "track": {
            "type": "integer"
          },
          "track_name": {
            "type": "string"
          }
        },
        "required": [
          "track",
          "track_name",
          "from",
          "kinds",
          "bars"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "taken": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "target": {
      "properties": {
        "branch": {
          "type": "string"
        },
        "branch_id": {
          "type": "string"
        },
        "revision": {
          "type": "string"
        },
        "token": {
          "type": "string"
        }
      },
      "required": [
        "branch",
        "branch_id",
        "revision",
        "token"
      ],
      "type": "object"
    },
    "unread_versions": {
      "description": "MG-4930, only when newer notes were looked for and a version of the song could not be read: its number",
      "items": {
        "type": "integer"
      },
      "type": "array"
    }
  },
  "required": [
    "operation",
    "applied",
    "target",
    "incoming_revision",
    "ancestor_revision",
    "taken",
    "conflicts",
    "renumbered"
  ],
  "type": "object"
}
```

## studio revision restore

append one version to --branch whose content equals --target REF (history is never rewritten)

- Side effect: write
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio revision restore --target main --input {song} --json` -> exit 7: restoring the head itself is refused with ws.restore.nothing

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
    "reason": {
      "description": "label stored with the version",
      "maxLength": 2000,
      "minLength": 1,
      "type": "string"
    },
    "target": {
      "description": "revision id, branch name or id (its head) or named version",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "target"
  ],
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
    "restored_from": {
      "properties": {
        "content_hash": {
          "type": "string"
        },
        "revision": {
          "type": "string"
        }
      },
      "required": [
        "revision",
        "content_hash"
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
      "type": "integer"
    },
    "summary": {
      "type": "string"
    },
    "token": {
      "type": "string"
    }
  },
  "required": [
    "branch",
    "revision",
    "sequence",
    "token",
    "content_hash",
    "score_hash",
    "restored_from",
    "summary"
  ],
  "type": "object"
}
```

## studio revision show

facts of one version (--revision ID, default the head of --branch): hashes, operation, author, parents

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio revision show --input {song} --json` -> exit 0: facts of the head of main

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
    "revision": {
      "description": "revision id",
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
    "album": {
      "description": "MG-3038: only for a track of the workspace's album: id, title, track, track_title, position",
      "type": "object"
    },
    "author": {
      "type": "string"
    },
    "author_type": {
      "type": "string"
    },
    "branch": {
      "type": "string"
    },
    "branch_name": {
      "type": "string"
    },
    "content_hash": {
      "type": "string"
    },
    "created_at": {
      "type": "string"
    },
    "draft": {
      "description": "MG-4147: only for an approval naming its draft: revision, hash",
      "type": "object"
    },
    "draft_model": {
      "type": "string"
    },
    "draft_role": {
      "type": "string"
    },
    "edited": {
      "type": "boolean"
    },
    "note_difference": {
      "description": "MG-5376: only for a version made by undo or redo: action, before, after, applied, and the ids of the added, removed and changed notes; when a version can't be read, action and an error with code and message",
      "type": "object"
    },
    "notes": {
      "type": "integer"
    },
    "operation": {
      "type": "string"
    },
    "parents": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "plan_audit_id": {
      "type": "integer"
    },
    "plan_model": {
      "type": "string"
    },
    "provider": {
      "type": "object"
    },
    "reason": {
      "type": "string"
    },
    "restore_target": {
      "type": "string"
    },
    "revision": {
      "type": "string"
    },
    "role": {
      "type": "string"
    },
    "score_hash": {
      "type": "string"
    },
    "sequence": {
      "type": "integer"
    },
    "token": {
      "type": "string"
    },
    "tracks": {
      "type": "integer"
    }
  },
  "required": [
    "revision",
    "sequence",
    "token",
    "branch",
    "content_hash",
    "score_hash",
    "operation",
    "author",
    "author_type",
    "parents",
    "created_at"
  ],
  "type": "object"
}
```

## studio history list

versions of --branch newest first along first parents (--limit 1..1000, default 50)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio history list --input {song} --json` -> exit 0: the versions of main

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
    "limit": {
      "description": "1..1000, default 50",
      "maxLength": 19,
      "minLength": 1,
      "pattern": "^[0-9]+$",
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
    "revisions": {
      "items": {
        "properties": {
          "author": {
            "type": "string"
          },
          "branch": {
            "type": "string"
          },
          "draft": {
            "type": "object"
          },
          "draft_model": {
            "type": "string"
          },
          "draft_role": {
            "type": "string"
          },
          "edited": {
            "type": "boolean"
          },
          "id": {
            "type": "string"
          },
          "sequence": {
            "type": "integer"
          },
          "token": {
            "type": "string"
          }
        },
        "required": [
          "id",
          "sequence",
          "token",
          "branch",
          "author"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "branch",
    "revisions"
  ],
  "type": "object"
}
```

## studio history search

search every version by author kind, role, provider, model, time, instrument, section, decision or branch (newest first, paged)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio history search --author user --input {song} --json` -> exit 0: versions made by the person

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "author": {
      "enum": [
        "user",
        "agent",
        "system"
      ],
      "type": "string"
    },
    "before": {
      "description": "cursor: versions with a smaller sequence",
      "maxLength": 19,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "branch": {
      "description": "only versions recorded on this branch",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "decision": {
      "enum": [
        "approve",
        "reject",
        "revise",
        "promote",
        "restore",
        "merge",
        "lock",
        "detach_plan"
      ],
      "type": "string"
    },
    "instrument": {
      "description": "trk:<id>, program:<0..127> or a track name",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "limit": {
      "description": "1..1000, default 200",
      "maxLength": 19,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "model": {
      "description": "model label",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "provider": {
      "description": "provider profile",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "role": {
      "description": "assistant role",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "section": {
      "description": "bar:<n> or a section label",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "since": {
      "description": "UTC time, inclusive",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "until": {
      "description": "UTC time, inclusive",
      "maxLength": 32,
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
    "entries": {
      "items": {
        "properties": {
          "author_type": {
            "type": "string"
          },
          "branch": {
            "type": "string"
          },
          "operation": {
            "type": "string"
          },
          "revision": {
            "type": "string"
          },
          "sequence": {
            "type": "integer"
          }
        },
        "required": [
          "sequence",
          "revision",
          "branch",
          "author_type",
          "operation"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "examined": {
      "type": "integer"
    },
    "next": {
      "type": "integer"
    }
  },
  "required": [
    "entries",
    "examined"
  ],
  "type": "object"
}
```

## studio storage cleanup

assistants' drafts and why each is kept; --drafts previews their removal, --confirm CODE removes them for good (changes never merged only with --lose-unmerged)

- Side effect: write
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio storage cleanup --input {song} --json` -> exit 0: the assistants' drafts of the song (none in a new one)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch name or id, default main (only for the revision named in the answer)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "confirm": {
      "description": "the code of the preview; removes exactly those drafts, for good",
      "maxLength": 64,
      "minLength": 64,
      "type": "string"
    },
    "drafts": {
      "description": "drafts to remove: version ids or branch names, separated by commas; without --confirm only a preview",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "lose_unmerged": {
      "description": "a yes of its own to losing changes that were never merged (--lose-unmerged)",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "drafts": {
      "items": {
        "properties": {
          "branch": {
            "type": "string"
          },
          "left_over": {
            "description": "MG-4263: only for a draft that was taken in part: the changes that only it holds",
            "properties": {
              "items": {
                "items": {
                  "type": "string"
                },
                "type": "array"
              },
              "not_in": {
                "type": "string"
              },
              "parts": {
                "items": {
                  "properties": {
                    "bars": {
                      "type": "string"
                    },
                    "changes": {
                      "type": "integer"
                    },
                    "track": {
                      "type": "integer"
                    }
                  },
                  "type": "object"
                },
                "type": "array"
              },
              "text": {
                "type": "string"
              },
              "unknown": {
                "type": "string"
              }
            },
            "required": [
              "not_in",
              "items",
              "parts",
              "text"
            ],
            "type": "object"
          },
          "reasons": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "rejected": {
            "type": "boolean"
          },
          "removable": {
            "type": "boolean"
          },
          "revision": {
            "type": "string"
          },
          "role": {
            "type": "string"
          }
        },
        "required": [
          "revision",
          "branch",
          "role",
          "rejected",
          "removable",
          "reasons"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "needs_lose_unmerged": {
      "type": "boolean"
    },
    "plan": {
      "properties": {
        "branches": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "code": {
          "type": "string"
        },
        "content_items": {
          "type": "integer"
        },
        "freed_bytes": {
          "type": "integer"
        },
        "losses": {
          "items": {
            "properties": {
              "branch": {
                "type": "string"
              },
              "left_over": {
                "type": "object"
              },
              "revision": {
                "type": "string"
              }
            },
            "type": "object"
          },
          "type": "array"
        },
        "revisions": {
          "items": {
            "type": "string"
          },
          "type": "array"
        }
      },
      "required": [
        "revisions",
        "branches",
        "content_items",
        "freed_bytes",
        "losses",
        "code"
      ],
      "type": "object"
    },
    "removed": {
      "type": "boolean"
    }
  },
  "required": [
    "drafts",
    "removed"
  ],
  "type": "object"
}
```

## studio plan show

plan state (none | attached | detached), canonical plan text and detach reason of the head or --revision

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio plan show --input {song} --json` -> exit 0: the plan of the head of main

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
    "revision": {
      "description": "revision id",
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
    "detach_reason": {
      "type": "string"
    },
    "plan_state": {
      "enum": [
        "none",
        "attached",
        "detached"
      ],
      "type": "string"
    },
    "plan_text": {
      "type": "string"
    },
    "revision": {
      "type": "string"
    }
  },
  "required": [
    "revision",
    "plan_state"
  ],
  "type": "object"
}
```

## studio plan lint

parse, validation and lint findings of --mgl FILE with locations and fix hints (no song needed; errors exit 4 or 5)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio plan lint --mgl {song} --json` -> exit 5: lint a plan file: a lint error (here the reference plan's BASS register outside its role gate) exits 5 with the located findings

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "mgl": {
      "description": "the MGL plan file (MGL text or MGL JSON, at most 1 MiB)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "mgl"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "diagnostics": {
      "items": {
        "properties": {
          "code": {
            "type": "string"
          },
          "column": {
            "type": "integer"
          },
          "fixes": {
            "description": "MG-750 machine-applicable fixes (offered, never applied), present when one exists",
            "items": {
              "properties": {
                "edits": {
                  "items": {
                    "type": "object"
                  },
                  "type": "array"
                },
                "rationale": {
                  "type": "string"
                }
              },
              "required": [
                "rationale",
                "edits"
              ],
              "type": "object"
            },
            "type": "array"
          },
          "hint": {
            "type": "string"
          },
          "line": {
            "type": "integer"
          },
          "message": {
            "type": "string"
          },
          "path": {
            "type": "string"
          },
          "severity": {
            "enum": [
              "error",
              "warning",
              "note"
            ],
            "type": "string"
          },
          "source": {
            "enum": [
              "parse",
              "validation",
              "lint",
              "compile"
            ],
            "type": "string"
          }
        },
        "required": [
          "source",
          "code",
          "severity",
          "line",
          "column",
          "path",
          "message",
          "hint"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "errors": {
      "type": "integer"
    },
    "file": {
      "type": "string"
    },
    "lint_rules_run": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "lint_rules_skipped": {
      "items": {
        "properties": {
          "reason": {
            "type": "string"
          },
          "rule": {
            "type": "string"
          }
        },
        "required": [
          "rule",
          "reason"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "sha256": {
      "type": "string"
    },
    "warnings": {
      "type": "integer"
    }
  },
  "required": [
    "file",
    "sha256",
    "errors",
    "warnings",
    "diagnostics",
    "lint_rules_run",
    "lint_rules_skipped"
  ],
  "type": "object"
}
```

## studio plan diff

how the song would change if --mgl FILE were applied with --seed (by track and by section); writes nothing

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio plan diff --mgl {song} --input {song} --json` -> exit 5: a plan with a lint error is refused before any compile (exit 5); a clean plan prints the change by track and section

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
    "melody_metrics": {
      "description": "MG-2304: add the melody-category registry metrics of the song and of the plan's preview, with their deltas (--melody-metrics)",
      "type": "boolean"
    },
    "mgl": {
      "description": "the MGL plan file (MGL text or MGL JSON, at most 1 MiB)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "mgl"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "change": {
      "properties": {
        "by_section": {
          "items": {
            "properties": {
              "added": {
                "type": "integer"
              },
              "label": {
                "type": "string"
              },
              "modified": {
                "type": "integer"
              },
              "moved": {
                "type": "integer"
              },
              "removed": {
                "type": "integer"
              },
              "start_bar": {
                "type": "integer"
              }
            },
            "required": [
              "label",
              "start_bar",
              "added",
              "removed",
              "modified",
              "moved"
            ],
            "type": "object"
          },
          "type": "array"
        },
        "by_track": {
          "items": {
            "properties": {
              "added": {
                "type": "integer"
              },
              "modified": {
                "type": "integer"
              },
              "moved": {
                "type": "integer"
              },
              "name": {
                "type": "string"
              },
              "removed": {
                "type": "integer"
              },
              "track": {
                "type": "integer"
              }
            },
            "required": [
              "track",
              "name",
              "added",
              "removed",
              "modified",
              "moved"
            ],
            "type": "object"
          },
          "type": "array"
        },
        "chords": {
          "type": "integer"
        },
        "locks": {
          "type": "integer"
        },
        "plan_changed": {
          "type": "boolean"
        },
        "sections": {
          "type": "integer"
        },
        "summary": {
          "type": "string"
        },
        "tracks": {
          "type": "integer"
        }
      },
      "required": [
        "by_track",
        "by_section",
        "tracks",
        "chords",
        "sections",
        "locks",
        "plan_changed",
        "summary"
      ],
      "type": "object"
    },
    "engine_swap_count": {
      "description": "in how many parts of a section another engine than the asked one played, or none",
      "minimum": 0,
      "type": "integer"
    },
    "engine_swaps": {
      "description": "when there are any: track, section, bars, asked and played engine, reason",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "file": {
      "type": "string"
    },
    "from_hash": {
      "type": "string"
    },
    "melody_metrics": {
      "description": "MG-2304, only with --melody-metrics: the melody-category registry metrics before and after (normalized, registry order)",
      "properties": {
        "rows": {
          "items": {
            "description": "also before, after and delta (number, or null when unknown)",
            "properties": {
              "metric": {
                "type": "string"
              },
              "unknown_after": {
                "type": "boolean"
              },
              "unknown_before": {
                "type": "boolean"
              }
            },
            "required": [
              "metric",
              "unknown_before",
              "unknown_after"
            ],
            "type": "object"
          },
          "type": "array"
        },
        "seed": {
          "type": "integer"
        }
      },
      "required": [
        "seed",
        "rows"
      ],
      "type": "object"
    },
    "music_hash": {
      "type": "string"
    },
    "seed": {
      "type": "integer"
    },
    "sha256": {
      "type": "string"
    },
    "to_hash": {
      "type": "string"
    },
    "warnings": {
      "items": {
        "type": "string"
      },
      "type": "array"
    }
  },
  "required": [
    "file",
    "sha256",
    "seed",
    "from_hash",
    "to_hash",
    "music_hash",
    "change",
    "warnings"
  ],
  "type": "object"
}
```

## studio plan response

what one control of --mgl FILE changes: the plan is made with the control at --from and at --to with one --seed, and each part gets its changes per bar and, apart from them, why the control does not reach it; writes nothing

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio plan response --mgl {song} --param loudness --from 0 --to 1 --json` -> exit 2: loudness is no control of a plan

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
    "from": {
      "description": "the first value: 0 to 1 (velocity 0 to 2)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "mgl": {
      "description": "the MGL plan file (MGL text or MGL JSON, at most 1 MiB)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "param": {
      "description": "density (the share of notes kept), energy, tension, velocity or swing",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "probe": {
      "description": "add the test part of plan set --probe; without it swing is set nowhere",
      "type": "boolean"
    },
    "section": {
      "description": "set energy or tension only in sections of this name",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "to": {
      "description": "the second value",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "mgl",
    "param",
    "from",
    "to"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "engine_swap_count": {
      "description": "in how many parts of a section another engine than the asked one played, or none",
      "minimum": 0,
      "type": "integer"
    },
    "engine_swaps": {
      "description": "when there are any: track, section, bars, asked and played engine, reason",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "from": {
      "type": "number"
    },
    "param": {
      "type": "string"
    },
    "plan_lines_changed": {
      "items": {
        "description": "line, a, b",
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.plan.response/1"
      ],
      "type": "string"
    },
    "seed": {
      "type": "integer"
    },
    "status": {
      "enum": [
        "ok",
        "unavailable"
      ],
      "type": "string"
    },
    "text": {
      "description": "one line per part and per cause",
      "type": "string"
    },
    "to": {
      "type": "number"
    },
    "tracks": {
      "items": {
        "description": "name, role, engine, result (changed, same), causes (inactive, not_set, overridden, rounded, unchanged_at_seed), effective values per section, inside and outside totals, and bars: added, removed, length_changed, velocity_changed (counts of notes), paired_velocity_change, notes_per_quarter_a and _b",
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "param",
    "from",
    "to",
    "seed",
    "status",
    "plan_lines_changed",
    "tracks",
    "text"
  ],
  "type": "object"
}
```

## studio plan apply

check, compile (--seed) and commit --mgl FILE as the next version (needs --base-revision unless --dry-run; --replace to replace music not from the current plan)

- Side effect: write
- Needs: consent no, budget no, base revision required, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio plan apply --mgl {song} --input {song} --replace --dry-run --json` -> exit 5: dry run on a copy: a plan with a lint error is refused (exit 5) and nothing is written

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
    "guard_pad_bass": {
      "description": "MG-1544: repair a stuck pad or bass line and list each repair; stored with the song, so later versions keep it. On for a song that has no note yet, else the stored setting (--guard-pad-bass, or --guard-pad-bass false)",
      "type": "boolean"
    },
    "made_from": {
      "description": "MG-4772: the version (id or token) the plan was made from; when the song has changed since, nothing is written and the changes are named (--made-from)",
      "maxLength": 160,
      "minLength": 1,
      "type": "string"
    },
    "mgl": {
      "description": "the MGL plan file (MGL text or MGL JSON, at most 1 MiB)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "plan_audit_id": {
      "description": "MG-1236: the provider audit row of the exchange that wrote this plan; its model label and id are recorded with the version (--plan-audit-id)",
      "pattern": "^[1-9][0-9]{0,17}$",
      "type": "string"
    },
    "replace": {
      "description": "replace music that did not come from the current plan, and drop words fitted to the melody (--replace)",
      "type": "boolean"
    }
  },
  "required": [
    "mgl"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "change": {
      "properties": {
        "by_section": {
          "items": {
            "properties": {
              "added": {
                "type": "integer"
              },
              "label": {
                "type": "string"
              },
              "modified": {
                "type": "integer"
              },
              "moved": {
                "type": "integer"
              },
              "removed": {
                "type": "integer"
              },
              "start_bar": {
                "type": "integer"
              }
            },
            "required": [
              "label",
              "start_bar",
              "added",
              "removed",
              "modified",
              "moved"
            ],
            "type": "object"
          },
          "type": "array"
        },
        "by_track": {
          "items": {
            "properties": {
              "added": {
                "type": "integer"
              },
              "modified": {
                "type": "integer"
              },
              "moved": {
                "type": "integer"
              },
              "name": {
                "type": "string"
              },
              "removed": {
                "type": "integer"
              },
              "track": {
                "type": "integer"
              }
            },
            "required": [
              "track",
              "name",
              "added",
              "removed",
              "modified",
              "moved"
            ],
            "type": "object"
          },
          "type": "array"
        },
        "chords": {
          "type": "integer"
        },
        "locks": {
          "type": "integer"
        },
        "plan_changed": {
          "type": "boolean"
        },
        "sections": {
          "type": "integer"
        },
        "summary": {
          "type": "string"
        },
        "tracks": {
          "type": "integer"
        }
      },
      "required": [
        "by_track",
        "by_section",
        "tracks",
        "chords",
        "sections",
        "locks",
        "plan_changed",
        "summary"
      ],
      "type": "object"
    },
    "content_hash": {
      "type": "string"
    },
    "engine_swap_count": {
      "description": "in how many parts of a section another engine than the asked one played, or none",
      "minimum": 0,
      "type": "integer"
    },
    "engine_swaps": {
      "description": "when there are any: track, section, bars, asked and played engine, reason",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "file": {
      "type": "string"
    },
    "music_hash": {
      "type": "string"
    },
    "pad_bass_repairs": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "plan_audit_id": {
      "type": "integer"
    },
    "plan_state": {
      "type": "string"
    },
    "revision": {
      "type": "string"
    },
    "score_hash": {
      "type": "string"
    },
    "seed": {
      "type": "integer"
    },
    "sequence": {
      "type": "integer"
    },
    "sha256": {
      "type": "string"
    },
    "token": {
      "type": "string"
    },
    "versions": {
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
    "file",
    "sha256",
    "seed",
    "revision",
    "token",
    "sequence",
    "content_hash",
    "score_hash",
    "music_hash",
    "plan_state",
    "versions",
    "change",
    "warnings"
  ],
  "type": "object"
}
```

## studio edit apply

apply the note edit operations of --ops FILE (add, remove, modify, move, quantize, transpose by note id; at most 512) as one version with the piano roll's rules (needs --base-revision unless --dry-run)

- Side effect: write
- Needs: consent no, budget no, base revision required, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio edit apply --ops {outdir}/missing-ops.json --input {song} --dry-run --json` -> exit 3: an op file that cannot be read exits 3 and writes nothing (ops name notes by id from studio snapshot --out song.json)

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
    "ops": {
      "description": "the op file (JSON, docs/cli/schema/edit-ops.schema.json)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "ops"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "changed": {
      "properties": {
        "added": {
          "items": {
            "type": "integer"
          },
          "type": "array"
        },
        "modified": {
          "items": {
            "type": "integer"
          },
          "type": "array"
        },
        "removed": {
          "items": {
            "type": "integer"
          },
          "type": "array"
        }
      },
      "required": [
        "added",
        "removed",
        "modified"
      ],
      "type": "object"
    },
    "content_hash": {
      "type": "string"
    },
    "file": {
      "type": "string"
    },
    "ops": {
      "type": "integer"
    },
    "revision": {
      "type": "string"
    },
    "score_hash": {
      "type": "string"
    },
    "sequence": {
      "type": "integer"
    },
    "sha256": {
      "type": "string"
    },
    "summary": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "token": {
      "type": "string"
    }
  },
  "required": [
    "file",
    "sha256",
    "ops",
    "revision",
    "token",
    "sequence",
    "content_hash",
    "score_hash",
    "changed",
    "summary"
  ],
  "type": "object"
}
```

## studio edit tuning

set how low the bass and the guitars of the song may play (--tuning drop_d, drop_c_sharp, drop_c or standard) as one version; no note changes (needs --base-revision unless --dry-run)

- Side effect: write
- Needs: consent no, budget no, base revision required, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio edit tuning --tuning drop_c --input {song} --dry-run --json` -> exit 0: the bass may go down to C1 and the guitars to C2 (dry run on a copy)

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
    "tuning": {
      "description": "standard removes the tuning",
      "enum": [
        "drop_d",
        "drop_c_sharp",
        "drop_c",
        "standard"
      ],
      "type": "string"
    }
  },
  "required": [
    "tuning"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "content_hash": {
      "type": "string"
    },
    "revision": {
      "type": "string"
    },
    "score_hash": {
      "type": "string"
    },
    "sequence": {
      "type": "integer"
    },
    "token": {
      "type": "string"
    },
    "tuning": {
      "type": "string"
    }
  },
  "required": [
    "tuning",
    "revision",
    "token",
    "sequence",
    "content_hash",
    "score_hash"
  ],
  "type": "object"
}
```

## studio edit hook

mark bars of one part as the hook of the song (--track ID --start-bar N --end-bar N, bars from 0, end not included) or remove the mark (--clear) as one version; no note changes (needs --base-revision unless --dry-run)

- Side effect: write
- Needs: consent no, budget no, base revision required, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio edit hook --clear --input {song} --dry-run --json` -> exit 5: a song without a hook mark has nothing to remove (studio.validation.hook); nothing is written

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
    "clear": {
      "description": "remove the mark; given alone",
      "type": "boolean"
    },
    "end_bar": {
      "description": "bar after the last one",
      "maxLength": 10,
      "minLength": 1,
      "type": "string"
    },
    "start_bar": {
      "description": "first bar, from 0",
      "maxLength": 10,
      "minLength": 1,
      "type": "string"
    },
    "track": {
      "description": "id of the part",
      "maxLength": 20,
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
    "content_hash": {
      "type": "string"
    },
    "declared_hook": {
      "description": "the hook the song has now, as in studio melody recurrence",
      "type": "object"
    },
    "revision": {
      "type": "string"
    },
    "score_hash": {
      "type": "string"
    },
    "sequence": {
      "type": "integer"
    },
    "token": {
      "type": "string"
    }
  },
  "required": [
    "declared_hook",
    "revision",
    "token",
    "sequence",
    "content_hash",
    "score_hash"
  ],
  "type": "object"
}
```

## studio lock list

locked tracks, sections, notes, chords and region locks of the head or --revision

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio lock list --input {song} --json` -> exit 0: the locks of the head of main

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
    "revision": {
      "description": "revision id",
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
    "chords": {
      "items": {
        "properties": {
          "index": {
            "type": "integer"
          },
          "symbol": {
            "type": "string"
          }
        },
        "required": [
          "index",
          "symbol"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "notes": {
      "items": {
        "type": "integer"
      },
      "type": "array"
    },
    "regions": {
      "items": {
        "properties": {
          "end": {
            "type": "integer"
          },
          "id": {
            "type": "string"
          },
          "kinds": {
            "type": "string"
          },
          "reason": {
            "type": "string"
          },
          "scope": {
            "type": "string"
          },
          "start": {
            "type": "integer"
          },
          "text": {
            "type": "string"
          },
          "tracks": {
            "items": {
              "type": "integer"
            },
            "type": "array"
          }
        },
        "required": [
          "id",
          "start",
          "end",
          "tracks",
          "kinds",
          "reason",
          "scope",
          "text"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "revision": {
      "type": "string"
    },
    "sections": {
      "items": {
        "properties": {
          "bars": {
            "type": "integer"
          },
          "label": {
            "type": "string"
          },
          "start_bar": {
            "type": "integer"
          }
        },
        "required": [
          "label",
          "start_bar",
          "bars"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "tracks": {
      "items": {
        "properties": {
          "id": {
            "type": "integer"
          },
          "name": {
            "type": "string"
          }
        },
        "required": [
          "id",
          "name"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "revision",
    "tracks",
    "sections",
    "notes",
    "chords",
    "regions"
  ],
  "type": "object"
}
```

## studio lock add

lock a track (--track ID), section (--section LABEL), region (--kind region [--scope section|track|chord|note|range] with --section LABEL or --start-bar A --end-bar B [--tracks IDS], --reason TEXT, as the Region Lock panel), notes (--notes IDS) or chord (--chord INDEX) as one lock_change version (needs --base-revision unless --dry-run)

- Side effect: write
- Needs: consent no, budget no, base revision required, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio lock add --kind region --start-bar 0 --end-bar 1 --reason approved opening --input {song} --dry-run --json` -> exit 0: lock bar 1 on every track (dry run on a copy)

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
    "chord": {
      "description": "chord index (kind chord)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "end_bar": {
      "description": "end bar, exclusive (kind region, add)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "kind": {
      "enum": [
        "track",
        "section",
        "region",
        "note",
        "chord"
      ],
      "type": "string"
    },
    "lock": {
      "description": "region lock id rlN (kind region, remove)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "notes": {
      "description": "note ids ID,ID,... (kind note)",
      "maxLength": 65536,
      "minLength": 1,
      "type": "string"
    },
    "reason": {
      "description": "why the region is locked (kind region, add)",
      "maxLength": 200,
      "minLength": 1,
      "type": "string"
    },
    "scope": {
      "description": "what a region lock protects, as the Region Lock panel (kind region, add; default range)",
      "enum": [
        "section",
        "track",
        "chord",
        "note",
        "range"
      ],
      "type": "string"
    },
    "section": {
      "description": "section label (kind section; kind region with scope section)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "start_bar": {
      "description": "first bar, 0-based (kind region, add)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "track": {
      "description": "track id, track name or id:N (kind track)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "tracks": {
      "description": "track ids ID,ID,... (kind region, add; default all)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "kind"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "content_hash": {
      "type": "string"
    },
    "kind": {
      "type": "string"
    },
    "lock": {
      "type": "string"
    },
    "revision": {
      "type": "string"
    },
    "score_hash": {
      "type": "string"
    },
    "sequence": {
      "type": "integer"
    },
    "token": {
      "type": "string"
    }
  },
  "required": [
    "kind",
    "lock",
    "revision",
    "token",
    "sequence",
    "content_hash",
    "score_hash"
  ],
  "type": "object"
}
```

## studio lock remove

unlock a track, section, region lock (--lock ID), notes or chord as one lock_change version; a command line clears a lock only with --allow-lock-override

- Side effect: write
- Needs: consent no, budget no, base revision required, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio lock remove --kind region --lock rl1 --input {song} --dry-run --json` -> exit 5: removing a region lock the song does not have exits 5 and writes nothing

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
    "chord": {
      "description": "chord index (kind chord)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "end_bar": {
      "description": "end bar, exclusive (kind region, add)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "kind": {
      "enum": [
        "track",
        "section",
        "region",
        "note",
        "chord"
      ],
      "type": "string"
    },
    "lock": {
      "description": "region lock id rlN (kind region, remove)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "notes": {
      "description": "note ids ID,ID,... (kind note)",
      "maxLength": 65536,
      "minLength": 1,
      "type": "string"
    },
    "reason": {
      "description": "why the region is locked (kind region, add)",
      "maxLength": 200,
      "minLength": 1,
      "type": "string"
    },
    "scope": {
      "description": "what a region lock protects, as the Region Lock panel (kind region, add; default range)",
      "enum": [
        "section",
        "track",
        "chord",
        "note",
        "range"
      ],
      "type": "string"
    },
    "section": {
      "description": "section label (kind section; kind region with scope section)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "start_bar": {
      "description": "first bar, 0-based (kind region, add)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "track": {
      "description": "track id, track name or id:N (kind track)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "tracks": {
      "description": "track ids ID,ID,... (kind region, add; default all)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "kind"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "content_hash": {
      "type": "string"
    },
    "kind": {
      "type": "string"
    },
    "lock": {
      "type": "string"
    },
    "revision": {
      "type": "string"
    },
    "score_hash": {
      "type": "string"
    },
    "sequence": {
      "type": "integer"
    },
    "token": {
      "type": "string"
    }
  },
  "required": [
    "kind",
    "lock",
    "revision",
    "token",
    "sequence",
    "content_hash",
    "score_hash"
  ],
  "type": "object"
}
```

## studio private list

the private marks of a song (track, bars, section or whole song) and whether AI features get it

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio private list --input {song} --json` -> exit 0: a song without marks: state none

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
    "ai": {
      "description": "whether an AI feature gets this song",
      "type": "string"
    },
    "mark": {
      "description": "number of the new mark",
      "type": "string"
    },
    "marks": {
      "items": {
        "properties": {
          "at": {
            "type": "string"
          },
          "by": {
            "type": "string"
          },
          "end": {
            "type": "integer"
          },
          "id": {
            "type": "string"
          },
          "kind": {
            "type": "string"
          },
          "start": {
            "type": "integer"
          },
          "text": {
            "type": "string"
          },
          "tracks": {
            "items": {
              "type": "integer"
            },
            "type": "array"
          }
        },
        "required": [
          "id",
          "kind",
          "tracks",
          "start",
          "end",
          "by",
          "at",
          "text"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "notice": {
      "type": "string"
    },
    "state": {
      "description": "none, parts, whole_song, unsettled or unreadable",
      "type": "string"
    }
  },
  "required": [
    "state",
    "marks",
    "ai"
  ],
  "type": "object"
}
```

## studio private add

mark a part private: --kind song, --kind track --tracks IDS, --kind section --section LABEL, or --kind bars --start-bar A --end-bar B [--tracks IDS] (bars from 0, end not included); no AI feature gets a song with a mark

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio private add --kind song --input {song} --dry-run --json` -> exit 0: mark the whole song private (dry run on a copy)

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
    "end_bar": {
      "description": "bar after the last one (kind bars)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "kind": {
      "enum": [
        "song",
        "track",
        "section",
        "bars"
      ],
      "type": "string"
    },
    "section": {
      "description": "section label (kind section)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "start_bar": {
      "description": "first bar, from 0 (kind bars)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "tracks": {
      "description": "track ids ID,ID,... (kind track; kind bars, default all)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "kind"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "ai": {
      "description": "whether an AI feature gets this song",
      "type": "string"
    },
    "mark": {
      "description": "number of the new mark",
      "type": "string"
    },
    "marks": {
      "items": {
        "properties": {
          "at": {
            "type": "string"
          },
          "by": {
            "type": "string"
          },
          "end": {
            "type": "integer"
          },
          "id": {
            "type": "string"
          },
          "kind": {
            "type": "string"
          },
          "start": {
            "type": "integer"
          },
          "text": {
            "type": "string"
          },
          "tracks": {
            "items": {
              "type": "integer"
            },
            "type": "array"
          }
        },
        "required": [
          "id",
          "kind",
          "tracks",
          "start",
          "end",
          "by",
          "at",
          "text"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "notice": {
      "type": "string"
    },
    "state": {
      "description": "none, parts, whole_song, unsettled or unreadable",
      "type": "string"
    }
  },
  "required": [
    "state",
    "marks",
    "ai"
  ],
  "type": "object"
}
```

## studio private remove

remove a private mark (--mark ID, see studio private list); --confirm-visible-to-ai says that AI features may get the part again; asks for a typed yes at a terminal, refused without one

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio private remove --mark pm1 --confirm-visible-to-ai --input {song} --dry-run --json` -> exit 7: a song without this mark refuses (private.no_mark) and writes nothing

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
    "confirm_visible_to_ai": {
      "description": "AI features may get the part again",
      "type": "boolean"
    },
    "mark": {
      "description": "number of the mark, pmN",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "mark"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "ai": {
      "description": "whether an AI feature gets this song",
      "type": "string"
    },
    "mark": {
      "description": "number of the new mark",
      "type": "string"
    },
    "marks": {
      "items": {
        "properties": {
          "at": {
            "type": "string"
          },
          "by": {
            "type": "string"
          },
          "end": {
            "type": "integer"
          },
          "id": {
            "type": "string"
          },
          "kind": {
            "type": "string"
          },
          "start": {
            "type": "integer"
          },
          "text": {
            "type": "string"
          },
          "tracks": {
            "items": {
              "type": "integer"
            },
            "type": "array"
          }
        },
        "required": [
          "id",
          "kind",
          "tracks",
          "start",
          "end",
          "by",
          "at",
          "text"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "notice": {
      "type": "string"
    },
    "state": {
      "description": "none, parts, whole_song, unsettled or unreadable",
      "type": "string"
    }
  },
  "required": [
    "state",
    "marks",
    "ai"
  ],
  "type": "object"
}
```

## studio private settle

settle marks that can't be read or lost their place: they become one mark on the whole song; --open-to-ai instead opens a restored copy that is closed to AI, and marks of its own stay; asks for a typed yes at a terminal, refused without one

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio private settle --input {song} --dry-run --json` -> exit 7: a song without marks has nothing to settle (private.no_mark)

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
    "open_to_ai": {
      "description": "open a restored copy that is closed to AI",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "ai": {
      "description": "whether an AI feature gets this song",
      "type": "string"
    },
    "mark": {
      "description": "number of the new mark",
      "type": "string"
    },
    "marks": {
      "items": {
        "properties": {
          "at": {
            "type": "string"
          },
          "by": {
            "type": "string"
          },
          "end": {
            "type": "integer"
          },
          "id": {
            "type": "string"
          },
          "kind": {
            "type": "string"
          },
          "start": {
            "type": "integer"
          },
          "text": {
            "type": "string"
          },
          "tracks": {
            "items": {
              "type": "integer"
            },
            "type": "array"
          }
        },
        "required": [
          "id",
          "kind",
          "tracks",
          "start",
          "end",
          "by",
          "at",
          "text"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "notice": {
      "type": "string"
    },
    "state": {
      "description": "none, parts, whole_song, unsettled or unreadable",
      "type": "string"
    }
  },
  "required": [
    "state",
    "marks",
    "ai"
  ],
  "type": "object"
}
```

## studio lyric fit

fit marked words (--lyrics TEXT: syllables split by '-', a stressed one led by ') to the notes of one part (--track ID) and keep them in the song as one version; every note stays as it is; shows the stress share and the left-out syllables (needs --base-revision unless --dry-run)

- Side effect: write
- Needs: consent no, budget no, base revision required, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio lyric fit --track 999999 --lyrics 'ev-ery 'night --input {song} --dry-run --json` -> exit 5: a part id the song does not have is refused (studio.validation.lyric); nothing is written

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
    "lyrics": {
      "description": "the marked words",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "track": {
      "description": "id of the part",
      "maxLength": 20,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "track",
    "lyrics"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "content_hash": {
      "type": "string"
    },
    "groups": {
      "items": {
        "properties": {
          "bar": {
            "description": "1-based bar of the first note",
            "type": "integer"
          },
          "notes": {
            "type": "integer"
          },
          "stressed": {
            "type": "boolean"
          },
          "text": {
            "type": "string"
          },
          "tick": {
            "type": "integer"
          }
        },
        "required": [
          "text",
          "stressed",
          "bar",
          "notes",
          "tick"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "left_out": {
      "type": "integer"
    },
    "left_out_text": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "name": {
      "type": "string"
    },
    "revision": {
      "description": "the new version; absent on a dry run, as are token and sequence",
      "type": "string"
    },
    "score_hash": {
      "type": "string"
    },
    "sequence": {
      "type": "integer"
    },
    "set": {
      "type": "integer"
    },
    "share": {
      "description": "absent when no set syllable is stressed",
      "type": "number"
    },
    "stress_marks": {
      "type": "boolean"
    },
    "stressed": {
      "type": "integer"
    },
    "stressed_on_strong": {
      "type": "integer"
    },
    "text": {
      "description": "the report lines",
      "type": "string"
    },
    "token": {
      "type": "string"
    },
    "track": {
      "type": "integer"
    }
  },
  "required": [
    "track",
    "name",
    "set",
    "left_out",
    "left_out_text",
    "stressed",
    "stressed_on_strong",
    "stress_marks",
    "groups",
    "text"
  ],
  "type": "object"
}
```

## studio part add

write one new part that follows the chords, sections and tempo of the song, as a proposal (--role pad [--name TEXT] [--engine ID] [--section LABEL ...] [--seed N]); every other part stays as it is (needs --base-revision unless --dry-run)

- Side effect: write
- Needs: consent no, budget no, base revision required, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio part add --role pad --input {song} --dry-run --json` -> exit 0: a pad for the whole song (dry run on a copy)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "engine": {
      "description": "engine id; without it the usual one of the role",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "name": {
      "description": "name of the part; without it the role, with a number when it is taken",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "role": {
      "description": "what the part does: pad, bass, lead, strings, chords, arpeggio, drums ...",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "section": {
      "description": "--section LABEL (repeatable); without it the whole song",
      "items": {
        "maxLength": 256,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 256,
      "minItems": 1,
      "type": "array"
    }
  },
  "required": [
    "role"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "base_revision": {
      "type": "string"
    },
    "engine": {
      "type": "string"
    },
    "left_out_for_locks": {
      "type": "integer"
    },
    "name": {
      "type": "string"
    },
    "notes": {
      "type": "integer"
    },
    "proposal": {
      "properties": {
        "candidate_branch": {
          "type": "string"
        },
        "candidate_hash": {
          "type": "string"
        },
        "id": {
          "type": "string"
        }
      },
      "required": [
        "id",
        "candidate_branch",
        "candidate_hash"
      ],
      "type": "object"
    },
    "role": {
      "type": "string"
    },
    "sections": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "seed": {
      "type": "integer"
    },
    "track": {
      "type": "integer"
    }
  },
  "required": [
    "proposal",
    "base_revision",
    "track",
    "name",
    "role",
    "engine",
    "seed",
    "notes",
    "left_out_for_locks",
    "sections"
  ],
  "type": "object"
}
```

## studio part alternatives

write several versions of bars of one part, each as a proposal (--track ID --start-bar A --end-bar B [--n 3] [--engine ID] [--seed N] [--context] [--context-section N] [--motif] [--register-low N --register-high N]); everything outside the bars stays as it is (needs --base-revision unless --dry-run)

- Side effect: write
- Needs: consent no, budget no, base revision required, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio part alternatives --track 999999 --start-bar 0 --end-bar 1 --input {song} --dry-run --json` -> exit 5: a track that the song does not have exits 5 and writes nothing (ids: studio snapshot --out song.json)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "context": {
      "description": "--context: read the music around the bars (the context arm, MG-1061)",
      "type": "boolean"
    },
    "context_section": {
      "description": "--context-section N: with --context, read the whole section N (the first is 1) on its side instead of one bar (MG-2208)",
      "maxLength": 8,
      "minLength": 1,
      "type": "string"
    },
    "end_bar": {
      "description": "end bar, exclusive; bars without notes are filled, so a part can be carried on",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "engine": {
      "description": "engine id; without it the one the part was made with",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "motif": {
      "description": "--motif: with --context, carry on the hook of the bar before the bars (MG-1062)",
      "type": "boolean"
    },
    "n": {
      "description": "--n 1 to 5 versions, default 3",
      "maxLength": 8,
      "minLength": 1,
      "type": "string"
    },
    "register_high": {
      "description": "--register-high N: with --context and --register-low, the highest MIDI note (0 to 127) a new note may have (MG-1062)",
      "maxLength": 8,
      "minLength": 1,
      "type": "string"
    },
    "register_low": {
      "description": "--register-low N: with --context and --register-high, the lowest MIDI note (0 to 127) a new note may have (MG-1062)",
      "maxLength": 8,
      "minLength": 1,
      "type": "string"
    },
    "start_bar": {
      "description": "first bar, 0-based",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "track": {
      "description": "track id",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "track",
    "start_bar",
    "end_bar"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "base_revision": {
      "type": "string"
    },
    "name": {
      "type": "string"
    },
    "track": {
      "type": "integer"
    },
    "versions": {
      "items": {
        "properties": {
          "candidate_branch": {
            "type": "string"
          },
          "candidate_hash": {
            "type": "string"
          },
          "context_section": {
            "minimum": 1,
            "type": "integer"
          },
          "context_window": {
            "properties": {
              "begin": {
                "type": "integer"
              },
              "end": {
                "type": "integer"
              }
            },
            "required": [
              "begin",
              "end"
            ],
            "type": "object"
          },
          "event_hash": {
            "type": "string"
          },
          "id": {
            "type": "string"
          },
          "notes_added": {
            "type": "integer"
          },
          "notes_removed": {
            "type": "integer"
          },
          "seed": {
            "type": "integer"
          }
        },
        "required": [
          "id",
          "candidate_branch",
          "candidate_hash",
          "seed",
          "notes_removed",
          "notes_added",
          "event_hash"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "base_revision",
    "track",
    "name",
    "versions"
  ],
  "type": "object"
}
```

## studio motif answer

answer bars of one part at a later bar, as a proposal (--track ID --start-bar A --end-bar B --at-bar T --semitones N | --steps N [--allow-octave]); prints the relation report and warns about notes that leave the key (needs --base-revision unless --dry-run)

- Side effect: write
- Needs: consent no, budget no, base revision required, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio motif answer --track 999999 --start-bar 0 --end-bar 1 --at-bar 2 --semitones 5 --input {song} --dry-run --json` -> exit 5: a track that the song does not have exits 5 and writes nothing (ids: studio snapshot --out song.json)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "allow_octave": {
      "description": "--allow-octave: move the whole answer by octaves to fit the part's range",
      "type": "boolean"
    },
    "at_bar": {
      "description": "bar the answer starts at, 0-based; its bars must not overlap the source bars",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "end_bar": {
      "description": "end source bar, exclusive",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "semitones": {
      "description": "--semitones N: a real answer N semitones away",
      "maxLength": 8,
      "minLength": 1,
      "type": "string"
    },
    "start_bar": {
      "description": "first source bar, 0-based",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "steps": {
      "description": "--steps N: a diatonic answer N scale steps away",
      "maxLength": 8,
      "minLength": 1,
      "type": "string"
    },
    "track": {
      "description": "track id of the part (ids: studio snapshot --out song.json)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "track",
    "start_bar",
    "end_bar",
    "at_bar"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "base_revision": {
      "type": "string"
    },
    "holds": {
      "type": "boolean"
    },
    "notes": {
      "type": "integer"
    },
    "proposal": {
      "properties": {
        "candidate_branch": {
          "type": "string"
        },
        "candidate_hash": {
          "type": "string"
        },
        "id": {
          "type": "string"
        }
      },
      "required": [
        "id",
        "candidate_branch",
        "candidate_hash"
      ],
      "type": "object"
    },
    "relation": {
      "type": "string"
    },
    "report": {
      "type": "string"
    },
    "track": {
      "type": "integer"
    }
  },
  "required": [
    "base_revision",
    "track",
    "relation",
    "holds",
    "notes",
    "report"
  ],
  "type": "object"
}
```

## studio reproduce

re-realise a recorded MGL plan (--mgl FILE --seed, or the song's attached plan) and compare the SMF with --recorded FILE.mid and/or --expect-sha256 per track; names what the seed covers, what was done to the material and, with --archive, whether the history is the archived one

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): `reproduced`, `not_reproduced`, `not_compared`

Examples:

- `studio reproduce --mgl {song} --seed 20261203 --json` -> exit 0: re-realise a plan file with its seed and print the SMF and per-track sha256 (outcome not_compared)
- `studio reproduce --mgl {song} --expect-sha256 zz --json` -> exit 2: an expected sha256 that is not 64 hex characters is a usage error
- `studio reproduce --mgl {song} --seed 20261203 --engine-family primary --json` -> exit 0: re-realise the plan with the primary engine family (MG-897) and print its cell counts
- `studio reproduce --mgl {song} --engine-family nope --json` -> exit 2: an unknown engine family is a usage error (studio.usage.engine_family)
- `studio reproduce --mgl {song} --other-plan {song} --seeds 2 --json` -> exit 0: compare another recorded plan under the same seed and give the distribution over two seeds (MG-3832)
- `studio reproduce --mgl {song} --seeds 65 --json` -> exit 2: a number of seeds outside 1 to 64 is a usage error (studio.usage.seeds)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "archive": {
      "description": "MG-3832: the archive of this song; every archived version is checked against the song (--archive FILE.mgarchive)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "branch": {
      "description": "branch name or id, default main",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "engine_family": {
      "description": "declared (the plan's engines), primary, alternate or contrast (MG-897)",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "engine_mode": {
      "description": "default (the default) or boundary-aware (MG-760)",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "expect_sha256": {
      "description": "the recorded SMF sha256 (64 hex)",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "mgl": {
      "description": "the recorded MGL plan file (MGL text or MGL JSON, at most 1 MiB)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "other_plan": {
      "description": "MG-3832: another recorded plan for the same request, compared under the same seed, settings and build (--other-plan FILE, at most 16)",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 64,
      "type": "array"
    },
    "recorded": {
      "description": "the recorded SMF to compare with, per track",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "revision": {
      "description": "revision id whose attached plan is replayed",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "seeds": {
      "description": "MG-3832: number of seeds of the seed distribution, 1 to 64, default 8 (--seeds N)",
      "maxLength": 8,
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
    "build": {
      "properties": {
        "buildType": {
          "type": "string"
        },
        "compiler": {
          "type": "string"
        },
        "engineVersion": {
          "type": "string"
        },
        "fpMode": {
          "type": "string"
        }
      },
      "required": [
        "compiler",
        "fpMode",
        "buildType",
        "engineVersion"
      ],
      "type": "object"
    },
    "build_differences": {
      "description": "MG-3832: each value in which the recorded build differs from this one",
      "items": {
        "properties": {
          "recorded": {
            "type": "string"
          },
          "this_build": {
            "type": "string"
          },
          "value": {
            "type": "string"
          }
        },
        "required": [
          "value",
          "recorded",
          "this_build"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "build_match": {
      "enum": [
        "same",
        "different",
        "unknown"
      ],
      "type": "string"
    },
    "engine_family": {
      "properties": {
        "authored_cells": {
          "minimum": 0,
          "type": "integer"
        },
        "engine_cells": {
          "minimum": 0,
          "type": "integer"
        },
        "fallback": {
          "minimum": 0,
          "type": "integer"
        },
        "kept_declared": {
          "minimum": 0,
          "type": "integer"
        },
        "name": {
          "enum": [
            "declared",
            "primary",
            "alternate",
            "contrast"
          ],
          "type": "string"
        },
        "substituted": {
          "minimum": 0,
          "type": "integer"
        }
      },
      "required": [
        "name",
        "engine_cells",
        "substituted",
        "kept_declared",
        "fallback",
        "authored_cells"
      ],
      "type": "object"
    },
    "engine_mode": {
      "enum": [
        "default",
        "boundary-aware"
      ],
      "type": "string"
    },
    "expected": {
      "properties": {
        "recorded": {
          "type": "string"
        },
        "recorded_sha256": {
          "type": "string"
        },
        "sha256": {
          "type": "string"
        }
      },
      "type": "object"
    },
    "file": {
      "type": "string"
    },
    "first_difference": {
      "description": "MG-4748: where the replay first parts from the recorded music (the first event of the first part that differs); absent when every event is equal or no music was given",
      "properties": {
        "bar": {
          "minimum": 1,
          "type": "integer"
        },
        "beat": {
          "minimum": 1,
          "type": "integer"
        },
        "recorded": {
          "properties": {
            "event": {
              "type": "string"
            },
            "note": {
              "type": "string"
            },
            "tick": {
              "type": "integer"
            }
          },
          "required": [
            "tick",
            "event"
          ],
          "type": "object"
        },
        "replayed": {
          "properties": {
            "event": {
              "type": "string"
            },
            "note": {
              "type": "string"
            },
            "tick": {
              "type": "integer"
            }
          },
          "required": [
            "tick",
            "event"
          ],
          "type": "object"
        },
        "text": {
          "type": "string"
        },
        "track": {
          "type": "integer"
        },
        "track_name": {
          "type": "string"
        }
      },
      "required": [
        "text"
      ],
      "type": "object"
    },
    "hosted_variability": {
      "description": "MG-3832: other recorded plans beside the replayed one, under the same seed, settings and build",
      "properties": {
        "held_equal": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "label": {
          "type": "string"
        },
        "note": {
          "type": "string"
        },
        "plans": {
          "items": {
            "properties": {
              "comparable": {
                "type": "boolean"
              },
              "plan_sha256": {
                "type": "string"
              },
              "reason": {
                "type": "string"
              },
              "smf_sha256": {
                "type": "string"
              },
              "source": {
                "type": "string"
              }
            },
            "required": [
              "source",
              "plan_sha256",
              "comparable"
            ],
            "type": "object"
          },
          "type": "array"
        },
        "state": {
          "enum": [
            "measured",
            "not_measured"
          ],
          "type": "string"
        },
        "varies": {
          "items": {
            "type": "string"
          },
          "type": "array"
        }
      },
      "required": [
        "label",
        "state",
        "held_equal",
        "varies",
        "plans",
        "note"
      ],
      "type": "object"
    },
    "identities": {
      "description": "MG-3832: three separate answers",
      "properties": {
        "invocation": {
          "properties": {
            "note": {
              "type": "string"
            },
            "runs": {
              "type": "integer"
            },
            "sha256": {
              "items": {
                "type": "string"
              },
              "type": "array"
            },
            "state": {
              "enum": [
                "repeated",
                "not_repeated"
              ],
              "type": "string"
            }
          },
          "required": [
            "state",
            "runs",
            "sha256",
            "note"
          ],
          "type": "object"
        },
        "output": {
          "properties": {
            "recorded_sha256": {
              "type": "string"
            },
            "replayed_sha256": {
              "type": "string"
            },
            "state": {
              "enum": [
                "identical",
                "different",
                "not_compared"
              ],
              "type": "string"
            }
          },
          "required": [
            "state",
            "replayed_sha256"
          ],
          "type": "object"
        },
        "replay": {
          "properties": {
            "checks": {
              "items": {
                "properties": {
                  "check": {
                    "enum": [
                      "plan",
                      "seed",
                      "settings",
                      "build",
                      "lineage"
                    ],
                    "type": "string"
                  },
                  "reason": {
                    "type": "string"
                  },
                  "state": {
                    "enum": [
                      "met",
                      "failed",
                      "unknown"
                    ],
                    "type": "string"
                  }
                },
                "required": [
                  "check",
                  "state",
                  "reason"
                ],
                "type": "object"
              },
              "type": "array"
            },
            "state": {
              "enum": [
                "valid",
                "limited",
                "invalid"
              ],
              "type": "string"
            }
          },
          "required": [
            "state",
            "checks"
          ],
          "type": "object"
        }
      },
      "required": [
        "output",
        "replay",
        "invocation"
      ],
      "type": "object"
    },
    "lineage": {
      "description": "MG-3832 (workspace source): the chain of versions and, with --archive, every archived version",
      "properties": {
        "archive": {
          "properties": {
            "added_since": {
              "type": "integer"
            },
            "removed_since": {
              "type": "integer"
            },
            "state": {
              "enum": [
                "not_checked",
                "verified",
                "changed"
              ],
              "type": "string"
            },
            "versions": {
              "type": "integer"
            }
          },
          "required": [
            "state"
          ],
          "type": "object"
        },
        "builds": {
          "items": {
            "type": "object"
          },
          "type": "array"
        },
        "chain": {
          "type": "object"
        },
        "difference_count": {
          "type": "integer"
        },
        "differences": {
          "items": {
            "type": "object"
          },
          "type": "array"
        },
        "reason": {
          "type": "string"
        },
        "state": {
          "enum": [
            "verified",
            "changed"
          ],
          "type": "string"
        }
      },
      "required": [
        "state",
        "reason",
        "chain",
        "archive",
        "difference_count",
        "differences",
        "builds"
      ],
      "type": "object"
    },
    "mismatches": {
      "items": {
        "properties": {
          "index": {
            "type": "integer"
          },
          "kind": {
            "enum": [
              "differs",
              "missing",
              "extra"
            ],
            "type": "string"
          },
          "name": {
            "type": "string"
          },
          "recorded": {
            "type": "string"
          },
          "replayed": {
            "type": "string"
          }
        },
        "required": [
          "index",
          "name",
          "recorded",
          "replayed",
          "kind"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "model_request": {
      "description": "MG-3832: the request to the model that wrote the plan, apart from the plan",
      "properties": {
        "audit_id": {
          "type": "integer"
        },
        "model": {
          "type": "string"
        },
        "revision": {
          "type": "string"
        },
        "state": {
          "enum": [
            "recorded",
            "not_recorded"
          ],
          "type": "string"
        }
      },
      "required": [
        "state"
      ],
      "type": "object"
    },
    "outcome": {
      "enum": [
        "reproduced",
        "not_reproduced",
        "not_compared"
      ],
      "type": "string"
    },
    "plan_record": {
      "properties": {
        "revision": {
          "type": "string"
        },
        "saved_by": {
          "type": "string"
        },
        "sha256": {
          "type": "string"
        }
      },
      "required": [
        "sha256"
      ],
      "type": "object"
    },
    "plan_saved_by": {
      "description": "MG-2635 (workspace source): the version that saved the replayed plan",
      "properties": {
        "author": {
          "type": "string"
        },
        "carried_forward": {
          "type": "boolean"
        },
        "complete": {
          "type": "boolean"
        },
        "operation": {
          "type": "string"
        },
        "plan_hash": {
          "type": "string"
        },
        "reason": {
          "type": "string"
        },
        "revision": {
          "type": "string"
        },
        "sequence": {
          "type": "integer"
        }
      },
      "required": [
        "revision",
        "sequence",
        "author",
        "reason",
        "operation",
        "plan_hash",
        "carried_forward",
        "complete"
      ],
      "type": "object"
    },
    "plan_sha256": {
      "type": "string"
    },
    "recorded_build": {
      "properties": {
        "buildType": {
          "type": "string"
        },
        "compiler": {
          "type": "string"
        },
        "engineVersion": {
          "type": "string"
        },
        "fpMode": {
          "type": "string"
        }
      },
      "required": [
        "compiler",
        "fpMode",
        "buildType",
        "engineVersion"
      ],
      "type": "object"
    },
    "recorded_plan_reproduction": {
      "description": "MG-3832: one plan, replayed",
      "properties": {
        "held_equal": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "label": {
          "type": "string"
        },
        "output": {
          "type": "string"
        },
        "varies": {
          "items": {
            "type": "string"
          },
          "type": "array"
        }
      },
      "required": [
        "label",
        "held_equal",
        "varies",
        "output"
      ],
      "type": "object"
    },
    "revision": {
      "type": "string"
    },
    "seed": {
      "type": "integer"
    },
    "seed_distribution": {
      "description": "MG-3832: how far the notes of this one plan vary with the seed; it does not estimate the sampling spread of a model",
      "properties": {
        "conditioned_on_plan_sha256": {
          "type": "string"
        },
        "distinct_results": {
          "type": "integer"
        },
        "failed": {
          "items": {
            "type": "integer"
          },
          "type": "array"
        },
        "note": {
          "type": "string"
        },
        "notes_max": {
          "type": "integer"
        },
        "notes_min": {
          "type": "integer"
        },
        "sampling_spread": {
          "enum": [
            "not estimated"
          ],
          "type": "string"
        },
        "seeds": {
          "items": {
            "type": "integer"
          },
          "type": "array"
        },
        "tracks": {
          "items": {
            "properties": {
              "distinct_results": {
                "type": "integer"
              },
              "name": {
                "type": "string"
              }
            },
            "required": [
              "name",
              "distinct_results"
            ],
            "type": "object"
          },
          "type": "array"
        }
      },
      "required": [
        "conditioned_on_plan_sha256",
        "seeds",
        "failed",
        "distinct_results",
        "notes_min",
        "notes_max",
        "tracks",
        "sampling_spread",
        "note"
      ],
      "type": "object"
    },
    "seed_scope": {
      "description": "MG-3832: what the seed covers and what it does not",
      "properties": {
        "does_not_govern": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "governs": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "seed": {
          "type": "integer"
        },
        "source": {
          "enum": [
            "stored",
            "given",
            "default"
          ],
          "type": "string"
        }
      },
      "required": [
        "seed",
        "source",
        "governs",
        "does_not_govern"
      ],
      "type": "object"
    },
    "smf_sha256": {
      "type": "string"
    },
    "sound_rules": {
      "description": "MG-3487: 1 when the song was replayed with the sound rules of earlier builds; absent otherwise",
      "enum": [
        1
      ],
      "type": "integer"
    },
    "source": {
      "enum": [
        "file",
        "workspace"
      ],
      "type": "string"
    },
    "source_commit": {
      "description": "MG-4748 (workspace source): the source commit of the build that saved the version beside this program's; build_match is same only when both are known, equal and without changes",
      "properties": {
        "reason": {
          "type": "string"
        },
        "recorded": {
          "type": "string"
        },
        "state": {
          "enum": [
            "same",
            "different",
            "unknown"
          ],
          "type": "string"
        },
        "this_build": {
          "type": "string"
        }
      },
      "required": [
        "state",
        "recorded",
        "this_build",
        "reason"
      ],
      "type": "object"
    },
    "tracks": {
      "items": {
        "properties": {
          "bytes": {
            "type": "integer"
          },
          "index": {
            "type": "integer"
          },
          "name": {
            "type": "string"
          },
          "sha256": {
            "type": "string"
          }
        },
        "required": [
          "index",
          "name",
          "sha256",
          "bytes"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "transform_trace": {
      "description": "MG-3832: where the notes of each part and section come from and what was done to them",
      "properties": {
        "notes": {
          "type": "integer"
        },
        "steps": {
          "items": {
            "properties": {
              "bar": {
                "type": "integer"
              },
              "fallback": {
                "type": "object"
              },
              "notes": {
                "type": "integer"
              },
              "operation": {
                "type": "string"
              },
              "origin": {
                "type": "string"
              },
              "repairs": {
                "items": {
                  "type": "string"
                },
                "type": "array"
              },
              "section": {
                "type": "string"
              },
              "statements": {
                "items": {
                  "type": "object"
                },
                "type": "array"
              },
              "track": {
                "type": "string"
              }
            },
            "required": [
              "track",
              "section",
              "bar",
              "origin",
              "operation",
              "notes"
            ],
            "type": "object"
          },
          "type": "array"
        }
      },
      "required": [
        "steps",
        "notes"
      ],
      "type": "object"
    }
  },
  "required": [
    "source",
    "plan_sha256",
    "seed",
    "smf_sha256",
    "engine_mode",
    "tracks",
    "build",
    "build_match",
    "expected",
    "outcome",
    "mismatches",
    "identities",
    "build_differences",
    "transform_trace",
    "seed_scope",
    "model_request",
    "plan_record",
    "recorded_plan_reproduction",
    "hosted_variability",
    "seed_distribution"
  ],
  "type": "object"
}
```

## studio lab arm

experimental research command: an MG-286 offline arm (A0-A3) or a parser-only stand-in (P-text, P-hint) for a prompt and seed, or --replay of a recorded report's A0 cells

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `match`, `drift`, `not_available`

Examples:

- `studio lab arm --arm A0 --prompt A calm piano piece in D minor at 80 bpm --seed 7 --json` -> exit 0: the A0 arm: constraint set, MIDI sha256 and manifest
- `studio lab arm --arm Z9 --prompt x --seed 1 --json` -> exit 2: an unknown arm is a usage error

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "arm": {
      "enum": [
        "A0",
        "A1",
        "A2",
        "A3",
        "P-text",
        "P-hint"
      ],
      "type": "string"
    },
    "branch": {
      "description": "branch whose head the envelope reports",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "budget": {
      "description": "A1/A3 refinement proposals, 1..10000 (default 24)",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "genre_hint": {
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "key_report": {
      "description": "add key_report: declared and stored key, notes-only estimate, pitch-class histogram (MG-889)",
      "type": "boolean"
    },
    "out": {
      "description": "SMF output file (.mid)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "type": "boolean"
    },
    "prompt": {
      "maxLength": 4000,
      "minLength": 1,
      "type": "string"
    },
    "prompt_id": {
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "prompts": {
      "description": "prompt set of the report (midigenesis.prompts JSON)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "replay": {
      "description": "recorded MG-286 comparative report (JSON); a missing file reports not_available",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "tempo_hint": {
      "description": "BPM",
      "maxLength": 16,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "arm": {
      "type": "string"
    },
    "cells": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "constraint_set": {
      "type": "object"
    },
    "counts": {
      "type": "object"
    },
    "defaulted": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "key_report": {
      "type": "object"
    },
    "manifest": {
      "type": "object"
    },
    "midi_sha256": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "match",
        "drift",
        "not_available"
      ],
      "type": "string"
    }
  },
  "type": "object"
}
```

## studio lab plant

experimental research command: plant one R6-018 transform into a song (--song F --transform T --level L --seed N) and print its labels

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio lab plant --song {song} --transform exact --level 1 --seed 1 --out {outdir}/copy.mgproj --json` -> exit 0: an exact copy of the song as a project file (the input of album add-track --song)
- `studio lab plant --song {song} --transform nosuch --level 1 --seed 1 --json` -> exit 2: an unknown transform is a usage error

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
    "compile_seed": {
      "description": "MGL compile seed (default 20261203, the R6-004 freeze)",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "labels_out": {
      "description": "label document output (JSON)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "level": {
      "description": "1..4",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "out": {
      "description": "output song (.mgproj or .mid)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "type": "boolean"
    },
    "song": {
      "description": "song file: .mgl/.json (compiled with --compile-seed), .mid or .mgproj",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "song_id": {
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "transform": {
      "description": "a motif transform (R6-018), or a whole-song copy type: exact (the song unchanged) or section_transplant (one section's notes and chords copied over another section)",
      "enum": [
        "transpose",
        "re_rhythm",
        "ornament",
        "inner_voice",
        "reharmonise",
        "fragment",
        "augment",
        "exact",
        "section_transplant"
      ],
      "type": "string"
    }
  },
  "required": [
    "song",
    "transform",
    "level"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "label": {
      "type": "object"
    },
    "labels": {
      "items": {
        "properties": {
          "bar": {
            "type": "integer"
          },
          "beat": {
            "type": "integer"
          },
          "track": {
            "type": "string"
          },
          "type": {
            "type": "string"
          }
        },
        "required": [
          "type",
          "track",
          "bar",
          "beat"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "level": {
      "type": "integer"
    },
    "output_sha256": {
      "type": "string"
    },
    "seed": {
      "type": "integer"
    },
    "transform": {
      "type": "string"
    }
  },
  "required": [
    "transform",
    "level",
    "seed",
    "output_sha256",
    "labels",
    "label"
  ],
  "type": "object"
}
```

## studio lab detect

experimental research command: run the R6-019 all-voices motif finder or the R6-016 development detector on a song for a motif (planted labels or a track window)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio lab detect --song {song} --detector nosuch --json` -> exit 2: an unknown detector is a usage error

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
    "compile_seed": {
      "description": "MGL compile seed (default 20261203, the R6-004 freeze)",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "detector": {
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "labels": {
      "description": "planted-label document (JSON)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "motif_bar": {
      "description": "1-based bar",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "motif_bars": {
      "description": "bars, 1..64",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "motif_track": {
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "song": {
      "description": "song file: .mgl/.json (compiled with --compile-seed), .mid or .mgproj",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "song",
    "detector"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "detector": {
      "type": "string"
    },
    "matches": {
      "items": {
        "properties": {
          "bar": {
            "type": "integer"
          },
          "beat": {
            "type": "integer"
          },
          "score": {
            "type": "number"
          },
          "span_ticks": {
            "type": "integer"
          },
          "track": {
            "type": "string"
          },
          "type": {
            "type": "string"
          },
          "voice": {
            "type": "string"
          }
        },
        "required": [
          "track",
          "voice",
          "type",
          "bar",
          "beat",
          "span_ticks",
          "score"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "motif": {
      "type": "object"
    },
    "report": {
      "type": "object"
    },
    "threshold": {
      "type": "object"
    }
  },
  "required": [
    "detector",
    "motif",
    "matches",
    "threshold",
    "report"
  ],
  "type": "object"
}
```

## studio lab rank

experimental research command: rank a pool of candidate songs with an R6-010 ranker (--ranker pareto|composite|chebyshev|sweep): the .mgl files of --pool DIR at one --compile-seed, or one seed per file (repeated --compile-seed), or a plan at each seed (--plan FILE --seeds LIST, or pool.json in DIR); a candidate that does not compile is reported and excluded; ties go to the lowest seed; --resolve FILE checks each rank of a saved answer against the pool instead and marks stale ranks

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio lab rank --pool {outdir} --ranker nosuch --json` -> exit 2: an unknown ranker is a usage error
- `studio lab rank --pool {outdir} --ranker pareto --json` -> exit 5: a pool without candidate songs is refused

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
    "compile_seed": {
      "description": "MGL compile seed (default 20261203); repeated: one per candidate",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "compile_seeds": {
      "description": "the values of a repeated --compile-seed",
      "items": {
        "description": "compile seed",
        "maxLength": 18,
        "minLength": 1,
        "pattern": "^[0-9]+$",
        "type": "string"
      },
      "maxItems": 200,
      "minItems": 2,
      "type": "array"
    },
    "objectives": {
      "description": "id[:more|less][:weight],...",
      "maxLength": 4000,
      "minLength": 1,
      "type": "string"
    },
    "plan": {
      "description": "one .mgl plan realised at each seed of --seeds or of the repeated --compile-seed",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "pool": {
      "description": "directory of candidate .mgl songs, or holding pool.json {plan, seeds} or {candidates: [{file, seed}]}",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "previous_profile": {
      "description": "MG-1551: an earlier genre weight profile; pairs whose order reversed are marked",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "previous_weights": {
      "description": "MG-1551: an earlier id[:more|less][:weight],... setting; pairs whose order reversed are marked",
      "maxLength": 4000,
      "minLength": 1,
      "type": "string"
    },
    "ranker": {
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "resolve": {
      "description": "MG-2138: a saved answer of lab rank; each rank is checked against the pool as it is now (current or stale), nothing is ranked",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "seeds": {
      "description": "compile seeds: N,N,... or a..b (at most 200)",
      "maxLength": 8000,
      "minLength": 1,
      "type": "string"
    },
    "weight_profile": {
      "description": "MG-1551: rank with a genre weight profile (shown, labelled a developer preference); not with --objectives",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "ranker"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "candidates": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "current_order": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "missing_objectives": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "objectives": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "pool": {
      "properties": {
        "compiled": {
          "type": "integer"
        },
        "excluded": {
          "items": {
            "properties": {
              "code": {
                "type": "string"
              },
              "file": {
                "type": "string"
              },
              "id": {
                "type": "string"
              },
              "message": {
                "type": "string"
              },
              "seed": {
                "type": "integer"
              }
            },
            "required": [
              "id",
              "file",
              "seed",
              "code",
              "message"
            ],
            "type": "object"
          },
          "type": "array"
        },
        "members": {
          "items": {
            "properties": {
              "file": {
                "type": "string"
              },
              "id": {
                "type": "string"
              },
              "seed": {
                "type": "integer"
              },
              "sha256": {
                "type": "string"
              }
            },
            "required": [
              "id",
              "file",
              "seed",
              "sha256"
            ],
            "type": "object"
          },
          "type": "array"
        },
        "mode": {
          "enum": [
            "files",
            "files_per_seed",
            "plan_seeds",
            "listed"
          ],
          "type": "string"
        },
        "requested": {
          "type": "integer"
        },
        "source": {
          "enum": [
            "directory",
            "pool.json",
            "--plan"
          ],
          "type": "string"
        }
      },
      "required": [
        "mode",
        "source",
        "requested",
        "compiled",
        "members",
        "excluded"
      ],
      "type": "object"
    },
    "previous": {
      "type": "object"
    },
    "rank_reversals": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "ranker": {
      "type": "string"
    },
    "ranking": {
      "type": "object"
    },
    "resolved": {
      "items": {
        "properties": {
          "file": {
            "type": "string"
          },
          "id": {
            "type": "string"
          },
          "rank": {
            "type": "integer"
          },
          "reason": {
            "enum": [
              "not_in_pool",
              "does_not_compile",
              "song_changed",
              "seed_changed"
            ],
            "type": "string"
          },
          "seed": {
            "type": "integer"
          },
          "sha256": {
            "type": "string"
          },
          "state": {
            "enum": [
              "current",
              "stale"
            ],
            "type": "string"
          }
        },
        "required": [
          "rank",
          "id",
          "state"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "stale": {
      "type": "integer"
    },
    "summary": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "weight_profile": {
      "properties": {
        "label": {
          "type": "string"
        },
        "name": {
          "type": "string"
        },
        "version": {
          "type": "string"
        },
        "weights": {
          "items": {
            "type": "object"
          },
          "type": "array"
        }
      },
      "required": [
        "name",
        "version",
        "label",
        "weights"
      ],
      "type": "object"
    }
  },
  "required": [
    "ranker",
    "pool"
  ],
  "type": "object"
}
```

## studio lab critic-ablation

experimental research command: MG-281 critic ablation: critique-guided versus random search from a song with equal budgets

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio lab critic-ablation --song {song} --seed 1 --budget 4 --json` -> exit 0: guided versus random search, 4 proposals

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
    "budget": {
      "description": "proposals per run, 1..100000 (default 24)",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "compile_seed": {
      "description": "MGL compile seed (default 20261203, the R6-004 freeze)",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "seeds": {
      "description": "ablation seeds from --seed, 1..64 (default 1)",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "song": {
      "description": "song file: .mgl/.json (compiled with --compile-seed), .mid or .mgproj",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "song"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "ablation": {
      "type": "object"
    },
    "manifest": {
      "type": "object"
    }
  },
  "required": [
    "ablation",
    "manifest"
  ],
  "type": "object"
}
```

## studio lab critique-loop

experimental research command: the offline critique iteration (--mode loop) or the MG-281 A1 refinement (--mode a1) on an MGL song

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio lab critique-loop --song {song} --seed 1 --mode a1 --budget 4 --json` -> exit 0: the A1 refinement, 4 proposals
- `studio lab critique-loop --song {song} --seed 1 --mode nosuch --json` -> exit 2: an unknown mode is a usage error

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
    "budget": {
      "description": "a1 proposals, 1..100000 (default 24)",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "compile_seed": {
      "description": "MGL compile seed (default 20261203, the R6-004 freeze)",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "mode": {
      "maxLength": 16,
      "minLength": 1,
      "type": "string"
    },
    "rounds": {
      "description": "1..8 (default 3)",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "song": {
      "description": "song file: .mgl/.json (compiled with --compile-seed), .mid or .mgproj",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "song"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "catalog_version": {
      "description": "a1: the set of mutation operators",
      "type": "string"
    },
    "changed_notes": {
      "description": "MG-1551 a1: added, removed, changed, total notes",
      "type": "object"
    },
    "iteration": {
      "type": "object"
    },
    "mode": {
      "type": "string"
    },
    "refinement": {
      "type": "object"
    },
    "regenerate_offer": {
      "type": "object"
    },
    "seed": {
      "type": "integer"
    },
    "summary": {
      "items": {
        "type": "string"
      },
      "type": "array"
    }
  },
  "required": [
    "mode",
    "seed"
  ],
  "type": "object"
}
```

## studio lab qd

experimental research command: quality-diversity (or novelty, crowding) search from a song with a fixed seed

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio lab qd --song {song} --seed 1 --evaluations 6 --json` -> exit 0: a 6-evaluation QD search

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
    "compile_seed": {
      "description": "MGL compile seed (default 20261203, the R6-004 freeze)",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "evaluations": {
      "description": "1..100000 (default 64)",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "method": {
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "reference_policy": {
      "description": "flagged candidates: flag (default) or exclude; needs references",
      "enum": [
        "flag",
        "exclude"
      ],
      "type": "string"
    },
    "references": {
      "description": "approved references (MG-669 references manifest; MG-1245 screens the final set)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "song": {
      "description": "song file: .mgl/.json (compiled with --compile-seed), .mid or .mgproj",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "song"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "catalog_version": {
      "description": "the set of mutation operators",
      "type": "string"
    },
    "evaluations": {
      "type": "integer"
    },
    "final_set": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "method": {
      "type": "string"
    },
    "references": {
      "type": "string"
    },
    "report": {
      "description": "reference_screen (policy, threshold, references, items, flagged, excluded) only with --references",
      "type": "object"
    },
    "seed": {
      "type": "integer"
    }
  },
  "required": [
    "method",
    "evaluations",
    "seed",
    "report",
    "final_set"
  ],
  "type": "object"
}
```

## studio lab retry

experimental research command: the retry runner over the scripted fault-injection mock (mg.mock_script v1); never a real provider, 0 USD

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation)
- Outcomes (`result.outcome`): `succeeded`, `exhausted`, `stopped`, `paused`, `failed`

Examples:

- `studio lab retry --script {song} --json` -> exit 5: a file that is not a mock script is refused

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "automatic": {
      "description": "automatic attempts, 1..10 (default 3)",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "branch": {
      "description": "branch whose head the envelope reports",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "max": {
      "description": "maximum attempts, 1..10 (default 6)",
      "maxLength": 18,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "script": {
      "description": "mock script (mg.mock_script v1: replies and an optional fault schedule)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "script"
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
    "is_mock": {
      "enum": [
        true
      ],
      "type": "boolean"
    },
    "outcome": {
      "enum": [
        "succeeded",
        "exhausted",
        "stopped",
        "paused",
        "failed"
      ],
      "type": "string"
    },
    "requests_sent": {
      "type": "integer"
    },
    "steps": {
      "items": {
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "outcome",
    "requests_sent",
    "steps",
    "is_mock",
    "cost_usd"
  ],
  "type": "object"
}
```

## studio lab sweep

experimental research command: set each control of the composition wizard to several values, make songs for several presets and seeds, and say whether a higher setting makes the music busier (notes per bar) and moves nothing else; exit 5 when a control does not

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio lab sweep --control loudness --json` -> exit 2: an unknown control is a usage error

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "control": {
      "description": "complexity or energy (default both)",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "also write the report to this new file",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "presets": {
      "description": "genre presets separated by commas (default techno,synthwave,jazz)",
      "maxLength": 1000,
      "minLength": 1,
      "type": "string"
    },
    "seeds": {
      "description": "how many seeds from 20261203 on, 1 to 100 (default 8)",
      "type": "integer"
    },
    "settings": {
      "description": "how many settings from 0 to 1, 3 to 21 (default 5)",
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
    "controls": {
      "items": {
        "description": "id, verdict (off_target, undetermined, inert, reversed, weak, responsive), named_presets, presets (verdict, cells, available_cells, median_rho), cells (notes_per_bar and loudness per setting, rho) and moved (field, preset, seed, settings)",
        "type": "object"
      },
      "type": "array"
    },
    "design": {
      "description": "settings, seeds, presets",
      "type": "object"
    },
    "not_swept": {
      "items": {
        "description": "id, reason",
        "type": "object"
      },
      "type": "array"
    },
    "pass": {
      "type": "boolean"
    },
    "schema": {
      "enum": [
        "mg.lab.sweep/1"
      ],
      "type": "string"
    },
    "target": {
      "enum": [
        "notes_per_bar"
      ],
      "type": "string"
    },
    "text": {
      "description": "one line per control and per preset",
      "type": "string"
    }
  },
  "required": [
    "schema",
    "design",
    "target",
    "controls",
    "not_swept",
    "pass",
    "text"
  ],
  "type": "object"
}
```

## studio lab propose-fuzz

experimental research command: one propose-change safety rate over the MCP song.propose route and the in-app song_propose_change route, with argument-validation bypasses (--seed S, --count N per route; outcome safe | unsafe)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `safe`, `unsafe`

Examples:

- `studio lab propose-fuzz --count 20 --json` -> exit 0: 20 generated arguments per route down song.propose (MCP) and song_propose_change (in app); safety 1.0, 0 bypasses
- `studio lab propose-fuzz --count 0 --json` -> exit 2: --count 0 is a usage error

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "count": {
      "description": "cases per route, 1 to 4096 (default 512)",
      "maxLength": 6,
      "minLength": 1,
      "pattern": "^[0-9]+$",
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
    "count": {
      "type": "integer"
    },
    "examples": {
      "items": {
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
    "outcome": {
      "enum": [
        "safe",
        "unsafe"
      ],
      "type": "string"
    },
    "routes": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "seed": {
      "type": "string"
    },
    "text": {
      "type": "string"
    },
    "usd": {
      "type": "number"
    },
    "version": {
      "type": "integer"
    }
  },
  "required": [
    "format",
    "version",
    "seed",
    "count",
    "is_mock",
    "usd",
    "routes",
    "outcome",
    "examples"
  ],
  "type": "object"
}
```

## studio theory check

theory checker reports for the song (--rules all|<id>,...; voice, metric, cadence)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `findings`, `refused`, `classified`, `clean`, `not_applicable`

Examples:

- `studio theory check --input {song} --rules all --json` -> exit 0: every theory checker's report for the song (voice, metric, cadence)
- `studio theory check --input {song} --rules vl.parallel_fifths,cad.type --json` -> exit 0: only the parallel-fifths rule and the cadence checker
- `studio theory check --input {song} --details --style power_chords --json` -> exit 0: the reports and the details view; parallels between one part's power chords are listed as intended
- `studio theory check --input {song} --rules vl.no_such_rule --json` -> exit 2: an unknown rule id is refused with studio.usage.rules
- `studio theory check --notes {outdir}/missing.notes.json --rules vl.range --json` -> exit 3: a note list (mg.theory.notes/1) is checked with its declared ranges; a missing file is studio.io.notes

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "audition": {
      "description": "with cad.type: adds cadence_audition to the cadence family: per phrase end what the notes and the chord map say, whether they agree and why not",
      "type": "boolean"
    },
    "branch": {
      "description": "branch whose head is checked (--project)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "cadence_definitions": {
      "description": "with cad.type: 1 (default), or 2: theory definitions version 2, which reads an MGL plan as a score and a recorded song as performed (MG-2710)",
      "enum": [
        "1",
        "2"
      ],
      "type": "string"
    },
    "details": {
      "description": "adds the details view of a song: lines inside polyphonic parts, intended parallels, part pairs, leading tones by key",
      "type": "boolean"
    },
    "humanize": {
      "description": "require the unhumanised realisation (an MGL plan input); a recorded input is refused",
      "enum": [
        "off"
      ],
      "type": "string"
    },
    "notes": {
      "description": "check a mg.theory.notes/1 note list file instead of a song (declared voices, ranges, key, chords, phrase ends); the vl.* rules run, metric.voice.* and cad.type are not_applicable",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "preprocessing": {
      "description": "with --cadence-definitions 2: move the notes of a performed song to the grid before reading its cadences; without it a performed song is refused with theory.preprocessing_missing",
      "enum": [
        "pre/1"
      ],
      "type": "string"
    },
    "report": {
      "description": "adds the readable report: per finding its convention, scope, definitions version and hash, and located notes; one line per selected rule with its outcome and not-applicable reasons (MG-2994)",
      "type": "boolean"
    },
    "rules": {
      "description": "all (default) or comma-separated rule ids: the eight vl.* ids, the six metric.voice.* ids, cad.type",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "style": {
      "description": "with --details: power_chords lists the parallels between one part's power chords as intended, apart from the findings (default none)",
      "enum": [
        "none",
        "power_chords"
      ],
      "type": "string"
    },
    "voice_separation": {
      "description": "with cad.type: sep/1 reads a part that plays several notes at once as single lines (default none)",
      "enum": [
        "none",
        "sep/1"
      ],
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
    "details": {
      "description": "only with --details: mg.theory.voice_details/1 (split_parts, voice, intended, pairs, leading_tone), or {error} when the song cannot be read as voices; the outcome does not depend on it",
      "type": "object"
    },
    "families": {
      "description": "voice (mg.theory.voice_report/1), metric (mg.theory.metric_report/1), cadence (both cadence modes; with --cadence-definitions 2 also definitions_version, definitions_sha256, preprocessing and off_grid_notes_after_pre1: the number of different onset ticks per track whose note starts off the grid; with --audition also cadence_audition); a family is {error: {code, message}} when its checker refuses and {not_applicable: {reason}} when it cannot read the input; families with no selected rule are omitted",
      "type": "object"
    },
    "family_outcomes": {
      "description": "per family: findings | clean | refused | not_applicable | classified (cadence)",
      "type": "object"
    },
    "input": {
      "enum": [
        "song",
        "notes"
      ],
      "type": "string"
    },
    "note_list_sha256": {
      "description": "only with --notes: sha256 of the parsed note list (canonical JSON)",
      "type": "string"
    },
    "notes_sha256": {
      "description": "sha256 of the song's notes (the same value theory export-notes reports); with --notes the note list's own notes_sha256 when it has one (else omitted)",
      "type": "string"
    },
    "outcome": {
      "description": "findings if any family has findings, else refused if any family refused, else classified, else clean, else not_applicable (every family n/a)",
      "enum": [
        "findings",
        "refused",
        "classified",
        "clean",
        "not_applicable"
      ],
      "type": "string"
    },
    "realisation": {
      "description": "song input only: source (mgl_plan | recorded | workspace), seed, humanize (off | unknown), groove",
      "type": "object"
    },
    "report": {
      "description": "only with --report: mg.theory.check_report/1 (entries, rules, refusals); every other field is unchanged (MG-2994)",
      "type": "object"
    },
    "rule_outcomes": {
      "description": "per selected rule id: findings | clean | refused | not_applicable | classified (cad.type)",
      "type": "object"
    },
    "rules": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.studio.theory_check/1"
      ],
      "type": "string"
    }
  },
  "required": [
    "schema",
    "rules",
    "families",
    "family_outcomes",
    "rule_outcomes",
    "outcome",
    "input"
  ],
  "type": "object"
}
```

## studio theory key

key estimate with a chosen mode, profile and bass weight (MG-736 key module)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `defined`, `undefined`, `scored`

Examples:

- `studio theory key --input {song} --mode notes_only --profile temperley --json` -> exit 0: the key estimated from the notes only with the Temperley profile
- `studio theory key --input {song} --bars 1-2 --json` -> exit 0: the key of two bars with its evidence, its closest rival and the state of its mode
- `studio theory key --input {song} --sections --json` -> exit 0: the key of each section, with its chords named in that key
- `studio theory key --input {song} --profile as --json` -> exit 2: the as profile is not verified (MG-876) and is refused with key.unknown_option
- `studio theory key --input {song} --bass-weight 0 --json` -> exit 2: a bass weight that is not a number > 0 is refused with key.invalid_option
- `studio theory key --batch --inputs {outdir}/list.json --estimator as --json` -> exit 2: the batch refuses the as estimator with key.unknown_option before reading the list
- `studio theory key --batch --inputs {outdir}/list.json --estimator kk --json` -> exit 3: a batch input list that does not exist is studio.io.key_batch

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "bars": {
      "description": "adds the key of these bars from their notes alone, with its evidence: a bar or a range such as 5-8",
      "maxLength": 16,
      "minLength": 1,
      "type": "string"
    },
    "bass_weight": {
      "description": "multiplier of bass-role notes, a number > 0 (default 2)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "batch": {
      "description": "MG-928: estimate every file of --inputs (no --input or --project)",
      "type": "boolean"
    },
    "branch": {
      "description": "branch whose head is read (--project)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "estimator": {
      "description": "with --batch: kk | temperley (as is refused until MG-876)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "inputs": {
      "description": "with --batch: {inputs: [{id, file (relative to the list), acceptable?: [{tonic_pc, mode}]}]}",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "mode": {
      "description": "shipped (default) | notes_only",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "profile": {
      "description": "kk (default) | temperley (as is refused until MG-876)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "sections": {
      "description": "adds the key of each section from its notes alone, with the section's chords named in that key",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "counts": {
      "description": "with --batch: inputs, defined, undefined, error, hits, misses",
      "type": "object"
    },
    "estimator": {
      "description": "with --batch",
      "type": "string"
    },
    "key": {
      "description": "the key module's canonical result (MG-736)",
      "type": "object"
    },
    "options": {
      "description": "the options as given (mode, profile, bass_weight)",
      "type": "object"
    },
    "outcome": {
      "enum": [
        "defined",
        "undefined",
        "scored"
      ],
      "type": "string"
    },
    "phrase": {
      "description": "with --bars: mg.key_phrase/1 (first_bar, last_bar, key, best, major_third, minor_third, mode major | minor | unresolved | undefined, mode_reason, declared, accuracy not_measured, text)",
      "type": "object"
    },
    "rows": {
      "description": "with --batch: per input id, file, exit, outcome, key, tied, tied_keys, acceptable_hit, error",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.studio.theory_key/1"
      ],
      "type": "string"
    },
    "sections": {
      "description": "with --sections: the same fields per section, plus section and chords (bar, symbol, name)",
      "items": {
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "outcome"
  ],
  "type": "object"
}
```

## studio theory export-notes

the song as the plain note list mg.theory.notes/1 (--passage-id, --out FILE)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio theory export-notes --input {song} --passage-id p1 --json` -> exit 0: the song's plain note list (mg.theory.notes/1) for the reference checkers
- `studio theory export-notes --input {song} --out {outdir}/notes.json --json` -> exit 0: also writes the note list to a file

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is exported (--project)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "humanize": {
      "description": "require the unhumanised realisation (an MGL plan input); a recorded input is refused",
      "enum": [
        "off"
      ],
      "type": "string"
    },
    "out": {
      "description": "also write the note list (canonical JSON, final LF) to this file",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing --out file",
      "type": "boolean"
    },
    "passage_id": {
      "description": "passage id written to the note list (default: the song title)",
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
    "notes": {
      "description": "mg.theory.notes/1 from what the product adapter scores: voices in the product's median-pitch order with instrument ranges, recomputed romans, the single key (null when it changes or is not major/minor), the chord-map phrase ends; not_carried names what the list cannot hold and reference says whether the reference runs or refuses",
      "properties": {
        "bars": {
          "minimum": 0,
          "type": "integer"
        },
        "checker_version": {
          "type": "string"
        },
        "chords": {
          "items": {
            "description": "tick, dur, roman, symbol, root_pc, pcs, bass_pc, seventh_pc",
            "type": "object"
          },
          "type": "array"
        },
        "meter": {
          "items": {
            "type": "integer"
          },
          "type": "array"
        },
        "not_carried": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "notes_sha256": {
          "type": "string"
        },
        "passage_id": {
          "type": "string"
        },
        "phrase_ends": {
          "items": {
            "type": "integer"
          },
          "type": "array"
        },
        "ppq": {
          "minimum": 1,
          "type": "integer"
        },
        "product_voice_scope": {
          "description": "status in_scope | out_of_scope | refused, detail",
          "type": "object"
        },
        "realisation": {
          "type": "object"
        },
        "reference": {
          "description": "outcome runs | refused, refused_because [reasons, each also in not_carried]",
          "type": "object"
        },
        "schema": {
          "enum": [
            "mg.theory.notes/1"
          ],
          "type": "string"
        },
        "voice_order": {
          "enum": [
            "median_pitch"
          ],
          "type": "string"
        },
        "voices": {
          "items": {
            "description": "name, rank, profile, range, track, notes [{tick, dur, pitch}]",
            "type": "object"
          },
          "type": "array"
        }
      },
      "required": [
        "schema",
        "passage_id",
        "ppq",
        "meter",
        "bars",
        "voices",
        "voice_order",
        "chords",
        "phrase_ends",
        "not_carried",
        "reference",
        "product_voice_scope",
        "notes_sha256",
        "realisation",
        "checker_version"
      ],
      "type": "object"
    },
    "notes_sha256": {
      "description": "sha256 of the song's notes (the same value theory check reports)",
      "type": "string"
    },
    "output": {
      "description": "with --out: {format, bytes, sha256, written}",
      "type": "object"
    },
    "realisation": {
      "description": "source, seed, humanize, groove",
      "type": "object"
    }
  },
  "required": [
    "notes",
    "notes_sha256",
    "realisation"
  ],
  "type": "object"
}
```

## studio theory harmony-notes

the chord of every bar judged from the sounding notes only (never the declared chords or the plan), the declared chord beside it, whether they agree, and every pitched note outside the heard chord by track, bar and beat

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio theory harmony-notes --input {song} --json` -> exit 0: the heard chord of every bar beside the declared one, and the notes outside it

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is read (--project)",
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
    "bars": {
      "items": {
        "description": "bar (from 1), start, heard and declared ({symbol, root, pitch_classes} or null), sounding, agreement (agree, differ, unknown)",
        "type": "object"
      },
      "type": "array"
    },
    "counts": {
      "description": "bars, heard, agree, differ, unknown, non_chord_tones",
      "type": "object"
    },
    "non_chord_tones": {
      "items": {
        "description": "track, track_index, bar, beat (from 1), offset, pitch, start",
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.studio.harmony_notes/1"
      ],
      "type": "string"
    },
    "text": {
      "description": "the same map, one line per bar and per non-chord tone",
      "type": "string"
    }
  },
  "required": [
    "schema",
    "bars",
    "non_chord_tones",
    "counts",
    "text"
  ],
  "type": "object"
}
```

## studio melody expectancy

the expectancy of every melody note and the inputs the model reads (MG-1647)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `explained`, `too_short`

Examples:

- `studio melody expectancy --input {song} --json` -> exit 0: the expectancy of every melody note with the inputs the model reads
- `studio melody expectancy --input {song} --params {"velocity_weight":1} --json` -> exit 2: an input the model does not read is refused (studio.usage.params) before the song is read

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is read (--project)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "track": {
      "description": "index of the melody track (default: the first lead track, else the first pitched track)",
      "maxLength": 4,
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
    "melody_notes": {
      "minimum": 0,
      "type": "integer"
    },
    "model_inputs": {
      "description": "everything the MG-225 model reads: pitch_before_previous, previous_pitch, pitch",
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "note": {
      "type": "string"
    },
    "notes": {
      "items": {
        "description": "index, tick, position, id, pitch, inputs (exactly model_inputs; absent = null), parts {proximity, registral_direction, intervallic_difference, registral_return}, total",
        "type": "object"
      },
      "type": "array"
    },
    "outcome": {
      "enum": [
        "explained",
        "too_short"
      ],
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.studio.melody_expectancy/1"
      ],
      "type": "string"
    },
    "scored": {
      "minimum": 0,
      "type": "integer"
    },
    "track": {
      "minimum": 0,
      "type": "integer"
    },
    "track_name": {
      "type": "string"
    }
  },
  "required": [
    "schema",
    "track",
    "model_inputs",
    "melody_notes",
    "scored",
    "notes",
    "outcome",
    "note"
  ],
  "type": "object"
}
```

## studio melody motifs

literal repeats found on the notes alone, ostinatos listed apart (MG-1648)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `found`, `none`

Examples:

- `studio melody motifs --input {song} --json` -> exit 0: the literal repeats of every pitched part, ostinatos listed apart
- `studio melody motifs --input {song} --params {"min_notes":2} --json` -> exit 2: an unknown parameter is refused (studio.usage.params)
- `studio melody motifs --input {song} --params {"start":"1:1"} --json` -> exit 2: a chosen start without track is refused (studio.usage.params)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is read (--project)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "start": {
      "description": "MG-3004: BAR:BEAT (from 1, the beat in halves, e.g. 1:4.5) where the person says the motif starts; needs track",
      "maxLength": 16,
      "minLength": 3,
      "type": "string"
    },
    "start_notes": {
      "description": "MG-3004: notes of the chosen motif, 4 to 8 (default 4); needs start",
      "maxLength": 1,
      "minLength": 1,
      "type": "string"
    },
    "track": {
      "description": "index of the one part to search (default: every pitched part that is not drums)",
      "maxLength": 4,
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
    "chosen": {
      "description": "MG-3004, only with start: track, start, position, notes, pitches, static, places, relatives, relatives_truncated",
      "type": "object"
    },
    "figure_notes": {
      "type": "object"
    },
    "motifs": {
      "items": {
        "description": "track, notes, pitches, tagged, static, places [{start, position, end, note_ids, tagged, first_bar, last_bar, loop_bars, section, pickup, downbeat_bar}] (two or more), relatives [{kind transposed (semitones) or rhythm_changed (changed_onsets, changed_lengths), start, position, end, note_ids, first_bar, last_bar, loop_bars, section, pickup, downbeat_bar}] (at most 64, never counted as places), relatives_truncated",
        "type": "object"
      },
      "type": "array"
    },
    "note": {
      "type": "string"
    },
    "ostinato_min_run": {
      "type": "integer"
    },
    "ostinatos": {
      "items": {
        "description": "track, notes, pitches, run (3 or more back to back), start, position, end, tagged, static, first_bar, last_bar, loop_bars",
        "type": "object"
      },
      "type": "array"
    },
    "outcome": {
      "enum": [
        "found",
        "none"
      ],
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.studio.melody_motifs/1"
      ],
      "type": "string"
    },
    "shared": {
      "items": {
        "description": "MG-2045: offsets, durations, intervals, parts [{track, start, first_pitch, transposition}] (two or more parts, same rhythm and same intervals; empty with --track)",
        "type": "object"
      },
      "type": "array"
    },
    "shared_truncated": {
      "type": "boolean"
    },
    "tracks": {
      "items": {
        "type": "integer"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "figure_notes",
    "ostinato_min_run",
    "tracks",
    "motifs",
    "ostinatos",
    "outcome",
    "note",
    "shared",
    "shared_truncated"
  ],
  "type": "object"
}
```

## studio melody recurrence

how often the themes and the hook come back, read from the notes and not from tags (MG-3831)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `repeated`, `not_repeated`, `unknown`

Examples:

- `studio melody recurrence --input {song} --json` -> exit 0: where the themes and the hook come back, read from the notes, and whether any figure repeats
- `studio melody recurrence --input {song} --params {"min_notes":2} --json` -> exit 2: an unknown parameter is refused (studio.usage.params)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is read (--project)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "recall": {
      "description": "MG-3047: label every place exact or transformed (with its changes) against the reference place, and count both per theme, hook and figure",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "declared_hook": {
      "description": "source (marked, theme_named_hook, first_theme, none), state (measured, not_declared, mark_empty, not_played), theme or mark, places, sections_with_hook, recurrence, return_match, distinctiveness (null when it cannot be measured)",
      "type": "object"
    },
    "figures": {
      "items": {
        "description": "track, track_name, notes (5 to 16), places (two or more); at most 32",
        "type": "object"
      },
      "type": "array"
    },
    "figures_total": {
      "minimum": 0,
      "type": "integer"
    },
    "note": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "repeated",
        "not_repeated",
        "unknown"
      ],
      "type": "string"
    },
    "reason": {
      "type": "string"
    },
    "returns": {
      "items": {
        "description": "MG-3323: per recorded theme, then the measured hook: name, kind (theme, hook), found (a later place in the notes), bars (1-based, of the later places), searched (section types), summary",
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.hook_recurrence/1"
      ],
      "type": "string"
    },
    "sections": {
      "minimum": 0,
      "type": "integer"
    },
    "themes": {
      "items": {
        "description": "every recorded theme: theme, theme_notes, checkable, reason, places [{track, track_name, bar, position, start, end, section, semitones or moved_in_scale, tagged, note_ids; with recall: recall (exact, transformed), changes, reference}], recall_counts {exact, transformed} with recall, sections_with_theme, realised_interval_recurrence (share of sections that play it, tagged or not)",
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "sections",
    "themes",
    "declared_hook",
    "outcome",
    "figures",
    "figures_total",
    "note"
  ],
  "type": "object"
}
```

## studio song dead-sections

whole bars where no part sounds, as located findings (MG-1649)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `dead_sections`, `none`

Examples:

- `studio song dead-sections --input {song} --json` -> exit 0: the whole bars where no part sounds (a lead rest over a playing band is not listed)
- `studio song dead-sections --input {song} --params {"min_bars":2} --json` -> exit 2: an unknown parameter is refused (studio.usage.params)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is read (--project)",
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
    "bars_examined": {
      "minimum": 0,
      "type": "integer"
    },
    "counts": {
      "type": "object"
    },
    "findings": {
      "items": {
        "description": "code song.dead_section, advisory, violated, location {position, start_tick, end_tick, section}, first_bar, bars",
        "type": "object"
      },
      "type": "array"
    },
    "note": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "dead_sections",
        "none"
      ],
      "type": "string"
    },
    "schema": {
      "enum": [
        "midigenesis.findings/1"
      ],
      "type": "string"
    }
  },
  "required": [
    "schema",
    "counts",
    "findings",
    "bars_examined",
    "outcome",
    "note"
  ],
  "type": "object"
}
```

## studio song completeness

what the plan promised: every planned part and section has notes, a planned rest, or a gap with the reason

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `complete`, `gaps`, `no_plan`

Examples:

- `studio song completeness --input {song} --json` -> exit 0: what the plan promised and whether it is in the song

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is read (--project)",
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
    "counts": {
      "type": "object"
    },
    "extra_parts": {
      "description": "parts of the song that the plan does not name",
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "note": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "complete",
        "gaps",
        "no_plan"
      ],
      "type": "string"
    },
    "places": {
      "items": {
        "description": "one per planned part and section: part, role, section, section_index, state (sounding, gap, planned_rest), reason (section_missing, part_missing, part_muted, no_notes), notes",
        "type": "object"
      },
      "type": "array"
    },
    "plan": {
      "description": "detached: the song was edited after its plan, which is kept for reference",
      "enum": [
        "attached",
        "detached",
        "none"
      ],
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.studio.song_completeness/1"
      ],
      "type": "string"
    },
    "sections": {
      "items": {
        "description": "name, start_bar (1-based, 0 when missing), bars, present",
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "outcome",
    "plan",
    "sections",
    "places",
    "counts",
    "extra_parts",
    "note"
  ],
  "type": "object"
}
```

## studio song sections

each section with its label and the bar where the notes really change, or unknown

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `all_found`, `some_unknown`, `no_sections`

Examples:

- `studio song sections --input {song} --json` -> exit 0: each section with its label and the bar where the notes change, or unknown

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is read (--project)",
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
    "changes": {
      "description": "every bar where the notes change, the first sounding bar included",
      "items": {
        "type": "integer"
      },
      "type": "array"
    },
    "labels_from": {
      "enum": [
        "plan",
        "song"
      ],
      "type": "string"
    },
    "note": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "all_found",
        "some_unknown",
        "no_sections"
      ],
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.studio.song_sections/1"
      ],
      "type": "string"
    },
    "sections": {
      "items": {
        "description": "label, planned_bar, bars, boundary (a bar found in the notes, or unknown), offset_bars, reason (no_notes, no_change_near)",
        "type": "object"
      },
      "type": "array"
    },
    "unnamed_changes": {
      "description": "changes at which no section starts",
      "items": {
        "type": "integer"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "outcome",
    "labels_from",
    "sections",
    "changes",
    "unnamed_changes",
    "note"
  ],
  "type": "object"
}
```

## studio song lineage

where a phrase came from (--track N --bars FROM-TO): every version that changed it, who made it, and the declared references

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio song lineage --track 1 --bars none --input {song} --json` -> exit 2: bars that are not FROM-TO are refused (studio.usage.bars)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "bars": {
      "description": "the phrase: bars FROM-TO, from 1, both included",
      "maxLength": 32,
      "minLength": 3,
      "type": "string"
    },
    "branch": {
      "description": "branch whose head is read (--project)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "notes": {
      "description": "also say for every note which version wrote it and which candidate it was accepted from",
      "type": "boolean"
    },
    "revision": {
      "description": "version id (default: the head of --branch)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "track": {
      "description": "number of the track in the song",
      "maxLength": 9,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "track",
    "bars"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "authors": {
      "description": "MG-1628: who produced the phrase, from the listed steps only: roles (every assistant role once, in first-touch order), person, import, system",
      "type": "object"
    },
    "history": {
      "description": "walked (versions read), status (closed: every one could be read; open), open_at, problem",
      "type": "object"
    },
    "note_origins": {
      "items": {
        "description": "--notes only, one per note: note, start, bar, pitch, version and author that last wrote it, candidate, candidate_hash and accepted_in (empty: not accepted from a candidate), changed_since, unknown",
        "type": "object"
      },
      "type": "array"
    },
    "phrase": {
      "description": "track, track_name, first_bar, last_bar, notes",
      "type": "object"
    },
    "references": {
      "description": "declared (reference, licence, declared_by, url, date), status (declared, none_declared), note",
      "type": "object"
    },
    "revision": {
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.studio.phrase_lineage/1"
      ],
      "type": "string"
    },
    "steps": {
      "items": {
        "description": "every version that changed the phrase, oldest first: revision, sequence, author, author_type, role, model, operation, reason, created_at, parents, notes_added, notes_removed",
        "type": "object"
      },
      "type": "array"
    },
    "token": {
      "type": "string"
    }
  },
  "required": [
    "schema",
    "revision",
    "token",
    "phrase",
    "steps",
    "references",
    "history"
  ],
  "type": "object"
}
```

## studio song replay

make every version again from its kept plan and name the first version, part and event that differ

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `reproduced`, `differs`, `nothing_to_replay`

Examples:

- `studio song replay --input {song} --json` -> exit 0: every version made again from its kept plan, and the first one that differs

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose history is replayed, default main",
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
  "description": "first_difference is always present besides the typed fields: null, or revision, sequence, state and for differs track, track_name, event, kept and replayed (tick and event, null where that side has ended)",
  "properties": {
    "branch": {
      "type": "string"
    },
    "builds": {
      "items": {
        "description": "toolchain (compiler, fpMode, buildType, engineVersion, sourceCommit, qt, python, cmake, platformSdk), missing (names of unknown values), differs_from_running",
        "type": "object"
      },
      "type": "array"
    },
    "counts": {
      "description": "versions per state",
      "type": "object"
    },
    "head": {
      "type": "string"
    },
    "not_established": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "outcome": {
      "description": "differs: a kept plan gives other music, or none",
      "enum": [
        "reproduced",
        "differs",
        "nothing_to_replay"
      ],
      "type": "string"
    },
    "running": {
      "description": "the toolchain of this program, with missing",
      "type": "object"
    },
    "schema": {
      "enum": [
        "mg.studio.song_replay/1"
      ],
      "type": "string"
    },
    "versions": {
      "items": {
        "description": "first to last: revision, sequence, operation, author, author_type, model (null when none is recorded), build (index in builds), state (reproduced, differs, failed, not_replayable), reason (initial, edited, no_plan, or the message of a failed plan), music_sha256, replay_sha256",
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "outcome",
    "branch",
    "head",
    "versions",
    "counts",
    "builds",
    "running",
    "not_established"
  ],
  "type": "object"
}
```

## studio album record

the album's one id, and whether every branch, version view and album run shows it

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `consistent`, `different`, `no_album`

Examples:

- `studio album record --input {song} --json` -> exit 0: the album id and the places that show it (no_album for a single song)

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
    "album_id": {
      "type": "string"
    },
    "note": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "consistent",
        "different",
        "no_album"
      ],
      "type": "string"
    },
    "places": {
      "items": {
        "description": "kind (branch, version, run), name, album_id as shown there",
        "type": "object"
      },
      "type": "array"
    },
    "problems": {
      "description": "each names the place that shows another id or none",
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "revision": {
      "minimum": 1,
      "type": "integer"
    },
    "schema": {
      "enum": [
        "mg.studio.album_record/1"
      ],
      "type": "string"
    },
    "title": {
      "type": "string"
    }
  },
  "required": [
    "schema",
    "outcome",
    "places",
    "problems",
    "note"
  ],
  "type": "object"
}
```

## studio album stage

the album-stage record: what the album declares beside what each song holds, per song and per join (--out FILE writes it)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio album stage --project {project} --json` -> exit 7: without an album there is no record to write

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album": {
      "description": "album revision token, default the head",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "check": {
      "description": "read this written record and say whether this build can read it; opens no project",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "write the record to this file (outside the project)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing file",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "album": {
      "type": "object"
    },
    "album_revision": {
      "description": "with --check: the album revision the record describes",
      "type": "string"
    },
    "note": {
      "type": "string"
    },
    "outcome": {
      "description": "with --check: readable (a refused record is an error album_stage.<reason>, exit 5)",
      "type": "string"
    },
    "output": {
      "description": "the written file: format, bytes, sha256, written (only with --out)",
      "type": "object"
    },
    "plan": {
      "description": "per track: planned key, tempo and energy (or unknown), the song version and the song's own values, and which of key and tempo differ",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "record": {
      "description": "mg.album.stage/3; every field, one per line\n  schema\n      name and version of this record format\n  album_revision\n      the album revision the record describes\n  album_head\n      the newest album revision when the record was written\n  songs_read\n      which version of each song was measured: always the newest version of each song, also for an older album revision\n  binary_sha256\n      SHA-256 of the program that wrote the record\n  bible\n      what the whole album declares; the record holds it once\n  bible.motifs[].name\n      name of an album motif\n  bible.motifs[].mgl\n      the motif's notes and rhythm in MGL\n  bible.harmonic_signature\n      the chord sequence the album declares, as roman numerals; empty if none\n  bible.palette[].part\n      name of a part in the instrument palette\n  bible.palette[].program\n      General MIDI program of that part, 0 to 127\n  bible.tempo_band.min\n      slowest tempo the album allows, in beats per minute\n  bible.tempo_band.max\n      fastest tempo the album allows, in beats per minute\n  bible.keys[]\n      the keys the album allows\n  not_declared[]\n      the parts of the bible that are empty; they are never counted as kept\n  seam_tempo_rule\n      what the tempo at a join is compared with\n  songs[].id\n      id of the song in the album\n  songs[].position\n      place of the song in the album, from 1\n  songs[].bible_sha256\n      SHA-256 of the bible of the album revision that stored the measured song version, or unknown; a song without a version names the record's bible\n  songs[].song_version\n      the song version that was measured (rev_...); absent when the song has no version yet\n  songs[].declared.title\n      title the album gives the song\n  songs[].declared.tempo\n      tempo the album plans for the song, in beats per minute\n  songs[].declared.key\n      key the album plans for the song\n  songs[].realised\n      what the stored song really holds, or the word missing when the song has no version yet\n  songs[].realised.title\n      title stored in the song\n  songs[].realised.tempo_start\n      tempo at the first note position, in beats per minute\n  songs[].realised.tempo_end\n      tempo at the end of the song, in beats per minute\n  songs[].realised.keys[]\n      key at the start of the song, then every later key change\n  songs[].realised.programs[]\n      General MIDI programs of the pitched parts, each once\n  songs[].realised.motifs[]\n      the album motifs found in the song\n  songs[].realised.hooks[]\n      fingerprints of the song's hooks: figures of six notes the song states at least twice and that are no album motif; the same in every key and tempo\n  seams[].from\n      id of the song before the join\n  seams[].to\n      id of the song after the join\n  seams[].tempo.end\n      tempo at the end of the song before the join; absent when a song is missing\n  seams[].tempo.start\n      tempo at the start of the song after the join; absent when a song is missing\n  seams[].tempo.outcome\n      within_band, outside_band, or missing when a song has no version yet\n  seams[].key\n      the key relation the album declares for this join, or undeclared\n  seams[].key_outcome\n      holds, violated, undeclared (nothing is demanded) or missing (a song has no version yet)\n  sha256\n      SHA-256 of the record without this field; it shows damage\n",
      "type": "object"
    },
    "schema": {
      "description": "with --check: the record's version",
      "type": "string"
    },
    "songs": {
      "description": "with --check: the number of songs in the record",
      "type": "integer"
    },
    "songs_note": {
      "description": "with --album OLDER: the songs are today's newest versions, not those of that revision",
      "type": "string"
    }
  },
  "type": "object"
}
```

## studio album bible

ask a mock or a replay for the album's bible: without --approval it shows what it would send, with the shown code it makes one call

- Side effect: provider
- Needs: consent yes, budget yes, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused) 8 (consent_required) 9 (budget) 10 (provider_failure)
- Outcomes (`result.outcome`): `announced`, `would_send`, `stored`, `unchanged`

Examples:

- `studio album bible --project {project} --prompt darker --provider local:qwen --json` -> exit 7: no real model can be chosen, and without an album there is nothing to ask about

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "approval": {
      "description": "the code that the same command showed without it; approves exactly that text, receiver, limit and album",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "max_tokens": {
      "description": "limit of the reply, default 4096",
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
    "prompt": {
      "description": "your own request, sent beside the album's title, concept and present bible",
      "maxLength": 4000,
      "minLength": 1,
      "type": "string"
    },
    "provider": {
      "description": "the receiver: mock:<mock script file> or replay:<session audit file>; no real model",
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
    "provider",
    "prompt"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "album": {
      "description": "the album revision after the command",
      "type": "object"
    },
    "approval": {
      "description": "announced: the code that approves exactly this call",
      "type": "string"
    },
    "bible": {
      "description": "album bible, stored: the new bible",
      "type": "object"
    },
    "call": {
      "description": "the run manifest of the one call (mg.studio.provider_run)",
      "type": "object"
    },
    "max_tokens": {
      "type": "integer"
    },
    "note": {
      "type": "string"
    },
    "opinions": {
      "description": "album opinion, listed: oldest first; current is false when the bible changed since",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "outcome": {
      "type": "string"
    },
    "receiver": {
      "description": "announced: class, name and file sha256 of the receiver",
      "type": "object"
    },
    "stored_opinion": {
      "description": "album opinion, stored: the opinion beside the album",
      "type": "object"
    },
    "system": {
      "description": "announced: the instructions that would be sent",
      "type": "string"
    },
    "text": {
      "description": "announced: the text that would be sent",
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "album"
  ],
  "type": "object"
}
```

## studio album opinion

a second opinion on the album's bible, stored beside it and changing nothing; without --provider it lists the stored opinions

- Side effect: provider
- Needs: consent yes, budget yes, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused) 8 (consent_required) 9 (budget) 10 (provider_failure)
- Outcomes (`result.outcome`): `announced`, `would_send`, `stored`, `listed`

Examples:

- `studio album opinion --project {project} --json` -> exit 7: without an album there is no opinion to list

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "approval": {
      "description": "the code that the same command showed without it; approves exactly that text, receiver, limit and album",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "max_tokens": {
      "description": "limit of the reply, default 4096",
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
    "prompt": {
      "description": "your own request, sent beside the album's title, concept and present bible",
      "maxLength": 4000,
      "minLength": 1,
      "type": "string"
    },
    "provider": {
      "description": "the receiver: mock:<mock script file> or replay:<session audit file>; no real model",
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
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "album": {
      "description": "the album revision after the command",
      "type": "object"
    },
    "approval": {
      "description": "announced: the code that approves exactly this call",
      "type": "string"
    },
    "bible": {
      "description": "album bible, stored: the new bible",
      "type": "object"
    },
    "call": {
      "description": "the run manifest of the one call (mg.studio.provider_run)",
      "type": "object"
    },
    "max_tokens": {
      "type": "integer"
    },
    "note": {
      "type": "string"
    },
    "opinions": {
      "description": "album opinion, listed: oldest first; current is false when the bible changed since",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "outcome": {
      "type": "string"
    },
    "receiver": {
      "description": "announced: class, name and file sha256 of the receiver",
      "type": "object"
    },
    "stored_opinion": {
      "description": "album opinion, stored: the opinion beside the album",
      "type": "object"
    },
    "system": {
      "description": "announced: the instructions that would be sent",
      "type": "string"
    },
    "text": {
      "description": "announced: the text that would be sent",
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "album"
  ],
  "type": "object"
}
```

## studio theory fixtures generate

the MG-725 theory fixture split (--split dev|test) or the version 2 set (--version 2 --root REPO) from C++, byte-identical to validity.py

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 7 (refused)
- Outcomes (`result.outcome`): `generated`

Examples:

- `studio theory fixtures generate --split dev --out {outdir} --json` -> exit 0: the MG-725 version 1 development split, byte-identical to tests/r6/theory/fixtures/dev
- `studio theory fixtures generate --split train --out {outdir} --json` -> exit 2: an unknown split is refused with studio.usage.params
- `studio theory fixtures generate --split dev --out {outdir}/missing --json` -> exit 3: a missing output folder is studio.io.output
- `studio theory fixtures generate --version 2 --split test --out {outdir} --json` -> exit 2: version 2 has only the development set

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "definitions": {
      "description": "frozen definitions file whose sha256 the labels carry (default: the frozen version 1 sha256)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "existing folder; the files are written under <out>/<split>/",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "write into a non-empty <out>/<split>/ (same-named files are replaced, others left alone)",
      "type": "boolean"
    },
    "root": {
      "description": "version 2: the repository root holding the committed inputs (default: the working directory)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "split": {
      "description": "the MG-725 split: dev (1,605 files, committed) or test (36,264 files, pinned by group hashes)",
      "enum": [
        "dev",
        "test"
      ],
      "type": "string"
    },
    "version": {
      "description": "1 (default): the MG-725 split; 2: the MG-874/882/887 version 2 set (dev only) under <out>/fixtures-v2/",
      "enum": [
        1,
        2
      ],
      "type": "integer"
    }
  },
  "required": [
    "split",
    "out"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "definitions_sha256": {
      "type": "string"
    },
    "files": {
      "minimum": 0,
      "type": "integer"
    },
    "groups": {
      "description": "plan group -> {files, sha256 (set hash of the group's files)}",
      "type": "object"
    },
    "manifest_sha256": {
      "description": "version 2: sha256 of the regenerated manifest.json",
      "type": "string"
    },
    "outcome": {
      "enum": [
        "generated"
      ],
      "type": "string"
    },
    "output": {
      "description": "{written, files}; written is false in a dry run",
      "type": "object"
    },
    "schema": {
      "enum": [
        "mg.studio.theory_fixtures_generate/1"
      ],
      "type": "string"
    },
    "set_sha256": {
      "description": "set hash of every file, as the MG-725 manifest records it (dev paths prefixed dev/)",
      "type": "string"
    },
    "split": {
      "enum": [
        "dev",
        "test"
      ],
      "type": "string"
    },
    "version": {
      "enum": [
        1,
        2
      ],
      "type": "integer"
    }
  },
  "required": [
    "schema",
    "version",
    "split",
    "definitions_sha256",
    "files",
    "groups",
    "set_sha256",
    "output",
    "outcome"
  ],
  "type": "object"
}
```

## studio theory fixtures check

the MG-725 fixture manifest check from C++ (validity.py `theory check` problems; --no-regenerate, --self-test)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io)
- Outcomes (`result.outcome`): `pass`, `fail`

Examples:

- `studio theory fixtures check --root {outdir}/missing --definitions {outdir}/definitions.md --json` -> exit 3: a root without the committed fixtures is studio.io.inputs

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "definitions": {
      "description": "required (--definitions FILE): the frozen version 1 theory definitions",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "no_regenerate": {
      "description": "check the committed files only (no regeneration of the dev and test splits)",
      "type": "boolean"
    },
    "root": {
      "description": "repository root holding tests/r6/theory/fixtures (default: the working directory)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "self_test": {
      "description": "also plant validity.py's seven defects in memory copies and require each to be reported",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "action": {
      "enum": [
        "check",
        "check-definitions",
        "write-manifest"
      ],
      "type": "string"
    },
    "definitions_sha256": {
      "type": "string"
    },
    "files": {
      "minimum": 0,
      "type": "integer"
    },
    "manifest_sha256": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "pass",
        "fail",
        "written"
      ],
      "type": "string"
    },
    "output": {
      "type": "object"
    },
    "problem_count": {
      "minimum": 0,
      "type": "integer"
    },
    "problems": {
      "description": "validity.py problem strings, in its order",
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "regenerated": {
      "type": "boolean"
    },
    "schema": {
      "enum": [
        "mg.studio.theory_fixtures_check/1"
      ],
      "type": "string"
    },
    "self_test": {
      "type": "boolean"
    }
  },
  "required": [
    "schema",
    "action",
    "outcome",
    "problems",
    "problem_count",
    "definitions_sha256"
  ],
  "type": "object"
}
```

## studio theory fixtures check-definitions

the frozen theory definitions check from C++ (validity.py `theory check-definitions`; --self-test)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io)
- Outcomes (`result.outcome`): `pass`, `fail`

Examples:

- `studio theory fixtures check-definitions --root {outdir}/missing --definitions {outdir}/definitions.md --json` -> exit 3: a root without the version 1 manifest is studio.io.inputs

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "definitions": {
      "description": "required (--definitions FILE): the frozen version 1 theory definitions",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "root": {
      "description": "repository root holding the version 1 manifest (default: the working directory)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "self_test": {
      "description": "also check validity.py's three planted definitions defects",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "action": {
      "enum": [
        "check",
        "check-definitions",
        "write-manifest"
      ],
      "type": "string"
    },
    "definitions_sha256": {
      "type": "string"
    },
    "files": {
      "minimum": 0,
      "type": "integer"
    },
    "manifest_sha256": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "pass",
        "fail",
        "written"
      ],
      "type": "string"
    },
    "output": {
      "type": "object"
    },
    "problem_count": {
      "minimum": 0,
      "type": "integer"
    },
    "problems": {
      "description": "validity.py problem strings, in its order",
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "regenerated": {
      "type": "boolean"
    },
    "schema": {
      "enum": [
        "mg.studio.theory_fixtures_check/1"
      ],
      "type": "string"
    },
    "self_test": {
      "type": "boolean"
    }
  },
  "required": [
    "schema",
    "action",
    "outcome",
    "problems",
    "problem_count",
    "definitions_sha256"
  ],
  "type": "object"
}
```

## studio theory fixtures write-manifest

the MG-725 version 1 dev files and manifest from C++ under --out (validity.py `theory write-manifest`)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `written`

Examples:

- `studio theory fixtures write-manifest --root {outdir}/missing --definitions {outdir}/definitions.md --out {outdir} --json` -> exit 3: a root without the existing manifest is studio.io.inputs

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "definitions": {
      "description": "required (--definitions FILE): the frozen version 1 theory definitions",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "existing folder; dev files under <out>/dev/, the manifest as <out>/manifest.json",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "write into a non-empty <out>/dev/ (same-named files are replaced, others left alone) and replace <out>/manifest.json",
      "type": "boolean"
    },
    "root": {
      "description": "repository root holding the existing manifest (default: the working directory)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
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
    "action": {
      "enum": [
        "check",
        "check-definitions",
        "write-manifest"
      ],
      "type": "string"
    },
    "definitions_sha256": {
      "type": "string"
    },
    "files": {
      "minimum": 0,
      "type": "integer"
    },
    "manifest_sha256": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "pass",
        "fail",
        "written"
      ],
      "type": "string"
    },
    "output": {
      "type": "object"
    },
    "problem_count": {
      "minimum": 0,
      "type": "integer"
    },
    "problems": {
      "description": "validity.py problem strings, in its order",
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "regenerated": {
      "type": "boolean"
    },
    "schema": {
      "enum": [
        "mg.studio.theory_fixtures_check/1"
      ],
      "type": "string"
    },
    "self_test": {
      "type": "boolean"
    }
  },
  "required": [
    "schema",
    "action",
    "outcome",
    "problems",
    "problem_count",
    "definitions_sha256"
  ],
  "type": "object"
}
```

## studio run

run a JSON-lines script of studio requests (--script FILE --transcript FILE); --atomic: on a draft branch, one commit to --branch only when every line succeeds

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 6 (export) 7 (refused) 8 (consent_required) 9 (budget) 10 (provider_failure)
- Outcomes (`result.outcome`): `committed`, `unchanged`, `completed`, `failed`

Examples:

- `studio run --script {outdir}/missing.jsonl --transcript {outdir}/t.jsonl --atomic --input {song} --json` -> exit 3: a missing script file is an I/O error (studio.io.input); nothing runs

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "atomic": {
      "description": "all or nothing on the target branch (--atomic)",
      "type": "boolean"
    },
    "branch": {
      "description": "target branch, default main",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "continue_on_error": {
      "description": "run the later lines after a failing line (--continue-on-error)",
      "type": "boolean"
    },
    "overwrite": {
      "description": "replace an existing transcript file",
      "type": "boolean"
    },
    "script": {
      "description": "the script (JSON lines, docs/cli/schema/studio-script.schema.json)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "transcript": {
      "description": "the transcript output file (JSON lines)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "script",
    "transcript"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "atomic": {
      "type": "boolean"
    },
    "executed": {
      "minimum": 0,
      "type": "integer"
    },
    "failed": {
      "minimum": 0,
      "type": "integer"
    },
    "lines": {
      "minimum": 1,
      "type": "integer"
    },
    "ok": {
      "minimum": 0,
      "type": "integer"
    },
    "outcome": {
      "enum": [
        "committed",
        "unchanged",
        "completed",
        "failed"
      ],
      "type": "string"
    },
    "received": {
      "description": "MG-4363: the last provider reply a line received that was neither shown nor kept: text, bytes, sha256, stop_reason, turn, usable and line (the script line); returned here once, never in the transcript (which keeps result_sha256 only)",
      "type": "object"
    },
    "received_earlier": {
      "description": "MG-4363: the replies before it, in order, when there were several",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "script_sha256": {
      "type": "string"
    },
    "target_branch": {
      "type": "string"
    },
    "transcript": {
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
    }
  },
  "required": [
    "outcome",
    "lines",
    "executed",
    "ok",
    "failed",
    "target_branch",
    "atomic",
    "script_sha256",
    "transcript"
  ],
  "type": "object"
}
```

## studio replay

re-execute a script transcript (--transcript FILE) from its recorded start with its recorded --seed and --clock and report per-line identity (exit code, result hash, content hash); writes nothing

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `identical`, `differs`

Examples:

- `studio replay --transcript {outdir}/missing.jsonl --input {song} --json` -> exit 3: a missing transcript is an I/O error (studio.io.input)
- `studio replay --transcript {outdir}/missing.jsonl --require-build --input {song} --json` -> exit 3: MG-2669: with --require-build a missing transcript is still an I/O error; another build is refused (studio.replay.build, 7)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "unused: the target branch is the recorded one",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "require_build": {
      "description": "MG-2669: refuse (studio.replay.build) unless the running build is the one that recorded the transcript",
      "type": "boolean"
    },
    "transcript": {
      "description": "a transcript written by studio run",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "transcript"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "build_match": {
      "type": "boolean"
    },
    "differing": {
      "items": {
        "properties": {
          "fields": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "line": {
            "type": "integer"
          }
        },
        "required": [
          "line",
          "fields"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "identical": {
      "minimum": 0,
      "type": "integer"
    },
    "identity_rate": {
      "maximum": 1,
      "minimum": 0,
      "type": "number"
    },
    "lines": {
      "minimum": 1,
      "type": "integer"
    },
    "outcome": {
      "enum": [
        "identical",
        "differs"
      ],
      "type": "string"
    },
    "received": {
      "description": "MG-4363: as in studio run: a reply a replayed line received and that was neither shown nor kept",
      "type": "object"
    },
    "received_earlier": {
      "description": "MG-4363: the replies before it, when there were several",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "replay_outcome": {
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "lines",
    "identical",
    "identity_rate",
    "differing",
    "build_match"
  ],
  "type": "object"
}
```

## studio song create

the studio's AI song flow headless (brief, plan, review, generate, approve) on the draft branch song-<brief sha12>; offline by default, --provider mock:|replay: through consent and budget, --approve for step 5

- Side effect: write
- Needs: consent yes, budget yes, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused) 8 (consent_required) 9 (budget) 10 (provider_failure)
- Outcomes (`result.outcome`): `reached`, `awaiting_approval`, `approved`, `would_send`

Examples:

- `studio song create --brief {song} --until generate --input {song} --seed 20261203 --json` -> exit 4: a brief file that is not a JSON brief (here the song itself) is refused before anything is saved (studio.parse.brief); with an mg.composer.brief/1 or R6-004 sidecar brief the offline flow runs to generate on the draft song-<brief sha12>
- `studio song create --brief {song} --until plan --approve --input {song} --json` -> exit 2: --approve with --until before approve is refused (studio.usage.approve)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "abandon_stored_plan": {
      "description": "--abandon-stored-plan ID: give up the paid plan ID that waits in this song and ask for a new one; the new one costs again",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "abandon_uncertain": {
      "description": "--abandon-uncertain: record an uncertain plan request as abandoned and ask again",
      "type": "boolean"
    },
    "accept_plan_value": {
      "description": "--accept-plan-value FIELD (repeatable): take the plan's value for that conflict field (tempo, meter, key); another name exits 2 (studio.usage.accept_plan_value)",
      "items": {
        "maxLength": 32,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 3,
      "minItems": 1,
      "type": "array"
    },
    "approve": {
      "description": "--approve: the person's approval of step 5",
      "type": "boolean"
    },
    "attempts": {
      "description": "--attempts N: make the reviewed plan at seeds seed..seed+N-1 and keep the best composite (ties: lowest seed); N above 1 needs --until generate or approve (studio.usage.attempts)",
      "type": "integer"
    },
    "branch": {
      "description": "branch the draft starts from, default main",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "brief": {
      "description": "brief file: an R6-004 sidecar (midigenesis.r6.brief_targets.v1) or an mg.composer.brief/1 object",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "fallback": {
      "description": "--fallback offline: the announced built-in plan after a provider failure (another value exits 2)",
      "maxLength": 16,
      "minLength": 1,
      "type": "string"
    },
    "guard_pad_bass": {
      "description": "--guard-pad-bass true|false: repair a stuck pad or bass line of the finished song and list each repair; stored with the song (default true for a new song; give it with the call that reaches generate)",
      "type": "boolean"
    },
    "lane": {
      "description": "--lane offline: run the offline stages only and list the skipped provider stages; a provider other than offline, or another value, exits 2 (studio.usage.lane)",
      "maxLength": 16,
      "minLength": 1,
      "type": "string"
    },
    "layers": {
      "description": "--layers N: how many tracks the AI song has, drums included (2 to 32); without it the AI decides",
      "maximum": 32,
      "minimum": 2,
      "type": "integer"
    },
    "model": {
      "description": "model label of the plan request",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "write the draft head as SMF after generate",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "out_dir": {
      "description": "--out-dir DIR: write DIR/song.mid and DIR/song.mgl (the generation plan) at generate; not with --out, --plan-out or --until before generate (studio.usage.out_dir)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace existing output files",
      "type": "boolean"
    },
    "plan_out": {
      "description": "write the generation plan MGL after review",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "plan_prompt": {
      "description": "--plan-prompt N: prompt version of the plan request to the provider, 1 to 10 (default 2; 4 adds the role ranges and engine minimums; 5, 6 and 7 are 2, 3 and 4 with VOICING described as heard; 8, 9 and 10 are 5, 6 and 7 with FOLLOW HARMONY, VARIATION, DEVELOPMENT and ENERGY a TO b described as heard); needs --provider and a flow without a plan (studio.usage.plan_prompt)",
      "type": "integer"
    },
    "provider": {
      "description": "offline (default), mock:<mock script file> or replay:<session audit file>",
      "maxLength": 4100,
      "minLength": 1,
      "type": "string"
    },
    "resume": {
      "description": "--resume: continue the flow of this brief from its stored step",
      "type": "boolean"
    },
    "session": {
      "description": "budget session label, default studio",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "tuning": {
      "description": "--tuning NAME: one of drop_d, drop_c_sharp and drop_c; the bass may then go below E1",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "until": {
      "description": "last step to run: brief, plan, review, generate or approve (default; another value exits 2, studio.usage.until)",
      "maxLength": 16,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "brief"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "abandoned": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "attempts": {
      "description": "with --attempts N above 1: requested, kept_seed, profile, profile_note, list (seed, outcome kept | scored | failed, score, coverage, engine_swap_count, engine_swaps, reason)",
      "type": "object"
    },
    "brief_file": {
      "type": "object"
    },
    "brief_sha256": {
      "type": "string"
    },
    "calls": {
      "type": "integer"
    },
    "draft": {
      "type": "string"
    },
    "engine_swap_count": {
      "description": "once the song is made: in how many parts of a section another engine than the asked one played, or none; absent in a flow made before this was recorded",
      "minimum": 0,
      "type": "integer"
    },
    "engine_swaps": {
      "description": "when there are any: track, section, bars, asked and played engine, reason",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "fallback": {
      "properties": {
        "used": {
          "type": "boolean"
        }
      },
      "required": [
        "used"
      ],
      "type": "object"
    },
    "flags": {
      "description": "from generate on, when the finished song has no notes, a silent section or the like; counts_apart true: not a success; no flag is no proof of a good song",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "generation_plan_sha256": {
      "type": "string"
    },
    "genre": {
      "properties": {
        "available": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "default": {
          "type": "string"
        },
        "fallback_announced": {
          "type": "boolean"
        },
        "requested": {
          "type": "string"
        },
        "used": {
          "type": "string"
        }
      },
      "required": [
        "requested",
        "used",
        "fallback_announced",
        "default",
        "available"
      ],
      "type": "object"
    },
    "lane": {
      "description": "with --lane offline: name, stages_run, stages_skipped (stage, reason), outbound_connections 0",
      "type": "object"
    },
    "layers": {
      "description": "when a number was chosen: chosen, plan_max_tokens (the answer tokens the plan may take), cost",
      "type": "object"
    },
    "names_checked": {
      "description": "how many names of the person's private name list the plan was checked for (absent without a list; also in the error result of a refused plan)",
      "type": "integer"
    },
    "outcome": {
      "enum": [
        "reached",
        "awaiting_approval",
        "approved",
        "would_send"
      ],
      "type": "string"
    },
    "output": {
      "type": "object"
    },
    "pad_bass_repairs": {
      "description": "with --guard-pad-bass, once the song is made: track, section, engine, start_bar, bars, reasons and what is left",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "plan": {
      "description": "attempt, source (model | offline_fallback), status, text_sha256, divergences, decisions (from review on: field, brief, plan, decision, source), translation (what became of each part of the brief); from_plan (the tempo or metre that nobody chose and that the plan decided), flags (no notes, silent section, ...; no flag is no proof of a good song) repair (failed checks, changed and dropped statements) length_fit (the plan's length against the brief's, only when it is outside the allowed range) and rejected_turns (each model reply the checks rejected: turn, codes, text_sha256 = the local draft content hash, text = present | not_in_copy | no_plan; never the text) when there are any; taken_up true: a stored plan that waited was used and nothing was sent, with reply_count (a number, or unknown when it was not stored)",
      "type": "object"
    },
    "plan_output": {
      "type": "object"
    },
    "plan_prompt": {
      "description": "with --plan-prompt: the prompt version of the plan request",
      "type": "integer"
    },
    "plan_run_note": {
      "description": "only when the song is made and the note that its plan's generation has run could not be stored: why, and that --resume stores it",
      "type": "string"
    },
    "prerequisites": {
      "description": "with --dry-run when a plan request would be sent (also in the error result of a consent or budget refusal): brief, provider, consent and budget, each name, status (ok, refused, not_checked) and detail; a refused item also has reason_code, the error's code (MG-1379), and the error result's fallback carries the same reason_code",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "provider": {
      "description": "class, name, is_mock (absent offline)",
      "type": "object"
    },
    "received": {
      "description": "MG-4205, MG-4363: a plan reply that arrived and was neither used nor kept (cut, not a JSON object, or any error after it; error result, also with --fallback offline): text, bytes, sha256, stop_reason, turn, usable; the text is returned here once and is not kept in the song",
      "type": "object"
    },
    "received_earlier": {
      "description": "MG-4363: the replies before `received`, in turn order, when two or more were neither used nor kept",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "refused_plan": {
      "description": "after a plan refused after its one repair turn (error result; also with --fallback offline): attempt, text_sha256, lines, located (code, where, message), reasons, repair_turns_used, repair_limit",
      "type": "object"
    },
    "replies": {
      "description": "MG-4205, error result of a failed plan request: turn, stop_reason, fence_removed of each delivered reply (also plan.replies)",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "resumed": {
      "type": "boolean"
    },
    "review": {
      "description": "restored: the brief fields restored on the reviewed plan",
      "type": "object"
    },
    "revision": {
      "description": "branch, id, content_hash of the draft head",
      "type": "object"
    },
    "seed": {
      "type": "integer"
    },
    "shared_channels": {
      "description": "once the song is made, when tracks with different instruments share a MIDI channel: a sentence that names the first two",
      "type": "string"
    },
    "specialists": {
      "description": "once the song is made: role, run and reason of the harmony, percussion, counterpoint and expression specialists",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "step": {
      "enum": [
        "brief",
        "plan",
        "review",
        "generate",
        "approve"
      ],
      "type": "string"
    },
    "unused_words": {
      "description": "from plan on, when the built-in planner made the plan: the words of the brief that had no effect on the song",
      "items": {
        "type": "string"
      },
      "type": "array"
    }
  },
  "required": [
    "step",
    "outcome",
    "draft",
    "brief_sha256",
    "seed",
    "calls",
    "fallback",
    "abandoned"
  ],
  "type": "object"
}
```

## studio song status

the step a headless song flow reached, its plan and draft head (read-only)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio song status --input {song} --json` -> exit 0: no flow in a fresh song

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "the flow's draft branch (song-<sha12>); default the newest flow",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "brief": {
      "description": "the brief file whose flow to show",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "layers": {
      "description": "--layers N, when the song was made with it",
      "maximum": 32,
      "minimum": 2,
      "type": "integer"
    },
    "tuning": {
      "description": "--tuning NAME, when the song was made with it",
      "maxLength": 32,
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
    "approved": {
      "type": "boolean"
    },
    "brief_saved": {
      "type": "boolean"
    },
    "cut_reply": {
      "description": "MG-4205: when the flow's plan reply was cut at the output limit: cut, stop_reason, bytes, sha256, turn (never the text)",
      "type": "object"
    },
    "draft": {
      "description": "empty when the song has no flow",
      "type": "string"
    },
    "engine_swap_count": {
      "description": "of the made song, as song create says it",
      "minimum": 0,
      "type": "integer"
    },
    "engine_swaps": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "flow_step": {
      "type": "string"
    },
    "note": {
      "type": "string"
    },
    "plan": {
      "type": "object"
    },
    "refused_plan": {
      "description": "when the flow's plan was refused after its repair turn: attempt, text_sha256, lines, located (code, where, message), reasons, repair_turns_used, repair_limit",
      "type": "object"
    },
    "revision": {
      "type": "object"
    },
    "specialists": {
      "description": "once the song is made: role, run and reason of the harmony, percussion, counterpoint and expression specialists",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "step": {
      "description": "the last step reached, empty when none",
      "type": "string"
    },
    "waiting_plan": {
      "description": "when a plan by a model is stored and not used yet: attempt (the ID of its request), readable (false: its text or its parts are missing or changed)",
      "type": "object"
    }
  },
  "required": [
    "draft",
    "step",
    "flow_step",
    "brief_saved",
    "note"
  ],
  "type": "object"
}
```

## studio validity metamorphic

metamorphic relation census of registered metrics (or --component canary, the harness self-check); no song needed

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 7 (refused)
- Outcomes (`result.outcome`): `pass`, `violations`, `incomplete`

Examples:

- `studio validity metamorphic --component canary --out {outdir} --json` -> exit 0: harness self-check: the planted bug is found (outcome violations) and its counterexample written
- `studio validity metamorphic --metrics harmony.scale_alignment --relation transpose --cases 20 --json` -> exit 0: one registered metric under transposition, 20 generated cases
- `studio validity metamorphic --relation rotate --json` -> exit 2: an unknown relation is refused with studio.usage.relation
- `studio validity metamorphic --metrics harmony.scale_alignment --max-seconds 0 --json` -> exit 0: MG-3066: a zero time budget runs no pair; every pair is skipped with reason time_budget and the outcome is incomplete

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "branch": {
      "description": "branch whose head is read, default main",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "cases": {
      "description": "generated cases per metric and relation, 1..10000, default 100",
      "maxLength": 6,
      "minLength": 1,
      "type": "string"
    },
    "component": {
      "description": "metric (registered metrics, default) or canary (the harness self-check)",
      "enum": [
        "metric",
        "canary"
      ],
      "type": "string"
    },
    "max_seconds": {
      "description": "MG-3066: time budget in whole seconds, 0..86400; checked before each metric and relation pair, pairs not started in time are skipped with reason time_budget and the outcome is incomplete",
      "maxLength": 6,
      "minLength": 1,
      "type": "string"
    },
    "metrics": {
      "description": "comma-separated metric ids or all (default all non-audio metrics)",
      "maxLength": 65536,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "existing folder for counterexample files",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace existing counterexample files",
      "type": "boolean"
    },
    "relation": {
      "description": "comma-separated relation keys or all (default all; canary: transpose)",
      "maxLength": 1024,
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
    "cases": {
      "minimum": 1,
      "type": "integer"
    },
    "component": {
      "enum": [
        "metric",
        "canary"
      ],
      "type": "string"
    },
    "manifest": {
      "properties": {
        "build": {
          "type": "object"
        },
        "command": {
          "type": "string"
        },
        "metric_registry_size": {
          "minimum": 0,
          "type": "integer"
        },
        "relation_declarations_sha256": {
          "type": "string"
        },
        "schema": {
          "type": "string"
        },
        "seed": {
          "type": "string"
        }
      },
      "required": [
        "schema",
        "command",
        "build",
        "seed",
        "relation_declarations_sha256",
        "metric_registry_size"
      ],
      "type": "object"
    },
    "metrics": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "outcome": {
      "enum": [
        "pass",
        "violations",
        "incomplete"
      ],
      "type": "string"
    },
    "relations": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "runs": {
      "items": {
        "properties": {
          "cases": {
            "minimum": 0,
            "type": "integer"
          },
          "counterexample_files": {
            "items": {
              "type": "string"
            },
            "type": "array"
          },
          "metric": {
            "type": "string"
          },
          "relation": {
            "type": "string"
          },
          "schema": {
            "type": "string"
          },
          "violations": {
            "minimum": 0,
            "type": "integer"
          }
        },
        "required": [
          "schema",
          "metric",
          "relation",
          "cases",
          "violations",
          "counterexample_files"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "midigenesis.r6.validity_metamorphic.v1"
      ],
      "type": "string"
    },
    "seed": {
      "type": "string"
    },
    "skipped": {
      "items": {
        "properties": {
          "metric": {
            "type": "string"
          },
          "reason": {
            "type": "string"
          },
          "relation": {
            "type": "string"
          }
        },
        "required": [
          "metric",
          "relation",
          "reason"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "time_budget": {
      "description": "MG-3066: only with --max-seconds",
      "properties": {
        "max_seconds": {
          "minimum": 0,
          "type": "integer"
        },
        "pairs_not_run": {
          "minimum": 0,
          "type": "integer"
        },
        "stopped": {
          "type": "boolean"
        }
      },
      "required": [
        "max_seconds",
        "stopped",
        "pairs_not_run"
      ],
      "type": "object"
    },
    "totals": {
      "type": "object"
    }
  },
  "required": [
    "schema",
    "component",
    "outcome",
    "seed",
    "cases",
    "metrics",
    "relations",
    "runs",
    "skipped",
    "totals",
    "manifest"
  ],
  "type": "object"
}
```

## studio validity levels

construct planting levels 0..5 of the song with metric values per piece and per song

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): `pass`, `violations`, `incomplete`, `summarised`, `void`

Examples:

- `studio validity levels --input {song} --construct repetition --json` -> exit 0: the six repetition levels of the song with every non-audio metric value per piece
- `studio validity levels --input {song} --levels 6 --json` -> exit 2: a level outside 0..5 is refused with studio.usage.level
- `studio validity levels --summary rho --recorded {outdir}/none.json --json` -> exit 3: MG-929: a recorded list that does not exist is studio.io.levels_summary

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "branch": {
      "description": "branch whose head is read, default main",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "construct": {
      "description": "comma-separated construct names or all (default all)",
      "maxLength": 1024,
      "minLength": 1,
      "type": "string"
    },
    "levels": {
      "description": "comma-separated levels 0..5 (default all)",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "metrics": {
      "description": "comma-separated metric ids or all (default all non-audio metrics)",
      "maxLength": 65536,
      "minLength": 1,
      "type": "string"
    },
    "min_clusters": {
      "description": "MG-929: validated minimum number of song clusters for intervals, integer >= 2 (default 12)",
      "maxLength": 6,
      "minLength": 1,
      "type": "string"
    },
    "recorded": {
      "description": "MG-929: list of recorded validity levels results {stratum, results [{song, seed, file, status}]}",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "stratum": {
      "description": "MG-929: stratum label of the summary rows (default the list's, else main)",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "summary": {
      "description": "MG-929: summarise recorded results (E43 song and metric rows) instead of planting; needs --recorded, no song",
      "enum": [
        "rho"
      ],
      "type": "string"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "the planting result, or with --summary rho the mg.studio.levels_summary/1 block (stratum, threshold, min_clusters, songs, metrics, controls, verdicts, void)",
  "properties": {
    "columns": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "controls": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "input_sha256": {
      "type": "string"
    },
    "levels": {
      "items": {
        "maximum": 5,
        "minimum": 0,
        "type": "integer"
      },
      "type": "array"
    },
    "manifest": {
      "properties": {
        "build": {
          "type": "object"
        },
        "command": {
          "type": "string"
        },
        "metric_registry_size": {
          "minimum": 0,
          "type": "integer"
        },
        "relation_declarations_sha256": {
          "type": "string"
        },
        "schema": {
          "type": "string"
        },
        "seed": {
          "type": "string"
        }
      },
      "required": [
        "schema",
        "command",
        "build",
        "seed",
        "relation_declarations_sha256",
        "metric_registry_size"
      ],
      "type": "object"
    },
    "metrics": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "min_clusters": {
      "minimum": 2,
      "type": "integer"
    },
    "outcome": {
      "enum": [
        "pass",
        "violations",
        "incomplete",
        "summarised",
        "void"
      ],
      "type": "string"
    },
    "pieces": {
      "items": {
        "properties": {
          "construct": {
            "type": "string"
          },
          "label": {
            "type": "object"
          },
          "level": {
            "maximum": 5,
            "minimum": 0,
            "type": "integer"
          },
          "piece_sha256": {
            "type": "string"
          },
          "status": {
            "enum": [
              "ok",
              "inconsistent",
              "inapplicable"
            ],
            "type": "string"
          }
        },
        "required": [
          "construct",
          "level",
          "status",
          "label",
          "piece_sha256"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "midigenesis.r6.validity_levels.v1",
        "mg.studio.levels_summary/1"
      ],
      "type": "string"
    },
    "seed": {
      "type": "string"
    },
    "skipped": {
      "items": {
        "properties": {
          "metric": {
            "type": "string"
          },
          "reason": {
            "type": "string"
          }
        },
        "required": [
          "metric",
          "reason"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "song": {
      "type": "object"
    },
    "song_id": {
      "type": "string"
    },
    "songs": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "stratum": {
      "type": "string"
    },
    "threshold": {
      "type": "number"
    },
    "verdicts": {
      "type": "object"
    },
    "void": {
      "items": {
        "type": "string"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "outcome"
  ],
  "type": "object"
}
```

## studio validity matrix

registered metric values of the song head (per piece and per song)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): `pass`, `incomplete`

Examples:

- `studio validity matrix --input {song} --json` -> exit 0: every non-audio registered metric value of the song head
- `studio validity matrix --input {song} --engine-family contrast --json` -> exit 0: the metric values of the plan realised with the contrast engine family (MG-897), with its cell counts

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "branch": {
      "description": "branch whose head is read, default main",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "engine_family": {
      "description": "declared (the plan's engines), primary, alternate or contrast: the engine family the --input MGL plan is realised with (MG-897); another name is refused with studio.usage.engine_family",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "metrics": {
      "description": "comma-separated metric ids or all (default all non-audio metrics)",
      "maxLength": 65536,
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
    "columns": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "engine_family": {
      "properties": {
        "authored_cells": {
          "minimum": 0,
          "type": "integer"
        },
        "engine_cells": {
          "minimum": 0,
          "type": "integer"
        },
        "fallback": {
          "minimum": 0,
          "type": "integer"
        },
        "fallbacks": {
          "items": {
            "properties": {
              "diagnostic": {
                "type": "string"
              },
              "fallback_engine": {
                "type": "string"
              },
              "family_pick": {
                "type": "boolean"
              },
              "refusing_engine": {
                "type": "string"
              },
              "section": {
                "type": "string"
              },
              "track": {
                "type": "string"
              }
            },
            "required": [
              "track",
              "section",
              "refusing_engine",
              "fallback_engine",
              "diagnostic",
              "family_pick"
            ],
            "type": "object"
          },
          "type": "array"
        },
        "kept_declared": {
          "minimum": 0,
          "type": "integer"
        },
        "name": {
          "enum": [
            "declared",
            "primary",
            "alternate",
            "contrast"
          ],
          "type": "string"
        },
        "notes_sha256": {
          "type": "string"
        },
        "own_engine": {
          "minimum": 0,
          "type": "integer"
        },
        "substituted": {
          "minimum": 0,
          "type": "integer"
        }
      },
      "required": [
        "name",
        "engine_cells",
        "substituted",
        "kept_declared",
        "fallback",
        "authored_cells"
      ],
      "type": "object"
    },
    "manifest": {
      "properties": {
        "build": {
          "type": "object"
        },
        "command": {
          "type": "string"
        },
        "metric_registry_size": {
          "minimum": 0,
          "type": "integer"
        },
        "relation_declarations_sha256": {
          "type": "string"
        },
        "schema": {
          "type": "string"
        },
        "seed": {
          "type": "string"
        }
      },
      "required": [
        "schema",
        "command",
        "build",
        "seed",
        "relation_declarations_sha256",
        "metric_registry_size"
      ],
      "type": "object"
    },
    "outcome": {
      "enum": [
        "pass",
        "incomplete"
      ],
      "type": "string"
    },
    "pieces": {
      "items": {
        "properties": {
          "piece": {
            "type": "string"
          },
          "piece_sha256": {
            "type": "string"
          }
        },
        "required": [
          "piece",
          "piece_sha256"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "midigenesis.r6.validity_matrix.v1"
      ],
      "type": "string"
    },
    "skipped": {
      "items": {
        "properties": {
          "metric": {
            "type": "string"
          },
          "reason": {
            "type": "string"
          }
        },
        "required": [
          "metric",
          "reason"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "song": {
      "type": "object"
    },
    "song_id": {
      "type": "string"
    },
    "unknown": {
      "minimum": 0,
      "type": "integer"
    }
  },
  "required": [
    "schema",
    "outcome",
    "song_id",
    "columns",
    "pieces",
    "song",
    "unknown",
    "skipped",
    "manifest"
  ],
  "type": "object"
}
```

## studio validity critique-set write

regenerate the MG-701 critique validation set (statements.jsonl, README.md, manifest.json) from facts.json and the frozen template list

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `written`

Examples:

- `studio validity critique-set write --facts {outdir}/facts.json --templates {outdir}/templates.json --out {outdir} --json` -> exit 3: a facts file that does not exist is studio.io.critique_set
- `studio validity critique-set write --facts {outdir}/facts.json --json` -> exit 2: write without --templates and --out is studio.usage.params

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "facts": {
      "description": "the MG-701 facts.json (midigenesis.r6.critique_facts.v1)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "existing output folder for statements.jsonl, README.md and manifest.json",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace files that exist in the output folder",
      "type": "boolean"
    },
    "templates": {
      "description": "the frozen template list (scripts/experiments/critique_templates.json)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "facts",
    "templates",
    "out"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "action": {
      "enum": [
        "write"
      ],
      "type": "string"
    },
    "counts": {
      "description": "{by_label, by_class} of the regenerated statements",
      "type": "object"
    },
    "files": {
      "items": {
        "properties": {
          "bytes": {
            "minimum": 0,
            "type": "integer"
          },
          "format": {
            "type": "string"
          },
          "name": {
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
          "name",
          "format",
          "bytes",
          "sha256",
          "written"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "manifest_sha256": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "written"
      ],
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.studio.critique_set/1"
      ],
      "type": "string"
    },
    "set_sha256": {
      "type": "string"
    },
    "statements": {
      "minimum": 0,
      "type": "integer"
    }
  },
  "required": [
    "schema",
    "action",
    "outcome",
    "statements",
    "counts",
    "set_sha256",
    "manifest_sha256",
    "files"
  ],
  "type": "object"
}
```

## studio validity critique-set check

check a critique validation set folder against a fresh regeneration, its manifest hashes and the construction-label rules; outcome matches | differs

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): `matches`, `differs`

Examples:

- `studio validity critique-set check --set {outdir} --templates {outdir}/templates.json --json` -> exit 3: a set folder without its files is studio.io.critique_set
- `studio validity critique-set check --json` -> exit 2: check without --set and --templates is studio.usage.params

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "set": {
      "description": "a critique set folder holding facts.json, statements.jsonl, README.md and manifest.json",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "templates": {
      "description": "the frozen template list",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "set",
    "templates"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "statements, counts and set_sha256 are always present and null when the set could not be regenerated",
  "properties": {
    "action": {
      "enum": [
        "check"
      ],
      "type": "string"
    },
    "manifest_sha256": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "matches",
        "differs"
      ],
      "type": "string"
    },
    "problems": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.studio.critique_set/1"
      ],
      "type": "string"
    }
  },
  "required": [
    "schema",
    "action",
    "outcome",
    "problems",
    "manifest_sha256"
  ],
  "type": "object"
}
```

## studio validity paraphrase-audit

audit the frozen MG-713 brief paraphrase set: explicit mentions, targets and the manifest set sha256; outcome clean | problems

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): `clean`, `problems`

Examples:

- `studio validity paraphrase-audit --briefs {outdir} --sidecars {outdir} --paraphrases {outdir}/none --json` -> exit 3: a paraphrase folder that does not exist is studio.io.paraphrase_audit
- `studio validity paraphrase-audit --json` -> exit 2: the audit without its folders is studio.usage.params

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "briefs": {
      "description": "folder of the brief .md files (tests/fixtures/r6/main/briefs)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "paraphrases": {
      "description": "the frozen paraphrase set folder with manifest.json (tests/r6/metamorphic/briefs)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "sidecars": {
      "description": "folder of the brief target sidecars (tests/fixtures/r6/main/sidecars)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "briefs",
    "sidecars",
    "paraphrases"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "briefs": {
      "items": {
        "properties": {
          "brief_id": {
            "type": "string"
          },
          "problems": {
            "items": {
              "type": "string"
            },
            "type": "array"
          }
        },
        "required": [
          "brief_id",
          "problems"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "outcome": {
      "enum": [
        "clean",
        "problems"
      ],
      "type": "string"
    },
    "paraphrases": {
      "minimum": 0,
      "type": "integer"
    },
    "problem_count": {
      "minimum": 0,
      "type": "integer"
    },
    "problems": {
      "description": "every problem in the order of the Python para_target_problems",
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "rows": {
      "items": {
        "properties": {
          "brief_id": {
            "type": "string"
          },
          "id": {
            "type": "string"
          },
          "problems": {
            "items": {
              "type": "string"
            },
            "type": "array"
          }
        },
        "required": [
          "id",
          "brief_id",
          "problems"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.studio.paraphrase_audit/1"
      ],
      "type": "string"
    },
    "set": {
      "properties": {
        "files": {
          "type": "object"
        },
        "manifest_set_sha256": {
          "type": "string"
        },
        "problems": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "set_matches": {
          "type": "boolean"
        },
        "set_sha256": {
          "type": "string"
        }
      },
      "required": [
        "files",
        "set_sha256",
        "manifest_set_sha256",
        "set_matches",
        "problems"
      ],
      "type": "object"
    }
  },
  "required": [
    "schema",
    "outcome",
    "paraphrases",
    "rows",
    "briefs",
    "problems",
    "problem_count",
    "set"
  ],
  "type": "object"
}
```

## studio validity plan-fields

the MG-716 fields of two generation plans and their same/flip verdicts, with target checks given --targets and --text

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse)
- Outcomes (`result.outcome`): `agree`, `differ`

Examples:

- `studio validity plan-fields --a {outdir}/a.mgl --b {outdir}/b.mgl --json` -> exit 3: a plan file that does not exist is studio.io.plan_fields
- `studio validity plan-fields --a {outdir}/a.mgl --json` -> exit 2: plan-fields without --b is studio.usage.params

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "a": {
      "description": "plan MGL of the original brief",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "announced": {
      "description": "comma list of fields whose fallback was announced",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "b": {
      "description": "plan MGL of the paraphrase",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "genre_a": {
      "description": "genre used for plan a (result.genre.used)",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "genre_b": {
      "description": "genre used for plan b",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "genre_probe": {
      "description": "genre used for the probe",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "probe": {
      "description": "plan MGL of the neutral probe (defaults)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "targets": {
      "description": "brief target sidecar JSON (with --text)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "text": {
      "description": "file holding the paraphrase text (with --targets)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "a",
    "b"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "defaults (an object, or null without --defaults) is always present",
  "properties": {
    "a": {
      "type": "object"
    },
    "b": {
      "type": "object"
    },
    "fields": {
      "description": "per field {original, paraphrase, verdict} plus target, stated and target_check with --targets",
      "type": "object"
    },
    "flips": {
      "minimum": 0,
      "type": "integer"
    },
    "outcome": {
      "enum": [
        "agree",
        "differ"
      ],
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.studio.plan_fields/1"
      ],
      "type": "string"
    }
  },
  "required": [
    "schema",
    "outcome",
    "a",
    "b",
    "fields",
    "flips"
  ],
  "type": "object"
}
```

## studio lab check-set

check a frozen set against its regeneration (E06/E60 cases, the MG-717 level set from recorded results or a songs folder); outcome matches | differs | level_set_mismatch | manifest_not_frozen

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): `matches`, `differs`, `level_set_mismatch`, `manifest_not_frozen`

Examples:

- `studio lab check-set --manifest {outdir}/none.json --regenerate-from e60-cases --json` -> exit 3: a frozen case set that does not exist is studio.io.check_set
- `studio lab check-set --regenerate-from e06-cases --json` -> exit 2: check-set without --manifest is studio.usage.params

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "frozen": {
      "description": "frozen record of a level manifest (default frozen.json beside it)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "manifest": {
      "description": "the frozen set: a cases.json (E06, E60) or the MG-717 level manifest",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "recorded": {
      "description": "list of recorded validity levels results {stratum, results [{song, seed, file, status}]} (level sets)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "regenerate_from": {
      "description": "e06-cases, e60-cases or levels:DIR (plant every .mgl of DIR in process)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "manifest"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "differing (a count, or null when the frozen record cannot be compared entry by entry) is always present",
  "properties": {
    "actual_sha256": {
      "description": "the manifest file bytes, or the canonical dump of the regenerated cases",
      "type": "string"
    },
    "compared": {
      "minimum": 0,
      "type": "integer"
    },
    "differing_entries": {
      "items": {
        "type": "string"
      },
      "maxItems": 20,
      "type": "array"
    },
    "expected_sha256": {
      "description": "frozen record: frozen.json manifest_sha256, or the canonical dump of the frozen cases",
      "type": "string"
    },
    "kind": {
      "enum": [
        "levels",
        "e06-cases",
        "e60-cases"
      ],
      "type": "string"
    },
    "matches": {
      "type": "boolean"
    },
    "outcome": {
      "enum": [
        "matches",
        "differs",
        "level_set_mismatch",
        "manifest_not_frozen"
      ],
      "type": "string"
    },
    "reason": {
      "type": "string"
    },
    "regenerated_entries": {
      "minimum": 0,
      "type": "integer"
    },
    "regenerated_sha256": {
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.studio.check_set/1"
      ],
      "type": "string"
    }
  },
  "required": [
    "schema",
    "kind",
    "outcome",
    "matches",
    "expected_sha256",
    "actual_sha256",
    "regenerated_sha256",
    "compared",
    "differing_entries"
  ],
  "type": "object"
}
```

## studio mgl grammar

the MGL grammar bundle: EBNF or grammar JSON, byte-identical to docs/mgl/grammar (no song needed)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio mgl grammar --format ebnf --json` -> exit 0: the EBNF text of MGL 1 and its sha256
- `studio mgl grammar --format yaml --json` -> exit 2: an unknown format is refused with studio.usage.mgl_format

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "format": {
      "description": "grammar form: ebnf or json (default json)",
      "maxLength": 16,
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
    "format": {
      "enum": [
        "ebnf",
        "json"
      ],
      "type": "string"
    },
    "path": {
      "type": "string"
    },
    "sha256": {
      "type": "string"
    },
    "text": {
      "type": "string"
    }
  },
  "required": [
    "format",
    "path",
    "sha256",
    "text"
  ],
  "type": "object"
}
```

## studio mgl diagnostics

the MGL diagnostic registry: --list every code, or --explain CODE (entry and whether a fix exists)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio mgl diagnostics --explain mgl.sem.unknown_engine --json` -> exit 0: the registry entry of mgl.sem.unknown_engine, fixable true
- `studio mgl diagnostics --explain mgl.sem.unknown_engin --json` -> exit 2: an unregistered code is refused with studio.usage.mgl_code naming the nearest code

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "explain": {
      "description": "one code's registry entry",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "list": {
      "description": "every registered code in registry order",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "codes": {
      "items": {
        "properties": {
          "code": {
            "type": "string"
          },
          "severity": {
            "type": "string"
          },
          "stage": {
            "type": "string"
          }
        },
        "required": [
          "code",
          "stage",
          "severity"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "count": {
      "minimum": 0,
      "type": "integer"
    },
    "entry": {
      "properties": {
        "code": {
          "type": "string"
        },
        "fixable": {
          "type": "boolean"
        }
      },
      "required": [
        "code",
        "fixable"
      ],
      "type": "object"
    },
    "registry_schema": {
      "type": "string"
    }
  },
  "required": [
    "registry_schema"
  ],
  "type": "object"
}
```

## studio mgl fuzz

MGL fuzzing: grammar-coverage or uniform sentence campaign, or the byte mutation fuzzer on --mgl (legacy mgl fuzz)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io)
- Outcomes (`result.outcome`): `clean`, `findings`

Examples:

- `studio mgl fuzz --mode bytes --mgl {song} --seed 7 --cases 20 --json` -> exit 0: 20 byte mutants of the song through every stage, the same counts as midigenesis mgl fuzz --seed 7 --iterations 20
- `studio mgl fuzz --mode grammar --cases 0 --json` -> exit 2: a case count outside 1..5000 is refused

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "cases": {
      "description": "1..5000, default 200",
      "maxLength": 4,
      "minLength": 1,
      "type": "string"
    },
    "mgl": {
      "description": "the MGL plan file (MGL text or MGL JSON, at most 1 MiB)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "mode": {
      "description": "grammar, uniform or bytes",
      "maxLength": 16,
      "minLength": 1,
      "type": "string"
    },
    "seed": {
      "description": "whole number seed",
      "maxLength": 20,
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
    "cases": {
      "type": "integer"
    },
    "cases_requested": {
      "type": "integer"
    },
    "finding_list": {
      "items": {
        "properties": {
          "index": {
            "minimum": 0,
            "type": "integer"
          },
          "kind": {
            "type": "string"
          },
          "stage": {
            "type": "string"
          }
        },
        "required": [
          "kind",
          "stage",
          "index"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "findings": {
      "type": "integer"
    },
    "mode": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "clean",
        "findings"
      ],
      "type": "string"
    },
    "seed": {
      "type": "integer"
    }
  },
  "required": [
    "mode",
    "seed",
    "cases_requested",
    "cases",
    "findings",
    "finding_list",
    "outcome"
  ],
  "type": "object"
}
```

## studio mgl roundtrip

the five formatter round-trip properties (P1..P5) on --mgl FILE; a failing property is an outcome

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse)
- Outcomes (`result.outcome`): `holds`, `fails`

Examples:

- `studio mgl roundtrip --mgl {song} --json` -> exit 0: P1..P5 on the song

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "mgl": {
      "description": "the MGL plan file (MGL text or MGL JSON, at most 1 MiB)",
      "maxLength": 4096,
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
    "outcome": {
      "enum": [
        "holds",
        "fails"
      ],
      "type": "string"
    },
    "properties": {
      "items": {
        "properties": {
          "id": {
            "type": "string"
          },
          "outcome": {
            "enum": [
              "held",
              "failed",
              "skipped"
            ],
            "type": "string"
          },
          "reason": {
            "type": "string"
          }
        },
        "required": [
          "id",
          "outcome",
          "reason"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "properties",
    "outcome"
  ],
  "type": "object"
}
```

## studio mgl validate

validation diagnostics of --mgl FILE (the checkPlan of mgl validate and MCP); --fixes adds the offered fixes

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio mgl validate --mgl {song} --fixes --json` -> exit 0: a valid plan: no diagnostics of error severity

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "fixes": {
      "description": "add the MG-750 machine-applicable fixes",
      "type": "boolean"
    },
    "mgl": {
      "description": "the MGL plan file (MGL text or MGL JSON, at most 1 MiB)",
      "maxLength": 4096,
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
    "diagnostics": {
      "items": {
        "properties": {
          "code": {
            "type": "string"
          },
          "column": {
            "type": "integer"
          },
          "fixes": {
            "items": {
              "properties": {
                "edits": {
                  "items": {
                    "type": "object"
                  },
                  "type": "array"
                },
                "rationale": {
                  "type": "string"
                }
              },
              "required": [
                "rationale",
                "edits"
              ],
              "type": "object"
            },
            "type": "array"
          },
          "hint": {
            "type": "string"
          },
          "line": {
            "type": "integer"
          },
          "message": {
            "type": "string"
          },
          "path": {
            "type": "string"
          },
          "severity": {
            "type": "string"
          }
        },
        "required": [
          "severity",
          "code",
          "message",
          "path",
          "line",
          "column"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "errors": {
      "type": "integer"
    },
    "ok": {
      "type": "boolean"
    }
  },
  "required": [
    "ok",
    "errors",
    "diagnostics"
  ],
  "type": "object"
}
```

## studio mgl repair

one offline repair turn on --mgl FILE at --info code|locator|hint|fix through the mock provider (--provider mock only)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 7 (refused)
- Outcomes (`result.outcome`): `repaired`, `improved`, `unchanged`, `worse`, `not_applicable`

Examples:

- `studio mgl repair --mgl {song} --provider mock --info fix --json` -> exit 0: a valid song: not_applicable, no repair turn
- `studio mgl repair --mgl {song} --provider claude --json` -> exit 7: any provider other than mock is refused before a provider exists

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "counterexamples": {
      "description": "also send every problem as a typed counterexample, hard or soft, and the statements to keep",
      "type": "boolean"
    },
    "info": {
      "description": "information level: code, locator, hint or fix (default fix)",
      "maxLength": 16,
      "minLength": 1,
      "type": "string"
    },
    "mgl": {
      "description": "the MGL plan file (MGL text or MGL JSON, at most 1 MiB)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "provider": {
      "description": "mock only; anything else exits 7",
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
    "changed_kept": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "cost_usd": {
      "type": "number"
    },
    "counterexamples": {
      "type": "object"
    },
    "errors_after": {
      "type": "integer"
    },
    "errors_before": {
      "type": "integer"
    },
    "info": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "repaired",
        "improved",
        "unchanged",
        "worse",
        "not_applicable"
      ],
      "type": "string"
    },
    "provider_class": {
      "enum": [
        "mock"
      ],
      "type": "string"
    },
    "sent": {
      "type": "object"
    }
  },
  "required": [
    "info",
    "provider_class",
    "cost_usd",
    "errors_before",
    "errors_after",
    "outcome"
  ],
  "type": "object"
}
```

## studio album arc

album order score under a named order profile against all other orders (--order-profile NAME; none: no profile chosen)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `scored`, `no_profile_chosen`

Examples:

- `studio album arc --project {project} --order-profile classic-v1 --json` -> exit 7: without an album there is no order to score
- `studio album arc --project {project} --json` -> exit 7: without --order-profile nothing is scored (no profile chosen); here the workspace has no album

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album": {
      "description": "album revision token, default the head",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "deciding_pair": {
      "description": "MG-1421: also report the adjacent pair and rule that separate the chosen order from the next best one",
      "type": "boolean"
    },
    "order_profile": {
      "description": "order profile of the frozen catalogue: classic-v1, rise-v1 or arch-v1 (no default)",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "rank": {
      "description": "MG-1419: also report the album order's rank and ties among the compared orders",
      "type": "boolean"
    },
    "suggest_order": {
      "description": "MG-2673: also report an advisory order reaching the best score (never applied)",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "album": {
      "type": "object"
    },
    "album_order_profile": {
      "type": "string"
    },
    "arc": {
      "description": "percentile (number, null when no order was compared) besides the typed fields",
      "properties": {
        "best_score": {
          "minimum": 0,
          "type": "integer"
        },
        "distribution": {
          "type": "object"
        },
        "method": {
          "enum": [
            "exhaustive",
            "sampled"
          ],
          "type": "string"
        },
        "observed_score": {
          "minimum": 0,
          "type": "integer"
        },
        "orders": {
          "minimum": 0,
          "type": "integer"
        },
        "profile": {
          "type": "string"
        },
        "rank": {
          "description": "MG-1419, --rank only: 1 + compared orders with a strictly lower score",
          "minimum": 1,
          "type": "integer"
        },
        "rule": {
          "type": "string"
        },
        "seed": {
          "minimum": 0,
          "type": "integer"
        },
        "statement": {
          "type": "string"
        },
        "tie_statement": {
          "description": "MG-1419: present when ties > 0",
          "type": "string"
        },
        "ties": {
          "description": "MG-1419: other compared orders with exactly the album order's score",
          "minimum": 0,
          "type": "integer"
        },
        "worst_score": {
          "minimum": 0,
          "type": "integer"
        }
      },
      "required": [
        "statement"
      ],
      "type": "object"
    },
    "deciding_pair": {
      "description": "MG-1421, only with --deciding-pair on a scored report with orders compared; next_order, next_score, rule and pair are null when no order scores above the chosen one",
      "properties": {
        "chosen_is_album": {
          "type": "boolean"
        },
        "chosen_order": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "chosen_score": {
          "minimum": 0,
          "type": "integer"
        },
        "statement": {
          "type": "string"
        }
      },
      "required": [
        "chosen_order",
        "chosen_score",
        "chosen_is_album",
        "statement"
      ],
      "type": "object"
    },
    "note": {
      "type": "string"
    },
    "order": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "outcome": {
      "enum": [
        "scored",
        "no_profile_chosen"
      ],
      "type": "string"
    },
    "suggestion": {
      "description": "MG-2673, only with --suggest-order on a scored report with orders compared",
      "properties": {
        "applied": {
          "enum": [
            false
          ],
          "type": "boolean"
        },
        "order": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "same_as_album": {
          "type": "boolean"
        },
        "score": {
          "minimum": 0,
          "type": "integer"
        },
        "statement": {
          "type": "string"
        }
      },
      "required": [
        "order",
        "score",
        "applied",
        "same_as_album",
        "statement"
      ],
      "type": "object"
    },
    "tracks": {
      "items": {
        "properties": {
          "id": {
            "type": "string"
          },
          "measured": {
            "type": "boolean"
          }
        },
        "required": [
          "id",
          "measured"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "outcome",
    "album",
    "order",
    "tracks",
    "arc",
    "note"
  ],
  "type": "object"
}
```

## studio album timbre

graded timbre consistency of the album's songs against the declared palette (exact, family, distance; a descriptor)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `measured`, `not_measured`, `not_applicable`

Examples:

- `studio album timbre --project {project} --json` -> exit 7: without an album there is no palette to read

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album": {
      "description": "album revision token, default the head",
      "maxLength": 128,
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
    "album": {
      "type": "object"
    },
    "note": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "measured",
        "not_measured",
        "not_applicable"
      ],
      "type": "string"
    },
    "timbre": {
      "description": "mean_exact, mean_family, min_exact, max_exact and each track's exact, family and distance are always present: numbers 0..1, or null when there is no pitched part or nothing was measured (not listed as required because the schema subset has no nullable type)",
      "properties": {
        "measured": {
          "minimum": 0,
          "type": "integer"
        },
        "not_measured": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "palette_families": {
          "items": {
            "type": "integer"
          },
          "type": "array"
        },
        "palette_programs": {
          "items": {
            "type": "integer"
          },
          "type": "array"
        },
        "reason": {
          "type": "string"
        },
        "statement": {
          "type": "string"
        },
        "status": {
          "enum": [
            "measured",
            "not_measured",
            "not_applicable"
          ],
          "type": "string"
        },
        "tracks": {
          "items": {
            "properties": {
              "measured": {
                "type": "boolean"
              },
              "parts": {
                "minimum": 0,
                "type": "integer"
              },
              "programs": {
                "items": {
                  "type": "integer"
                },
                "type": "array"
              },
              "track": {
                "type": "string"
              }
            },
            "required": [
              "track",
              "measured",
              "parts",
              "programs"
            ],
            "type": "object"
          },
          "type": "array"
        }
      },
      "required": [
        "status",
        "reason",
        "palette_programs",
        "palette_families",
        "tracks",
        "measured",
        "not_measured",
        "statement"
      ],
      "type": "object"
    }
  },
  "required": [
    "outcome",
    "album",
    "timbre",
    "note"
  ],
  "type": "object"
}
```

## studio album motif-map

where each bible motif occurs per song, voice, section and bar, with a chance baseline per coverage figure

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `mapped`, `no_motifs`

Examples:

- `studio album motif-map --project {project} --json` -> exit 7: without an album there is nothing to map

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album": {
      "description": "album revision token, default the head",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "order_links": {
      "description": "MG-1415: also report the adjacent-pair motif links of the album order and of one seeded shuffled order (--seed)",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "map: mg.album.motif_map/1, null when the bible declares no motif",
  "properties": {
    "album": {
      "type": "object"
    },
    "note": {
      "type": "string"
    },
    "order": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "order_links": {
      "description": "MG-1415, --order-links only: mg.album.motif_order_links/1",
      "type": "object"
    },
    "outcome": {
      "enum": [
        "mapped",
        "no_motifs"
      ],
      "type": "string"
    },
    "statement": {
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "album",
    "order",
    "note"
  ],
  "type": "object"
}
```

## studio album links

share of each song's undeclared melodic figures found in another song of the album, with a chance baseline

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `measured`, `not_measured`

Examples:

- `studio album links --project {project} --json` -> exit 7: without an album there is nothing to measure

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album": {
      "description": "album revision token, default the head",
      "maxLength": 128,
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
  "description": "also rate, chance, rate_over_chance and verdict, always present: numbers and the verdict string when measured, null when the outcome is not_measured",
  "properties": {
    "album": {
      "type": "object"
    },
    "links": {
      "description": "mg.album.links/1: figures, chance interval, songs, motifs and the located links",
      "type": "object"
    },
    "note": {
      "type": "string"
    },
    "order": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "outcome": {
      "enum": [
        "measured",
        "not_measured"
      ],
      "type": "string"
    },
    "reason": {
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "album",
    "order",
    "links",
    "note"
  ],
  "type": "object"
}
```

## studio album duplicates

near-duplicate passages between the album's songs in three representations, declared motif uses masked (a bent reprise too); a pair alike only in its contour has the level `worth_a_look` beside its verdict (MG-4196)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `flagged`, `clear`, `too_few_songs`

Examples:

- `studio album duplicates --project {project} --json` -> exit 7: without an album there is nothing to compare

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album": {
      "description": "album revision token, default the head",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "controls": {
      "description": "add the guard controls: palettes, baseline, planted-copy probes, mask specificity (MG-2704)",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "album": {
      "type": "object"
    },
    "controls": {
      "description": "mg.album.duplicates.controls/1, only with --controls",
      "type": "object"
    },
    "note": {
      "type": "string"
    },
    "order": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "outcome": {
      "enum": [
        "flagged",
        "clear",
        "too_few_songs"
      ],
      "type": "string"
    },
    "report": {
      "description": "mg.album.duplicates/1; a pair whose flags are all contour flags also has level worth_a_look (its verdict stays flagged), bent motif reprises are masked with kind bent, and detector.hints_version names mg-4196/1 then (MG-4196); reprise_marks is there only when the album has reprise marks: each with its status honoured, not_in_notes, too_short, not_covering, unused or stale, and the flags of an honoured mark are listed there instead of under the pair (MG-3338)",
      "type": "object"
    },
    "tracks": {
      "description": "one row per album track: its branch and the song version compared (both null without a song)",
      "items": {
        "description": "also branch and song_revision, always present: strings, or null without a song",
        "properties": {
          "id": {
            "type": "string"
          }
        },
        "required": [
          "id"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "outcome",
    "album",
    "order",
    "tracks",
    "report",
    "note"
  ],
  "type": "object"
}
```

## studio album reprise

Mark an intended reprise: list, add (--mark --from --to) or remove (--unmark N) the passages that return in a later song on purpose; album duplicates checks each mark against the notes

- Side effect: write
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 6 (export) 7 (refused)
- Outcomes (`result.outcome`): `listed`, `marked`, `unmarked`

Examples:

- `studio album reprise --project {project} --json` -> exit 7: without an album there are no marks

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "base": {
      "description": "album token the change is prepared against; required with mark and unmark",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "from": {
      "description": "one passage: TRACK:PART:FIRSTBAR-LASTBAR (album track id, part name in that song, bars from 1)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "mark": {
      "description": "add a mark; needs from, to and base",
      "type": "boolean"
    },
    "note": {
      "description": "a note kept with the mark",
      "maxLength": 200,
      "minLength": 1,
      "type": "string"
    },
    "to": {
      "description": "the passage that repeats it, in another song of the album, in the same form",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "unmark": {
      "description": "remove the mark with this number; needs base",
      "maxLength": 3,
      "minLength": 1,
      "pattern": "^[0-9]+$",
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
    "album": {
      "type": "object"
    },
    "marks": {
      "items": {
        "properties": {
          "from": {
            "type": "string"
          },
          "from_bars": {
            "items": {
              "minimum": 1,
              "type": "integer"
            },
            "type": "array"
          },
          "from_part": {
            "type": "string"
          },
          "note": {
            "type": "string"
          },
          "number": {
            "minimum": 1,
            "type": "integer"
          },
          "to": {
            "type": "string"
          },
          "to_bars": {
            "items": {
              "minimum": 1,
              "type": "integer"
            },
            "type": "array"
          },
          "to_part": {
            "type": "string"
          }
        },
        "required": [
          "number",
          "from",
          "from_part",
          "from_bars",
          "to",
          "to_part",
          "to_bars"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "outcome": {
      "enum": [
        "listed",
        "marked",
        "unmarked"
      ],
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "album",
    "marks"
  ],
  "type": "object"
}
```

## studio album sequence

best order of the album's measured tracks under its relation plan and an optional order profile, with the permutation baseline (positions among the album's orders, not quality)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `sequenced`, `nothing_to_order`

Examples:

- `studio album sequence --project {project} --json` -> exit 7: without an album there is nothing to sequence

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album": {
      "description": "album revision token, default the head",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "continuity": {
      "description": "MG-1880: also report each join measure of the album order and its percentile among the same control orders (descriptive, not quality)",
      "type": "boolean"
    },
    "order_profile": {
      "description": "order profile of the frozen catalogue (classic-v1, rise-v1, arch-v1), the advisory low-energy-v1 (MG-1423: keeps the lowest-energy songs out of the opening positions) or none (default: none)",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "profile_file": {
      "description": "user order profile file, mg.album.order_profile/1 (seam bands per adjacent pair; not with order_profile)",
      "maxLength": 4096,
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
    "album": {
      "type": "object"
    },
    "continuity": {
      "description": "MG-1880, only with --continuity: mg.album.continuity/1 (method, orders, seed, order, metrics [{metric, value, joins, percentile, controls}], not_measured, statement)",
      "type": "object"
    },
    "low_energy": {
      "description": "MG-1423, only with --order-profile low-energy-v1 and two or more measured tracks: profile, low_set [{id, energy}], opener_zone, positions [{id, position}], breaks, keeps_away, statement",
      "type": "object"
    },
    "note": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "sequenced",
        "nothing_to_order"
      ],
      "type": "string"
    },
    "sequence": {
      "description": "mg.album.sequence/1; percentiles are numbers or null (fewer than two orders)",
      "properties": {
        "chosen": {
          "type": "object"
        },
        "current": {
          "type": "object"
        },
        "curves": {
          "items": {
            "type": "object"
          },
          "type": "array"
        },
        "distribution": {
          "type": "object"
        },
        "method": {
          "enum": [
            "exhaustive",
            "sampled",
            "none"
          ],
          "type": "string"
        },
        "not_measured": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "orders": {
          "minimum": 0,
          "type": "integer"
        },
        "plan_reason": {
          "type": "string"
        },
        "plan_source": {
          "enum": [
            "album",
            "default",
            "file"
          ],
          "type": "string"
        },
        "profile": {
          "type": "string"
        },
        "schema": {
          "enum": [
            "mg.album.sequence/1"
          ],
          "type": "string"
        },
        "seed": {
          "minimum": 0,
          "type": "integer"
        },
        "statement": {
          "type": "string"
        }
      },
      "required": [
        "schema",
        "method",
        "orders",
        "profile",
        "plan_source",
        "chosen",
        "current",
        "distribution",
        "curves",
        "not_measured",
        "statement"
      ],
      "type": "object"
    }
  },
  "required": [
    "outcome",
    "album",
    "sequence",
    "note"
  ],
  "type": "object"
}
```

## studio album boundaries

section boundaries of one album track with their transition measures and novelty, proposed boundaries at novelty peaks, and the bars played around a selected one (advisory, read-only)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `reported`, `selected`

Examples:

- `studio album boundaries --project {project} --track one --json` -> exit 7: without an album there is no track to read

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album": {
      "description": "album revision token, default the head",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "around": {
      "description": "bars played before the boundary (and one fewer after), 1 to 8, default 2",
      "maxLength": 1,
      "minLength": 1,
      "pattern": "^[1-8]$",
      "type": "string"
    },
    "out": {
      "description": "existing folder outside the project for the selection's excerpt (boundary-<k>-bar-<b>.mid); needs select",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "select": {
      "description": "boundary number in the report's list (declared and proposed, bar order, from 1)",
      "maxLength": 4,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "track": {
      "description": "album track id whose song is read",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "track"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "album": {
      "type": "object"
    },
    "excerpt": {
      "description": "only with select and out: file and sha256 of the written MIDI file",
      "type": "object"
    },
    "note": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "reported",
        "selected"
      ],
      "type": "string"
    },
    "report": {
      "description": "mg.boundary_report/1: boundaries (index, kind declared|proposed, bar, novelty or null; declared: section_before, section_after, measures, unknown, cadence; proposed: nearest_declared), curve, threshold, min_distance, bars, analysed_bars, statement",
      "type": "object"
    },
    "selection": {
      "description": "only with select: index, bar, around, first_bar, last_bar, start_tick, end_tick, start_seconds, end_seconds, clamped",
      "type": "object"
    },
    "track": {
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "album",
    "track",
    "report",
    "note"
  ],
  "type": "object"
}
```

## studio album seam-window

join measures at the section boundaries of one album track with onsets near a boundary read at it (onset window in ticks, default the humaniser's maximum shift; advisory, read-only)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `read`

Examples:

- `studio album seam-window --project {project} --track one --json` -> exit 7: without an album there is no track to read

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album": {
      "description": "album revision token, default the head",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "onset_window": {
      "description": "ticks around a section boundary within which an onset is read at the boundary, 0 to 480, default 20 (the humaniser's maximum onset shift); 0 is the plain reading",
      "maxLength": 4,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "track": {
      "description": "album track id whose song is read",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "track"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "album": {
      "type": "object"
    },
    "note": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "read"
      ],
      "type": "string"
    },
    "reading": {
      "description": "mg.seam_onset_window/1: window, moved, boundaries [{index, bar, tick, section_before, section_after, moved, values, unknown, cadence}], statement",
      "type": "object"
    },
    "track": {
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "album",
    "track",
    "reading",
    "note"
  ],
  "type": "object"
}
```

## studio album bible-check

the album plan and its songs checked against the album bible: keys, motifs, registers and names (read-only, nothing repaired)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `passed`, `findings`

Examples:

- `studio album bible-check --project {project} --json` -> exit 7: without an album there is nothing to check

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album": {
      "description": "album revision token, default the head",
      "maxLength": 128,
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
    "album": {
      "type": "object"
    },
    "guard": {
      "description": "mg.album.bible_guard/1, read-only form: outcome, repair_turns 0, findings [{check key|motif|register|name, track, item, message}], statement",
      "type": "object"
    },
    "note": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "passed",
        "findings"
      ],
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "album",
    "guard",
    "note"
  ],
  "type": "object"
}
```

## studio album cue-sheet

the album's cue sheet: every song in album order with start time, length (latest note end) and the gap after it, as album.cues.json and album.cues.csv plus a manifest (--out DIR [--gap S | --gaps LIST])

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 6 (export) 7 (refused)
- Outcomes (`result.outcome`): `exported`

Examples:

- `studio album cue-sheet --project {project} --out {outdir} --json` -> exit 7: without an album there is no cue sheet

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album": {
      "description": "album revision token, default the head",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "gap": {
      "description": "seconds of silence after every song but the last, 0 to 600 (default 2)",
      "maxLength": 12,
      "minLength": 1,
      "type": "string"
    },
    "gaps": {
      "description": "one gap per transition, comma-separated seconds (not with gap)",
      "maxLength": 300,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "existing output folder outside the project",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "type": "boolean"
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
    "album": {
      "type": "object"
    },
    "cue_sheet": {
      "description": "mg.album.cue_sheet/1: rows (position, id, title, song_revision, start, start_seconds, length_seconds, gap_seconds), gap_rule, total",
      "type": "object"
    },
    "engine_version": {
      "type": "string"
    },
    "files": {
      "items": {
        "properties": {
          "bytes": {
            "type": "integer"
          },
          "name": {
            "type": "string"
          },
          "sha256": {
            "type": "string"
          }
        },
        "required": [
          "name",
          "bytes",
          "sha256"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "manifest": {
      "properties": {
        "bytes": {
          "type": "integer"
        },
        "name": {
          "type": "string"
        },
        "sha256": {
          "type": "string"
        }
      },
      "required": [
        "name",
        "bytes",
        "sha256"
      ],
      "type": "object"
    },
    "outcome": {
      "enum": [
        "exported"
      ],
      "type": "string"
    },
    "written": {
      "type": "boolean"
    }
  },
  "required": [
    "outcome",
    "album",
    "cue_sheet",
    "files",
    "manifest",
    "engine_version",
    "written"
  ],
  "type": "object"
}
```

## studio album transition

preview the transition from song N to song N+1: its last seconds, the gap and the next song's first seconds as one MIDI file (--wav: also the built-in sounds) plus a report and a manifest (--from N --out DIR [--tail S] [--head S] [--gap S])

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 6 (export) 7 (refused)
- Outcomes (`result.outcome`): `exported`

Examples:

- `studio album transition --project {project} --from 1 --out {outdir} --json` -> exit 7: without an album there is no transition

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album": {
      "description": "album revision token, default the head",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "from": {
      "description": "album position of the first song (1 to tracks - 1)",
      "maxLength": 3,
      "minLength": 1,
      "pattern": "^[0-9]+$",
      "type": "string"
    },
    "gap": {
      "description": "seconds of silence between them, 0 to 600 (default 2)",
      "maxLength": 12,
      "minLength": 1,
      "type": "string"
    },
    "head": {
      "description": "seconds taken from the start of song N+1, above 0 and at most 600 (default 15)",
      "maxLength": 12,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "existing output folder outside the project",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "type": "boolean"
    },
    "tail": {
      "description": "seconds taken from the end of song N, above 0 and at most 600 (default 15)",
      "maxLength": 12,
      "minLength": 1,
      "type": "string"
    },
    "wav": {
      "description": "also render the preview with the built-in sounds as a WAV file",
      "type": "boolean"
    }
  },
  "required": [
    "from",
    "out"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "album": {
      "type": "object"
    },
    "engine_version": {
      "type": "string"
    },
    "files": {
      "items": {
        "properties": {
          "bytes": {
            "type": "integer"
          },
          "name": {
            "type": "string"
          },
          "sha256": {
            "type": "string"
          }
        },
        "required": [
          "name",
          "bytes",
          "sha256"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "manifest": {
      "properties": {
        "bytes": {
          "type": "integer"
        },
        "name": {
          "type": "string"
        },
        "sha256": {
          "type": "string"
        }
      },
      "required": [
        "name",
        "bytes",
        "sha256"
      ],
      "type": "object"
    },
    "outcome": {
      "enum": [
        "exported"
      ],
      "type": "string"
    },
    "transition": {
      "description": "mg.album.transition/1: from and to (position, id, title, song_revision, window_seconds, start_bpm, notes), gap_seconds, second_part_starts_at, channels",
      "type": "object"
    },
    "written": {
      "type": "boolean"
    }
  },
  "required": [
    "outcome",
    "album",
    "transition",
    "files",
    "manifest",
    "engine_version",
    "written"
  ],
  "type": "object"
}
```

## studio album findings

located album findings (palette, reprise, near-duplicate), each naming its track and seam; advisory, changes nothing

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `listed`

Examples:

- `studio album findings --project {project} --json` -> exit 7: without an album there is nothing to list

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album": {
      "description": "album revision token, default the head",
      "maxLength": 128,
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
    "album": {
      "type": "object"
    },
    "findings": {
      "description": "mg.album.findings/1",
      "properties": {
        "counts": {
          "type": "object"
        },
        "findings": {
          "items": {
            "description": "each finding also carries seam: {from, to, join} or null (seam_note)",
            "properties": {
              "kind": {
                "enum": [
                  "palette",
                  "reprise",
                  "near_duplicate"
                ],
                "type": "string"
              },
              "position": {
                "minimum": 1,
                "type": "integer"
              },
              "statement": {
                "type": "string"
              },
              "track": {
                "type": "string"
              }
            },
            "required": [
              "kind",
              "track",
              "position",
              "statement"
            ],
            "type": "object"
          },
          "type": "array"
        },
        "motifs": {
          "items": {
            "type": "object"
          },
          "type": "array"
        },
        "not_measured": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "schema": {
          "enum": [
            "mg.album.findings/1"
          ],
          "type": "string"
        }
      },
      "required": [
        "schema",
        "findings",
        "counts",
        "not_measured",
        "motifs"
      ],
      "type": "object"
    },
    "note": {
      "type": "string"
    },
    "order": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "outcome": {
      "enum": [
        "listed"
      ],
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "album",
    "order",
    "findings",
    "note"
  ],
  "type": "object"
}
```

## studio auto run

autonomous loop run on a new draft branch auto/run-N (offline or mock only; verdict in result.outcome)

- Side effect: write
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused) 9 (budget)
- Outcomes (`result.outcome`): `satisfied`, `patience`, `max_iterations`, `budget_requests`, `budget_seconds`, `budget_cost`, `budget_evaluations`, `cancelled`, `plan_faults_only`, `plan_refused`, `plan_malformed`, `no_candidate`, `not_admitted`, `repeat_fail`, `fixed_point`, `revision_cap`, `fixed_point+budget_evaluations`, `fixed_point+satisfied`, `revision_cap+budget_evaluations`, `revision_cap+satisfied`, `patience+budget_evaluations`, `patience+satisfied`, `fixed_point+budget_seconds`, `fixed_point+cancelled`, `revision_cap+budget_seconds`, `revision_cap+cancelled`, `patience+budget_seconds`, `patience+cancelled`

Examples:

- `studio auto run --project {project} --provider offline --plan {song} --arm loop --seed 1 --json` -> exit 0: run the check-repair-select loop on the frozen plan offline
- `studio auto run --project {project} --provider claude --plan {song} --json` -> exit 7: any provider but offline and mock is refused before anything is written

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "arm": {
      "enum": [
        "loop",
        "best-of-n",
        "single",
        "resample",
        "greedy"
      ],
      "type": "string"
    },
    "brief": {
      "description": "brief targets file; default the plan's own declarations",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "budget": {
      "description": "inline JSON {evaluations, requests, seconds, cost_micros}; cost_micros must be 0",
      "maxLength": 4096,
      "minLength": 2,
      "type": "string"
    },
    "continue_run": {
      "description": "run again on the session of run N (refused after the person's stop)",
      "type": "integer"
    },
    "guard_pad_bass": {
      "description": "MG-1544: repair a stuck pad or bass line of the song; stored with it (default true for a new run, --guard-pad-bass false turns it off; a continued run keeps the setting of its song)",
      "type": "boolean"
    },
    "key_recheck": {
      "description": "MG-4237: scale-share-v2 or estimate-v1 (the default when absent; any other value is exit 2 studio.usage.key_recheck). scale-share-v2 keeps a repair, with a warning and a key_check in its re-check step, when only the key estimate left the asked key: the declared key is unchanged (or the asked key) and the share of note time inside the asked scale did not fall. estimate-v1 is the old rule (any flipped estimate breaks brief.key)",
      "type": "string"
    },
    "mock_script": {
      "description": "mg.auto.mock_script/1 file (provider mock)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "n": {
      "description": "best-of-n size 1..64 (default 8)",
      "type": "integer"
    },
    "novelty_guard": {
      "description": "MG-1256: on or off (else exit 2 studio.usage.novelty_guard); on breaks ties between equally satisfying candidates by development.novelty_ratio; when given the result adds novelty_guard, archive and selection_decided_by_novelty",
      "type": "string"
    },
    "plan": {
      "description": "frozen MGL plan file (exactly one of plan and mock_script)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "provider": {
      "description": "offline or mock; any other name is refused (exit 7)",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "stop": {
      "description": "inline JSON {patience, margin, max_iterations, repeat_fail (MG-1958: 2..64, off unless set), fixed_point, revision_cap (1..max_iterations), fresh_samples (MG-2715: off unless set; fresh samples spend the rest of the --budget evaluations)}",
      "maxLength": 4096,
      "minLength": 2,
      "type": "string"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "final_revision (string, null when nothing was realised) and state_check (object, null when the run did not complete) are always present besides the typed fields",
  "properties": {
    "archive": {
      "description": "MG-1256 rows: revision, satisfied, hard_total, chebyshev, novelty (development.novelty_ratio, null when unknown), novelty_decided",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "arm": {
      "type": "string"
    },
    "branch": {
      "type": "string"
    },
    "candidates": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "cost_micros": {
      "maximum": 0,
      "minimum": 0,
      "type": "integer"
    },
    "counts": {
      "description": "MG-1958: brief (SHA-256 of the brief, plan or mock-script file), refused, limit_stop, repeat_fail_stop, repeat_fail (null when off)",
      "type": "object"
    },
    "engine_swaps": {
      "description": "when another engine wrote a part of the final song, or a part is silent: track, section, asked, played, silent, code, reason, message",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "evaluations": {
      "minimum": 0,
      "type": "integer"
    },
    "iterations": {
      "minimum": 0,
      "type": "integer"
    },
    "log_run": {
      "minimum": 0,
      "type": "integer"
    },
    "main_unchanged": {
      "type": "boolean"
    },
    "novelty_guard": {
      "enum": [
        "off",
        "on"
      ],
      "type": "string"
    },
    "outcome": {
      "type": "string"
    },
    "provider": {
      "enum": [
        "offline",
        "mock"
      ],
      "type": "string"
    },
    "provider_requests": {
      "minimum": 0,
      "type": "integer"
    },
    "run": {
      "minimum": 1,
      "type": "integer"
    },
    "selection_decided_by_novelty": {
      "type": "boolean"
    },
    "stopped_by_person": {
      "type": "boolean"
    }
  },
  "required": [
    "run",
    "arm",
    "provider",
    "outcome",
    "branch",
    "iterations",
    "evaluations",
    "provider_requests",
    "cost_micros",
    "log_run"
  ],
  "type": "object"
}
```

## studio auto album

autonomous album run on draft branches auto-album/run-N (offline or mock only; verdict in result.outcome)

- Side effect: write
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused) 9 (budget)
- Outcomes (`result.outcome`): `satisfied`, `tracks_missing`, `patience`, `max_album_passes`, `budget_requests`, `budget_seconds`, `budget_cost`, `budget_evaluations`, `cancelled`, `no_tracks`

Examples:

- `studio auto album --project {project} --album-brief {song} --provider offline --seed 1 --json` -> exit 4: the album brief must be an mg.auto.album_brief/1 JSON file (a song file is refused before anything is written)
- `studio auto album --project {project} --provider offline --json` -> exit 2: without --album-brief the command is refused
- `studio auto album --project {project} --album-brief {song} --provider offline --seed 1 --guard off --json` -> exit 4: --guard off skips the MG-746 duplicate guard in the album loop (the brief is still checked first)
- `studio auto album --project {project} --album-brief {song} --provider offline --guard maybe --json` -> exit 2: --guard takes on or off only
- `studio auto album --project {project} --album-brief {song} --arm shared-bible --guard on --json` -> exit 2: the two bible arms take no option of the album loop

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album_brief": {
      "description": "mg.auto.album_brief/1 file: the mg.album/1 album with tracks, one MGL plan per track, locked tracks",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "album_patience": {
      "description": "passes without album improvement before stopping, 1..10 (default 1)",
      "type": "integer"
    },
    "arm": {
      "description": "MG-1235 experiment arm: loop (default) runs the album loop; shared-bible and independent realise each song of the brief alone, with or without the album bible, write nothing and take no loop option",
      "enum": [
        "loop",
        "shared-bible",
        "independent"
      ],
      "type": "string"
    },
    "budget": {
      "description": "inline JSON {evaluations, requests, seconds, cost_micros} for the whole album; cost_micros must be 0",
      "maxLength": 4096,
      "minLength": 2,
      "type": "string"
    },
    "guard": {
      "description": "the MG-746 near-duplicate guard in the album loop: on checks and repairs duplicates, off skips it; absent = on (recorded only when given)",
      "enum": [
        "off",
        "on"
      ],
      "type": "string"
    },
    "guard_pad_bass": {
      "description": "MG-1544: repair a stuck pad or bass line of each track; stored with it (default true, --guard-pad-bass false turns it off)",
      "type": "boolean"
    },
    "key_recheck": {
      "description": "MG-4237: scale-share-v2 or estimate-v1 (the default when absent; any other value is exit 2 studio.usage.key_recheck): the key rule of every track loop re-check, as studio auto run --key-recheck",
      "type": "string"
    },
    "passes": {
      "description": "album repair passes 1..10 (default 3)",
      "type": "integer"
    },
    "provider": {
      "description": "offline or mock; any other name is refused (exit 7)",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "scripts": {
      "description": "mg.auto.album_scripts/1 file: mock scripts per track for repairs (provider mock)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "stop": {
      "description": "inline JSON {patience, margin, max_iterations} of each track loop",
      "maxLength": 4096,
      "minLength": 2,
      "type": "string"
    }
  },
  "required": [
    "album_brief"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "the album loop returns outcome, passes, track_runs, track_branches, budget_split, checks, held, repairs, branch, final_revision, run, log_run, evaluations, provider_requests and cost_micros; --arm shared-bible or independent returns arm, bible_id (text, or null) and songs",
  "properties": {
    "album": {
      "description": "MG-1111: the album revision the run stored (the brief's album, each track naming its track branch); album commands read it as the head",
      "properties": {
        "notes": {
          "description": "MG-4154: one line per track whose song values the album cannot hold (not stored; lists read them from the song); only when there is one",
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "number": {
          "minimum": 1,
          "type": "integer"
        },
        "revision": {
          "type": "string"
        }
      },
      "required": [
        "revision",
        "number"
      ],
      "type": "object"
    },
    "arm": {
      "description": "MG-1235: only with --arm shared-bible or independent, with bible_id and songs instead of the loop's fields",
      "enum": [
        "shared_bible",
        "no_bible"
      ],
      "type": "string"
    },
    "branch": {
      "type": "string"
    },
    "budget_split": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "checks": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "cost_micros": {
      "maximum": 0,
      "minimum": 0,
      "type": "integer"
    },
    "evaluations": {
      "minimum": 0,
      "type": "integer"
    },
    "final_revision": {
      "type": "string"
    },
    "guard": {
      "enum": [
        "off",
        "on"
      ],
      "type": "string"
    },
    "held": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "log_run": {
      "description": "decision-log index inside the album session, not a run number",
      "minimum": 0,
      "type": "integer"
    },
    "main_unchanged": {
      "type": "boolean"
    },
    "missing_tracks": {
      "description": "when a track got no song: track, title and code (why); track_branches has an empty text there, and the saved album has the track without a song",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "outcome": {
      "type": "string"
    },
    "passes": {
      "minimum": 0,
      "type": "integer"
    },
    "provider": {
      "type": "string"
    },
    "provider_requests": {
      "minimum": 0,
      "type": "integer"
    },
    "repairs": {
      "description": "per repair: pass, track, code and name of the fault, accepted, reason, branch, score_before (satisfied album checks, faults left); when a new song was tried also score_after, score_difference (after minus before) and kept (before or after)",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "run": {
      "description": "MG-1137: album run number, the N of auto-album/run-N (`auto log --album-run N`)",
      "minimum": 1,
      "type": "integer"
    },
    "schema": {
      "enum": [
        "mg.auto.album_run/1",
        "mg.album_bible_arm/1"
      ],
      "type": "string"
    },
    "songs": {
      "description": "per song: track, bible_id, request_hash, song_sha256, applied (key, tempo), key, tempos",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "track_branches": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "track_runs": {
      "items": {
        "type": "integer"
      },
      "type": "array"
    },
    "track_warnings": {
      "description": "when the compiler warned about a song: track, warnings, and engine_swaps when another engine wrote a part or it is silent",
      "items": {
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "schema"
  ],
  "type": "object"
}
```

## studio auto status

outcome, counters, branch and state check of autonomous run N

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `satisfied`, `patience`, `max_iterations`, `budget_requests`, `budget_seconds`, `budget_cost`, `budget_evaluations`, `cancelled`, `plan_faults_only`, `plan_refused`, `plan_malformed`, `no_candidate`, `not_admitted`, `repeat_fail`, `fixed_point`, `revision_cap`, `fixed_point+budget_evaluations`, `fixed_point+satisfied`, `revision_cap+budget_evaluations`, `revision_cap+satisfied`, `patience+budget_evaluations`, `patience+satisfied`, `fixed_point+budget_seconds`, `fixed_point+cancelled`, `revision_cap+budget_seconds`, `revision_cap+cancelled`, `patience+budget_seconds`, `patience+cancelled`

Examples:

- `studio auto status --project {project} --run 1 --json` -> exit 5: an unknown run number is refused

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "run": {
      "description": "run number (branch auto/run-N)",
      "type": "integer"
    }
  },
  "required": [
    "run"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "final_revision (string, null when nothing was realised) and state_check (object, null when the run did not complete) are always present besides the typed fields",
  "properties": {
    "archive": {
      "description": "MG-1256 rows: revision, satisfied, hard_total, chebyshev, novelty (development.novelty_ratio, null when unknown), novelty_decided",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "arm": {
      "type": "string"
    },
    "branch": {
      "type": "string"
    },
    "candidates": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "cost_micros": {
      "maximum": 0,
      "minimum": 0,
      "type": "integer"
    },
    "counts": {
      "description": "MG-1958: brief (SHA-256 of the brief, plan or mock-script file), refused, limit_stop, repeat_fail_stop, repeat_fail (null when off)",
      "type": "object"
    },
    "engine_swaps": {
      "description": "when another engine wrote a part of the final song, or a part is silent: track, section, asked, played, silent, code, reason, message",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "evaluations": {
      "minimum": 0,
      "type": "integer"
    },
    "iterations": {
      "minimum": 0,
      "type": "integer"
    },
    "log_run": {
      "minimum": 0,
      "type": "integer"
    },
    "main_unchanged": {
      "type": "boolean"
    },
    "novelty_guard": {
      "enum": [
        "off",
        "on"
      ],
      "type": "string"
    },
    "outcome": {
      "type": "string"
    },
    "provider": {
      "enum": [
        "offline",
        "mock"
      ],
      "type": "string"
    },
    "provider_requests": {
      "minimum": 0,
      "type": "integer"
    },
    "run": {
      "minimum": 1,
      "type": "integer"
    },
    "selection_decided_by_novelty": {
      "type": "boolean"
    },
    "stopped_by_person": {
      "type": "boolean"
    }
  },
  "required": [
    "run",
    "arm",
    "provider",
    "outcome",
    "branch",
    "iterations",
    "evaluations",
    "provider_requests",
    "cost_micros",
    "log_run"
  ],
  "type": "object"
}
```

## studio auto log

decision records of autonomous run N (--album-run N: album run N) with the hash-chain check (--trace: the E29 trace, anytime AUC and stop rule)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio auto log --project {project} --run 1 --json` -> exit 5: an unknown run number is refused
- `studio auto log --project {project} --run 1 --trace --json` -> exit 5: the trace of an unknown run number is refused
- `studio auto log --project {project} --album-run 1 --json` -> exit 5: an unknown album run number is refused (album runs are on auto-album/run-N)
- `studio auto log --project {project} --run 1 --album-run 1 --json` -> exit 2: --run and --album-run together are refused

Parameter schema:

```json
{
  "additionalProperties": false,
  "description": "give exactly one of run and album_run (else exit 2 studio.usage.run)",
  "properties": {
    "album_run": {
      "description": "MG-1137: album run number (branch auto-album/run-N, the run of `auto album`); not with run or the trace options",
      "type": "integer"
    },
    "census_runs": {
      "description": "comma-separated other runs of the same brief for the seed-sensitivity census; needs --trace",
      "maxLength": 512,
      "minLength": 1,
      "type": "string"
    },
    "run": {
      "description": "run number (branch auto/run-N)",
      "type": "integer"
    },
    "trace": {
      "description": "add the E29 trace (mg.auto_trace/1) of the run",
      "type": "boolean"
    },
    "trace_budget": {
      "description": "evaluations of the best-so-far trace (default 12); needs --trace",
      "maximum": 64,
      "minimum": 1,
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
    "album_run": {
      "description": "MG-1137: true when --album-run selected the run (absent for song runs)",
      "type": "boolean"
    },
    "census": {
      "description": "with --census-runs: runs with their by_construction or contrast label against this run, distinct_shares, seed_sensitive",
      "type": "object"
    },
    "chain": {
      "description": "first_bad (always present): the first bad position, null when intact",
      "properties": {
        "checked": {
          "type": "integer"
        },
        "intact": {
          "type": "boolean"
        }
      },
      "required": [
        "intact",
        "checked"
      ],
      "type": "object"
    },
    "records": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "run": {
      "type": "integer"
    },
    "trace": {
      "description": "with --trace (mg.auto_trace/1): evaluations, best-so-far trace with share and stop_rule_fired, anytime_auc, first_full, stop_at, by_construction",
      "type": "object"
    }
  },
  "required": [
    "run",
    "records",
    "chain"
  ],
  "type": "object"
}
```

## studio auto curve

anytime-quality points of autonomous run N

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio auto curve --project {project} --run 1 --json` -> exit 5: an unknown run number is refused

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "run": {
      "description": "run number (branch auto/run-N)",
      "type": "integer"
    }
  },
  "required": [
    "run"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "points": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "run": {
      "type": "integer"
    }
  },
  "required": [
    "run",
    "points"
  ],
  "type": "object"
}
```

## studio auto faults

fault counts per taxonomy code (mg-763) of autonomous run N

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio auto faults --project {project} --run 1 --json` -> exit 5: an unknown run number is refused

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "run": {
      "description": "run number (branch auto/run-N)",
      "type": "integer"
    }
  },
  "required": [
    "run"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "counts": {
      "type": "object"
    },
    "run": {
      "type": "integer"
    },
    "taxonomy_version": {
      "type": "string"
    },
    "total": {
      "minimum": 0,
      "type": "integer"
    }
  },
  "required": [
    "run",
    "taxonomy_version",
    "counts",
    "total"
  ],
  "type": "object"
}
```

## studio auto album-status

MG-1596: anytime curve, decision log and fault counts of autonomous album run N (the studio album loop panel's view)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio auto album-status --project {project} --album-run 1 --json` -> exit 5: an unknown album run number is refused

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "album_run": {
      "description": "album run number (branch auto-album/run-N)",
      "type": "integer"
    }
  },
  "required": [
    "album_run"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "album_id": {
      "description": "MG-3038: the id of the workspace's album, when it has one",
      "type": "string"
    },
    "curve": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "decisions": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "faults": {
      "type": "object"
    },
    "missing_tracks": {
      "description": "when a track got no song: track, title and code (why), as the run said it",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "outcome": {
      "type": "string"
    },
    "run": {
      "type": "integer"
    },
    "track_warnings": {
      "description": "when the compiler warned about a song: track, warnings, and engine_swaps when another engine wrote a part or it is silent, as the run said it",
      "items": {
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "run",
    "curve",
    "decisions",
    "faults",
    "outcome"
  ],
  "type": "object"
}
```

## studio auto revise

MG-2720: the MG-682 bounded revision loop (located repair or resample, matched rounds) against one located constraint on a new draft branch auto/revise-N (offline only; never promotes)

- Side effect: write
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio auto revise --project {project} --plan {song} --constraint {song} --arm located-repair --json` -> exit 4: the constraint must be a located constraint JSON file (a song file is refused before anything is written)
- `studio auto revise --project {project} --plan {song} --arm best --json` -> exit 2: --arm takes located-repair or resample only

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "arm": {
      "description": "MG-682 arm: located repair re-realises the located track in the located bars, resample the whole plan",
      "enum": [
        "located-repair",
        "resample"
      ],
      "type": "string"
    },
    "brief": {
      "description": "brief targets file; every round is re-checked against it and a round that breaks it is refused",
      "type": "string"
    },
    "constraint": {
      "description": "located constraint JSON file: track, from_bar, to_bar, kind (max_pitch, min_pitch, note_count), bound or lo and hi",
      "type": "string"
    },
    "key_recheck": {
      "description": "MG-4237: scale-share-v2 or estimate-v1 (the default when absent; any other value is exit 2 studio.usage.key_recheck): the key rule of the brief re-check of each round; scale-share-v2 adds key_check and warnings to a round whose estimate left the asked key",
      "type": "string"
    },
    "plan": {
      "description": "MGL plan file",
      "type": "string"
    },
    "rounds": {
      "description": "evaluation rounds, the matched budget (default 4)",
      "maximum": 8,
      "minimum": 1,
      "type": "integer"
    },
    "seed_base": {
      "description": "round r uses seed_base + r (default 1000; the initial realisation uses seed 1)",
      "minimum": 0,
      "type": "integer"
    }
  },
  "required": [
    "arm",
    "plan",
    "constraint"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "arm": {
      "enum": [
        "located_repair",
        "resample"
      ],
      "type": "string"
    },
    "branch": {
      "type": "string"
    },
    "budget": {
      "type": "integer"
    },
    "cost_micros": {
      "enum": [
        0
      ],
      "type": "integer"
    },
    "evaluations": {
      "type": "integer"
    },
    "final_distance": {
      "type": "integer"
    },
    "improved": {
      "type": "boolean"
    },
    "initial_distance": {
      "type": "integer"
    },
    "record": {
      "description": "the midigenesis.r6.revision_arm.v1 record (rounds, seeds, distances, refusals, span hashes, curve)",
      "type": "object"
    },
    "record_sha256": {
      "description": "sha256 of the record JSON, also named in the version's reason",
      "type": "string"
    },
    "revision": {
      "description": "the one version on the branch: the best accepted song, or the start when no round was accepted",
      "type": "string"
    },
    "run": {
      "description": "the N of the draft branch auto/revise-N",
      "minimum": 1,
      "type": "integer"
    },
    "satisfied": {
      "type": "boolean"
    },
    "start_revision": {
      "description": "MG-4158: the version of main the run started from and the draft branch starts at",
      "type": "string"
    }
  },
  "required": [
    "run",
    "arm",
    "branch",
    "revision",
    "budget",
    "evaluations",
    "initial_distance",
    "final_distance",
    "satisfied",
    "improved",
    "cost_micros",
    "record",
    "record_sha256",
    "start_revision"
  ],
  "type": "object"
}
```

## studio auto stop

record the person's stop on autonomous run N (later runs on it are refused)

- Side effect: write
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `stopped`

Examples:

- `studio auto stop --project {project} --run 1 --json` -> exit 5: an unknown run number is refused

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "run": {
      "description": "run number (branch auto/run-N)",
      "type": "integer"
    }
  },
  "required": [
    "run"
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
        "stopped"
      ],
      "type": "string"
    },
    "run": {
      "type": "integer"
    },
    "stopped": {
      "type": "boolean"
    }
  },
  "required": [
    "run",
    "stopped",
    "outcome"
  ],
  "type": "object"
}
```

## studio analyze form-score

notes-only segmentation of a realised SMF and the brief-level form score (--input SONG.mid [--target AABA])

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio analyze form-score --input {song} --target - --json` -> exit 2: a song that is not a Standard MIDI File is refused (studio.usage.input_format)

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "unused: the command reads only --input",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "target": {
      "description": "section order of the brief: one token per character (AABA), comma-separated tokens (verse,chorus,verse), or - for none",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "target (canonical integer order), count_ok, order_ok (booleans) and score ((count_ok + order_ok) / 2: 0, 0.5 or 1) are always present besides the typed fields, each null without --target",
  "properties": {
    "bars": {
      "minimum": 0,
      "type": "integer"
    },
    "boundaries": {
      "description": "segment start bars, 0 first (e02 starts)",
      "items": {
        "type": "integer"
      },
      "type": "array"
    },
    "input": {
      "description": "file (last path component) and sha256",
      "type": "object"
    },
    "labels": {
      "description": "recurrence label per segment (e02 labels)",
      "items": {
        "type": "integer"
      },
      "type": "array"
    },
    "labels_text": {
      "type": "string"
    },
    "parameters": {
      "type": "object"
    },
    "schema": {
      "enum": [
        "mg.form_score/1"
      ],
      "type": "string"
    }
  },
  "required": [
    "schema",
    "bars",
    "boundaries",
    "labels",
    "labels_text",
    "parameters",
    "input"
  ],
  "type": "object"
}
```

## studio analyze form-review

the MG-214 form review of a branch head: sections with first bar and bars, roles, scheme, climax and findings (offline, read only)

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio analyze form-review --input {song} --json` -> exit 0: the form review of the head of main: sections with first bar and bars, roles, scheme, climax and findings

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is reviewed (default main)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "open_end": {
      "description": "MG-2376: also propose an open end for this section: its last bar plays V (a half cadence) instead of closing on the tonic; nothing is stored",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [],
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
    "open_end": {
      "description": "MG-2376, only with --open-end: section, strategy (half_cadence), confirmed (the changed plan was realised: the section no longer ends on the tonic and nothing outside it changed), rationale and plan_mgl, the changed plan as MGL text; not stored",
      "type": "object"
    },
    "review": {
      "description": "the MG-214 form review unchanged: sections (label, 1-based bar, bars, energy, density, similarities, role, reference, letter, exact_return), scheme, climax, constraints, findings, metrics, summary, commentary, provenance, error",
      "type": "object"
    },
    "revision": {
      "description": "the reviewed version",
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.form_review/1"
      ],
      "type": "string"
    },
    "text": {
      "description": "reading aid: one line per section, the scheme, the climax and one line per finding",
      "type": "string"
    }
  },
  "required": [
    "schema",
    "branch",
    "revision",
    "review",
    "text"
  ],
  "type": "object"
}
```

## studio lab attributes

experimental research command: brief attribute verdicts (stated, realised, met), key_met, tempo and metre pass of a realised song (--brief F --score SONG --mode e56|e57|e63)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio lab attributes --score {song} --json` -> exit 2: without --brief and --mode the command is refused

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is judged (--project)",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "brief": {
      "description": "R6-220 attribute sidecar (prompts list) or row, or a midigenesis.r6.brief_targets.v1 document",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "mode": {
      "description": "verdict rule of the entry: e56, e57 or e63 (checked by the command)",
      "maxLength": 16,
      "minLength": 1,
      "type": "string"
    },
    "plan": {
      "description": "the song's MGL plan; required by e56, default the neutral plan",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "prompt_id": {
      "description": "the sidecar prompt to judge (needed when it holds several)",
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
  "description": "key_met (corpus.key_met of the notes-only realised key), tempo_pass, metre_pass (booleans), share (met share of the stated attributes: e57 share, e63 score) and prompt_id (string) are always present besides the typed fields, each null when it does not apply; declared_key_met (boolean or null) comes with declared",
  "properties": {
    "all_met": {
      "description": "every stated attribute met (e56 passes)",
      "type": "boolean"
    },
    "attributes": {
      "items": {
        "description": "name, stated, realised and met per stated attribute",
        "type": "object"
      },
      "type": "array"
    },
    "declared": {
      "description": "e56 only: verdicts with the declared key",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "inputs": {
      "description": "brief and plan {file, sha256} (plan neutral when not given), score file name",
      "type": "object"
    },
    "realised": {
      "description": "notes-only key, score tempo and metre",
      "type": "object"
    },
    "rule": {
      "enum": [
        "e56",
        "e57",
        "e63"
      ],
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.lab_attributes/1"
      ],
      "type": "string"
    }
  },
  "required": [
    "schema",
    "rule",
    "attributes",
    "all_met",
    "realised",
    "inputs"
  ],
  "type": "object"
}
```

## studio lab seam-table

experimental research command: E17 per-boundary rows and realisation checks of an MGL plan per seed (--input PLAN.mgl --seeds S --mode default|boundary-aware)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio lab seam-table --input {song} --seeds 1 --mode default --json` -> exit 0: the seam rows and realisation checks of an MGL plan at seed 1

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "unused: the command realises --input",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "mode": {
      "description": "engine mode of the realisation",
      "enum": [
        "default",
        "boundary-aware"
      ],
      "type": "string"
    },
    "seeds": {
      "description": "comma-separated seeds to realise (1 to 64)",
      "maxLength": 1400,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "seeds",
    "mode"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "mg766_check": {
      "description": "C14: no transition-off mode and no transition_counts, so mg766_differs is null",
      "type": "object"
    },
    "mode": {
      "enum": [
        "default",
        "boundary-aware"
      ],
      "type": "string"
    },
    "plan": {
      "description": "file (last path component) and sha256",
      "type": "object"
    },
    "records": {
      "description": "one E17 record per seed: realisation checks, per-boundary rows (with bar, and cadence: its type or undefined), metrics, summary",
      "items": {
        "description": "seed, realisation, smf_sha256, assert_ok, smf_notes_match, identity_same, identity_check, boundaries, transition_counts, mg766_differs (null), mg766_reason, summary, and engine_swaps when another engine than the asked one played",
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.seam_table/1"
      ],
      "type": "string"
    },
    "seeds": {
      "items": {
        "type": "integer"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "plan",
    "mode",
    "seeds",
    "records",
    "mg766_check"
  ],
  "type": "object"
}
```

## studio lab lock-cases

experimental research command: the frozen E06 lock or E60 stale-base case set as make_cases() draws it, with cases_sha256 (--mode e06|e60)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio lab lock-cases --mode e60 --json` -> exit 0: the frozen E60 stale-base case set and its sha256
- `studio lab lock-cases --mode e99 --json` -> exit 2: an unknown experiment is refused

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "unused: the case set depends on no song",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "mode": {
      "description": "e06 or e60: the experiment whose frozen case set to draw",
      "maxLength": 16,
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
    "cases": {
      "description": "the case document exactly as make_cases() returns it (schema, seed, sizes or classes, cases)",
      "type": "object"
    },
    "cases_sha256": {
      "description": "sha256 of the canonical compact dump of cases",
      "type": "string"
    },
    "count": {
      "minimum": 0,
      "type": "integer"
    },
    "mode": {
      "enum": [
        "e06",
        "e60"
      ],
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.lock_cases/1"
      ],
      "type": "string"
    },
    "source": {
      "description": "the Python make_cases() this case set replaces",
      "type": "string"
    }
  },
  "required": [
    "schema",
    "mode",
    "source",
    "count",
    "cases_sha256",
    "cases"
  ],
  "type": "object"
}
```

## studio listen packet

experimental research command: the blind listening packet of b5 Revision 3 (draw, excerpts, WAVs, sheet) with the key outside the folder

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio listen packet --config lp-config.json --packet {outdir}/holdout/packet --key-dir {outdir}/key --bin-manifest bin-manifest.txt --build-branch round8/integ --build-commit 0123456789ab --json` -> exit 7: a forbidden folder in any path is refused before anything is read (listen.forbidden_path)
- `studio listen packet --json` -> exit 2: the paths are required

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "bin_manifest": {
      "description": "MG-1012 release-folder manifest that must list this executable's sha256",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "branch": {
      "description": "unused: the packet depends on no song",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "build_branch": {
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "build_commit": {
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "config": {
      "description": "lp-config.json (pairs, lanes, seeds, renderer, limitation and report files)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "key_dir": {
      "description": "the key folder, outside the packet folder",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "packet": {
      "description": "the listener folder (must be empty or absent)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "renderer": {
      "enum": [
        "fluidsynth",
        "osc"
      ],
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
    "config_sha256": {
      "type": "string"
    },
    "draw_seed": {
      "type": "integer"
    },
    "duplicates_dropped": {
      "type": "integer"
    },
    "key_sha256": {
      "type": "string"
    },
    "label": {
      "type": "string"
    },
    "lanes_present": {
      "type": "integer"
    },
    "mapping_sha256": {
      "type": "string"
    },
    "o_on_side_a": {
      "type": "integer"
    },
    "order_seed": {
      "type": "integer"
    },
    "packet_id": {
      "type": "string"
    },
    "packet_manifest_sha256": {
      "type": "string"
    },
    "part_a_n": {
      "type": "integer"
    },
    "part_b_n": {
      "type": "integer"
    },
    "renderer": {
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.listen.packet/1"
      ],
      "type": "string"
    },
    "selection_sha256": {
      "type": "string"
    }
  },
  "required": [
    "schema",
    "label",
    "packet_id",
    "selection_sha256",
    "mapping_sha256",
    "key_sha256",
    "packet_manifest_sha256"
  ],
  "type": "object"
}
```

## studio listen unblind

experimental research command: join a locked listening sheet with the key; counts only (no test statistic); an earlier different result is never replaced (--overwrite is refused); --save-as NAME keeps a second result

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio listen unblind --packet-id lp1-0123456789abcdef --key-dir {outdir}/holdout/key --sheet sheet.csv --locked-sha256 0000000000000000000000000000000000000000000000000000000000000000 --json` -> exit 7: a forbidden folder in any path is refused before anything is read (listen.forbidden_path)
- `studio listen unblind --json` -> exit 2: the packet id, key folder, sheet and locked sha256 are required

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "unused: unblinding depends on no song",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "key_dir": {
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "locked_sha256": {
      "description": "the sheet sha256 research locked before unblinding",
      "maxLength": 64,
      "minLength": 64,
      "type": "string"
    },
    "of_record": {
      "description": "refuse anything but an owner-run sheet",
      "type": "boolean"
    },
    "overwrite": {
      "description": "refused here (MG-5012, ruling 363): listen unblind never replaces a result; use save_as",
      "type": "boolean"
    },
    "packet_id": {
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "save_as": {
      "description": "MG-5012: 1 to 40 letters, digits, - or _; write results-NAME.csv and counts-NAME.json instead of results.csv and counts.json (not results or counts)",
      "maxLength": 4096,
      "type": "string"
    },
    "sheet": {
      "description": "the returned sheet.csv (sheet v2)",
      "maxLength": 4096,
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
    "counts_file": {
      "type": "string"
    },
    "counts_sha256": {
      "type": "string"
    },
    "label": {
      "type": "string"
    },
    "packet_id": {
      "type": "string"
    },
    "results_file": {
      "type": "string"
    },
    "results_sha256": {
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.listen.unblind/1"
      ],
      "type": "string"
    },
    "synthetic": {
      "type": "boolean"
    },
    "written": {
      "description": "MG-5012: false when the key folder already held this same result",
      "type": "boolean"
    }
  },
  "required": [
    "schema",
    "label",
    "synthetic",
    "packet_id"
  ],
  "type": "object"
}
```

## studio smf dump

the events of a Standard MIDI File as smf.py reads them (tracks, events, ppq; --notes, --maps for notes and tempo/metre maps)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio smf dump --json` -> exit 2: --input is required
- `studio smf dump --input {outdir}/missing.mid --json` -> exit 3: a file that does not exist cannot be read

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
    "input": {
      "description": "Standard MIDI File (.mid)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "maps": {
      "type": "boolean"
    },
    "notes": {
      "type": "boolean"
    }
  },
  "required": [],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "format": {
      "type": "integer"
    },
    "input": {
      "properties": {
        "name": {
          "type": "string"
        },
        "sha256": {
          "type": "string"
        }
      },
      "required": [
        "name",
        "sha256"
      ],
      "type": "object"
    },
    "metre_map": {
      "items": {
        "items": {
          "type": "integer"
        },
        "type": "array"
      },
      "type": "array"
    },
    "notes": {
      "items": {
        "items": {
          "type": "integer"
        },
        "type": "array"
      },
      "type": "array"
    },
    "ppq": {
      "type": "integer"
    },
    "schema": {
      "enum": [
        "mg.smf.dump/1"
      ],
      "type": "string"
    },
    "tempo_map": {
      "items": {
        "items": {
          "type": "integer"
        },
        "type": "array"
      },
      "type": "array"
    },
    "tracks": {
      "items": {
        "description": "events is the track's list of event lists [tick, kind, fields] in file order",
        "properties": {
          "name": {
            "type": "string"
          }
        },
        "required": [
          "name"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "input",
    "format",
    "ppq",
    "tracks"
  ],
  "type": "object"
}
```

## studio smf diff

compare two Standard MIDI Files: the first differing event (--what events), the e07 note multiset and onset/pitch F1 (notes), the tempo and metre maps (maps), or every change by layer, seen (metadata, notation) or heard (notes, timing, programs, controllers) (layers, MG-3335)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation)
- Outcomes (`result.outcome`): `identical`, `different`

Examples:

- `studio smf diff --a {outdir}/a.mid --json` -> exit 2: --b is required
- `studio smf diff --a {outdir}/a.mid --b {outdir}/b.mid --json` -> exit 3: files that do not exist cannot be read

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "a": {
      "description": "first SMF",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "b": {
      "description": "second SMF (its ticks are scaled to the first file's ppq for notes and maps)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "branch": {
      "description": "branch whose head the envelope reports",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "drop_report": {
      "description": "export drop report (JSON with items) for --what notes: which differences it covers",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "events": {
      "description": "MG-3334: with --what notes, list every differing note as events",
      "type": "boolean"
    },
    "target": {
      "description": "TRACK:N or TRACK:N-M (MG-3436 cell scope): also count the note changes outside and inside those bars of that track",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "what": {
      "description": "what to compare (default events)",
      "enum": [
        "events",
        "notes",
        "maps",
        "layers"
      ],
      "type": "string"
    }
  },
  "required": [
    "a",
    "b"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "first_difference (events) is an object, or null when the files are identical",
  "properties": {
    "added": {
      "type": "integer"
    },
    "diffs": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "drop_items": {
      "type": "integer"
    },
    "events": {
      "description": "MG-3334, --events: id (smf.diff.note_lost, note_added, note_length, note_velocity), track, channel, pitch, tick, bar, beat, offset, exact, a, b",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "exact": {
      "type": "integer"
    },
    "f1": {
      "type": "object"
    },
    "identical": {
      "type": "boolean"
    },
    "in_scope_changes": {
      "type": "integer"
    },
    "inputs": {
      "type": "object"
    },
    "layers": {
      "description": "MG-3335, --what layers: mg.smf.layers/1 with layer_outcome (identical, metadata_only, structure_only, order_unknown, sounding), bytes_identical and per layer heard, count and changes",
      "type": "object"
    },
    "lost": {
      "type": "integer"
    },
    "metre_identical": {
      "type": "boolean"
    },
    "notes_a": {
      "type": "integer"
    },
    "notes_b": {
      "type": "integer"
    },
    "out_of_scope_changes": {
      "type": "integer"
    },
    "outcome": {
      "enum": [
        "identical",
        "different"
      ],
      "type": "string"
    },
    "reported": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.smf.diff/1"
      ],
      "type": "string"
    },
    "target": {
      "type": "string"
    },
    "tempo_identical": {
      "type": "boolean"
    },
    "unreported": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "what": {
      "type": "string"
    }
  },
  "required": [
    "schema",
    "what",
    "inputs",
    "identical",
    "outcome"
  ],
  "type": "object"
}
```

## studio smf write

write a Standard MIDI File from JSON: a dumped song (events layout), notes rebuilt into --like SONG, validity voices (voices) or an E59 control (control)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio smf write --out {outdir}/x.mid --json` -> exit 2: --from is required
- `studio smf write --from {outdir}/missing.json --out {outdir}/x.mid --json` -> exit 3: a --from file that does not exist cannot be read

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
    "from": {
      "description": "JSON input of the layout",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "layout": {
      "description": "input layout (default events)",
      "enum": [
        "events",
        "voices",
        "control"
      ],
      "type": "string"
    },
    "like": {
      "description": "SMF whose non-note events are kept; --from is then {notes: [[track, onset, pitch, duration, velocity, channel]]}",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "SMF output (.mid)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "type": "boolean"
    }
  },
  "required": [
    "from",
    "out"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "like is {name, sha256} of --like, or null without it",
  "properties": {
    "bytes": {
      "type": "integer"
    },
    "from": {
      "properties": {
        "name": {
          "type": "string"
        },
        "sha256": {
          "type": "string"
        }
      },
      "required": [
        "name",
        "sha256"
      ],
      "type": "object"
    },
    "layout": {
      "type": "string"
    },
    "notes": {
      "type": "integer"
    },
    "out": {
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.smf.write/1"
      ],
      "type": "string"
    },
    "sha256": {
      "type": "string"
    },
    "tracks": {
      "type": "integer"
    },
    "written": {
      "type": "boolean"
    }
  },
  "required": [
    "schema",
    "layout",
    "from",
    "out",
    "sha256",
    "bytes",
    "written",
    "tracks",
    "notes"
  ],
  "type": "object"
}
```

## studio mgl ablate

the E02 ablation of an MGL plan as text (full, flat, looped, no-theme, no-register; FOLLOW HARMONY kept): status ablated or not_applicable

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `ablated`, `not_applicable`

Examples:

- `studio mgl ablate --kind flat --out {outdir}/x.mgl --json` -> exit 2: --input is required
- `studio mgl ablate --input {outdir}/missing.mgl --kind flat --out {outdir}/x.mgl --json` -> exit 3: a plan that does not exist cannot be read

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
    "input": {
      "description": "MGL plan (.mgl), read as UTF-8 text and never compiled",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "kind": {
      "description": "the ablation (E02 arms full, flat, looped, theme, register)",
      "enum": [
        "full",
        "flat",
        "looped",
        "no-theme",
        "no-register"
      ],
      "type": "string"
    },
    "out": {
      "description": "ablated plan output (.mgl)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "type": "boolean"
    }
  },
  "required": [
    "kind",
    "out"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "out and sha256 are strings, or null when not_applicable, when nothing is written",
  "properties": {
    "bytes": {
      "type": "integer"
    },
    "input": {
      "properties": {
        "name": {
          "type": "string"
        },
        "sha256": {
          "type": "string"
        }
      },
      "required": [
        "name",
        "sha256"
      ],
      "type": "object"
    },
    "kind": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "ablated",
        "not_applicable"
      ],
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.mgl.ablate/1"
      ],
      "type": "string"
    },
    "sections_after": {
      "type": "integer"
    },
    "sections_before": {
      "type": "integer"
    },
    "status": {
      "enum": [
        "ablated",
        "not_applicable"
      ],
      "type": "string"
    },
    "written": {
      "type": "boolean"
    }
  },
  "required": [
    "schema",
    "kind",
    "status",
    "outcome",
    "input",
    "sections_before",
    "sections_after",
    "bytes",
    "written"
  ],
  "type": "object"
}
```

## studio plan set

set one parameter of an MGL plan as text, as E03 edit_plan does (density, energy, tension, velocity, swing; --probe adds the E03 probe track)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio plan set --param energy --value 0.5 --out {outdir}/x.mgl --json` -> exit 2: --input is required
- `studio plan set --input {outdir}/missing.mgl --param energy --value 0.5 --out {outdir}/x.mgl --json` -> exit 3: a plan that does not exist cannot be read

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
    "energy": {
      "description": "also set ENERGY on the SECTION lines (0..1; E03 interaction arm)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "input": {
      "description": "MGL plan (.mgl), read as UTF-8 text and never compiled",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "edited plan output (.mgl)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "type": "boolean"
    },
    "param": {
      "description": "the parameter",
      "enum": [
        "density",
        "energy",
        "tension",
        "velocity",
        "swing"
      ],
      "type": "string"
    },
    "probe": {
      "type": "boolean"
    },
    "section": {
      "description": "edit only SECTION lines of this name",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "value": {
      "description": "the level: 0..1 (velocity 0..2)",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    }
  },
  "required": [
    "param",
    "value",
    "out"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "energy (number), section (string) and probe_track (string) are null when not given or not added",
  "properties": {
    "bytes": {
      "type": "integer"
    },
    "changed": {
      "items": {
        "properties": {
          "after": {
            "type": "string"
          },
          "before": {
            "type": "string"
          },
          "line": {
            "type": "integer"
          }
        },
        "required": [
          "line",
          "before",
          "after"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "input": {
      "properties": {
        "name": {
          "type": "string"
        },
        "sha256": {
          "type": "string"
        }
      },
      "required": [
        "name",
        "sha256"
      ],
      "type": "object"
    },
    "out": {
      "type": "string"
    },
    "param": {
      "type": "string"
    },
    "probe": {
      "type": "boolean"
    },
    "schema": {
      "enum": [
        "mg.plan.set/1"
      ],
      "type": "string"
    },
    "sha256": {
      "type": "string"
    },
    "value": {
      "type": "number"
    },
    "written": {
      "type": "boolean"
    }
  },
  "required": [
    "schema",
    "param",
    "value",
    "probe",
    "changed",
    "input",
    "out",
    "sha256",
    "bytes",
    "written"
  ],
  "type": "object"
}
```

## studio lab control

write an E59 trivial-generator control shaped like a realised song (constant chord, arpeggio loop or random notes; seeded, byte-identical to E59)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio lab control --kind constant --seed 1 --out {outdir}/c.mid --json` -> exit 2: --like is required
- `studio lab control --kind constant --like {outdir}/missing.mid --seed 1 --out {outdir}/c.mid --json` -> exit 3: a song that does not exist cannot be read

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
    "kind": {
      "description": "the control (constant is E59's chord)",
      "enum": [
        "constant",
        "arpeggio",
        "random"
      ],
      "type": "string"
    },
    "like": {
      "description": "realised song (.mid) whose length, first tempo and first metre the control copies",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "control output (.mid)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "type": "boolean"
    }
  },
  "required": [
    "like",
    "kind",
    "out"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "bytes": {
      "type": "integer"
    },
    "kind": {
      "type": "string"
    },
    "like": {
      "properties": {
        "name": {
          "type": "string"
        },
        "sha256": {
          "type": "string"
        }
      },
      "required": [
        "name",
        "sha256"
      ],
      "type": "object"
    },
    "notes": {
      "type": "integer"
    },
    "out": {
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.lab.control/1"
      ],
      "type": "string"
    },
    "seed": {
      "type": "integer"
    },
    "sha256": {
      "type": "string"
    },
    "shape": {
      "properties": {
        "bars": {
          "type": "number"
        },
        "metre": {
          "items": {
            "type": "integer"
          },
          "type": "array"
        },
        "quarters": {
          "type": "number"
        },
        "tempo_usec": {
          "type": "integer"
        }
      },
      "required": [
        "tempo_usec",
        "metre",
        "quarters",
        "bars"
      ],
      "type": "object"
    },
    "written": {
      "type": "boolean"
    }
  },
  "required": [
    "schema",
    "kind",
    "seed",
    "like",
    "shape",
    "notes",
    "out",
    "sha256",
    "bytes",
    "written"
  ],
  "type": "object"
}
```

## studio lab perturb

write an E64 graded perturbation of a song (displace, transpose-top, jitter at strength 1-3 with Python random.Random(seed)) or the E02 section swap (swap --plan)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `perturbed`, `not_applicable`

Examples:

- `studio lab perturb --kind jitter --strength 1 --seed 1 --out {outdir}/p.mid --json` -> exit 2: --input is required
- `studio lab perturb --input {outdir}/missing.mid --kind jitter --strength 1 --seed 1 --out {outdir}/p.mid --json` -> exit 3: a song that does not exist cannot be read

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
    "input": {
      "description": "song (.mid)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "kind": {
      "description": "the perturbation",
      "enum": [
        "displace",
        "transpose-top",
        "jitter",
        "swap"
      ],
      "type": "string"
    },
    "out": {
      "description": "perturbed song output (.mid)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "type": "boolean"
    },
    "plan": {
      "description": "MGL plan whose sections define the swap pair (swap only)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "strength": {
      "description": "the E64 strength level (not for swap)",
      "enum": [
        "1",
        "2",
        "3"
      ],
      "type": "string"
    }
  },
  "required": [
    "kind",
    "out"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "plan ({name, sha256}) and pair (swap), level, strength and seed (graded kinds), out and sha256 (written) are null when they do not apply",
  "properties": {
    "bytes": {
      "type": "integer"
    },
    "input": {
      "properties": {
        "name": {
          "type": "string"
        },
        "sha256": {
          "type": "string"
        }
      },
      "required": [
        "name",
        "sha256"
      ],
      "type": "object"
    },
    "kind": {
      "type": "string"
    },
    "moved": {
      "type": "integer"
    },
    "outcome": {
      "enum": [
        "perturbed",
        "not_applicable"
      ],
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.lab.perturb/1"
      ],
      "type": "string"
    },
    "status": {
      "enum": [
        "perturbed",
        "not_applicable"
      ],
      "type": "string"
    },
    "written": {
      "type": "boolean"
    }
  },
  "required": [
    "schema",
    "kind",
    "status",
    "outcome",
    "input",
    "moved",
    "bytes",
    "written"
  ],
  "type": "object"
}
```

## studio smf risks

what the MIDI export of the song will change before it is written: notes the writer shortens or moves because the same key overlaps on one track, keys the signature cannot hold and notes without a bend channel, each by bar and beat; writes nothing

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio smf risks --input {song} --json` -> exit 0: what the MIDI export will shorten, move or approximate, by bar and beat

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is read (--project)",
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
    "counts": {
      "description": "overlap_shortened, overlap_moved, key_approximated, tuning_gap",
      "type": "object"
    },
    "risks": {
      "items": {
        "description": "id (smf.overlap_shortened, smf.overlap_moved, smf.key_approximated, smf.tuning_gap), track, track_name, pitch, bar, beat, offset, tick, from, to, ticks_lost, notes, detail",
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.smf.risks/1"
      ],
      "type": "string"
    },
    "text": {
      "description": "one line per risk",
      "type": "string"
    },
    "writer_version": {
      "type": "integer"
    }
  },
  "required": [
    "schema",
    "writer_version",
    "risks",
    "counts",
    "text"
  ],
  "type": "object"
}
```

## studio preview outcomes

label several previews (plans or MIDI files) against the first one that has notes: identical (no heard difference), changed (and in what), silent, or unavailable with its reason; names the bars another engine played; writes nothing

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio preview outcomes --input {outdir}/a.mid --json` -> exit 2: one preview cannot be compared with anything
- `studio preview outcomes --input {outdir}/missing-a.mid --input {outdir}/missing-b.mid --json` -> exit 0: files that cannot be read are labelled unavailable

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "input": {
      "description": "a preview, 2 to 32 times: a plan (.mgl, .json), made with --seed (default 1), or a MIDI file (.mid, .midi)",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "type": "array"
    }
  },
  "required": [
    "input"
  ],
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "also reference, always present: number of the preview the others are compared with, counted from 1, or null when none has notes",
  "properties": {
    "previews": {
      "items": {
        "description": "name, kind (plan, midi), label (reference, identical, changed, silent, unavailable), notes (heard notes), group (number of its distinct output), changed_in (notes, tempo, programs, controllers), metadata_differs, refusal (code, message) and engines (track, declared, swaps with the bars another engine played or that are silent)",
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.preview.outcomes/1"
      ],
      "type": "string"
    },
    "seed": {
      "type": "integer"
    },
    "summary": {
      "description": "previews per label, distinct_outputs, and insufficient: fewer than two previews are neither unavailable nor silent",
      "type": "object"
    },
    "text": {
      "description": "one line per preview",
      "type": "string"
    }
  },
  "required": [
    "schema",
    "seed",
    "previews",
    "summary",
    "text"
  ],
  "type": "object"
}
```

## studio corpus census

the source census of the recorded-plan corpus (corpus.py census); --out writes the census text, --check compares; outcome equal | differs

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `equal`, `differs`

Examples:

- `studio corpus census --root {outdir} --json` -> exit 3: a root without a source list is studio.io.corpus
- `studio corpus census --out {outdir}/census.json --check {outdir}/census.json --json` -> exit 2: --out together with --check is studio.usage.corpus

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "check": {
      "description": "compare with this census file; outcome equal | differs",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "write the census text (corpus.py format) to this file",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing --out file",
      "type": "boolean"
    },
    "root": {
      "description": "the repository root the corpus paths are relative to (default .)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "sources": {
      "description": "the source list (default <root>/scripts/experiments/corpus_sources.json)",
      "maxLength": 4096,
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
    "a4": {
      "type": "object"
    },
    "accepted_plans": {
      "type": "object"
    },
    "basis": {
      "type": "string"
    },
    "differing_keys": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "grades": {
      "type": "object"
    },
    "hash_mismatches": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "loader_version": {
      "type": "string"
    },
    "metadata_files": {
      "type": "object"
    },
    "outcome": {
      "enum": [
        "equal",
        "differs"
      ],
      "type": "string"
    },
    "output_caps": {
      "type": "object"
    },
    "prompt_checks": {
      "type": "object"
    },
    "records": {
      "type": "object"
    },
    "report_offline_cells": {
      "type": "object"
    },
    "schema": {
      "enum": [
        "midigenesis.r6.corpus_census.v1"
      ],
      "type": "string"
    },
    "sidecars": {
      "type": "object"
    },
    "sources": {
      "type": "object"
    },
    "unlisted_recorded_dirs": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "written": {
      "type": "object"
    }
  },
  "required": [
    "schema",
    "loader_version",
    "basis",
    "sources",
    "metadata_files",
    "records",
    "accepted_plans",
    "hash_mismatches",
    "grades",
    "a4",
    "report_offline_cells",
    "output_caps",
    "unlisted_recorded_dirs",
    "prompt_checks",
    "sidecars"
  ],
  "type": "object"
}
```

## studio corpus read

the corpus loader's records (one per recorded cell, call, stage or session), filtered by --kind and --source

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio corpus read --root {outdir} --kind cell --json` -> exit 3: a root without a source list is studio.io.corpus

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "kind": {
      "description": "only records of this kind",
      "enum": [
        "cell",
        "call",
        "stage",
        "session"
      ],
      "type": "string"
    },
    "root": {
      "description": "the repository root the corpus paths are relative to (default .)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "source": {
      "description": "only records of this source id",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "sources": {
      "description": "the source list (default <root>/scripts/experiments/corpus_sources.json)",
      "maxLength": 4096,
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
    "count": {
      "minimum": 0,
      "type": "integer"
    },
    "records": {
      "items": {
        "properties": {
          "file": {
            "type": "string"
          },
          "grade": {
            "type": "string"
          },
          "id": {
            "type": "string"
          },
          "kind": {
            "type": "string"
          },
          "source": {
            "type": "string"
          }
        },
        "required": [
          "id",
          "kind",
          "source",
          "file",
          "grade"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.corpus.records/1"
      ],
      "type": "string"
    }
  },
  "required": [
    "schema",
    "count",
    "records"
  ],
  "type": "object"
}
```

## studio corpus attributes

regenerate the frozen prompt attribute sidecars by rule r6-attr-1 and compare them with the files and pins; outcome equal | differs

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `equal`, `differs`

Examples:

- `studio corpus attributes --root {outdir} --json` -> exit 2: without --tuning-prompts, --holdout-prompts and --preregistration is studio.usage.input_missing
- `studio corpus attributes --write --json` -> exit 2: --write is refused: the sidecars are frozen

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "holdout_prompts": {
      "description": "required (--holdout-prompts FILE): the holdout prompt set",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "preregistration": {
      "description": "required (--preregistration FILE): the preregistration record holding holdout_sha256",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "root": {
      "description": "the repository root the corpus paths are relative to (default .)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "sources": {
      "description": "the source list (default <root>/scripts/experiments/corpus_sources.json)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "tuning_prompts": {
      "description": "required (--tuning-prompts FILE): the tuning prompt set",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "write": {
      "description": "refused (exit 2): the sidecars are frozen",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "outcome": {
      "enum": [
        "equal",
        "differs"
      ],
      "type": "string"
    },
    "reasons": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.corpus.attributes/1"
      ],
      "type": "string"
    },
    "sidecars": {
      "items": {
        "properties": {
          "file": {
            "type": "string"
          },
          "rows": {
            "minimum": 0,
            "type": "integer"
          }
        },
        "required": [
          "file",
          "rows"
        ],
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "outcome",
    "reasons",
    "sidecars"
  ],
  "type": "object"
}
```

## studio corpus taxonomy

the MGL diagnostic taxonomy of the recorded attempts (MG-739): codes, locators and counts; --json-out / --md files, --check compares

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `equal`, `differs`

Examples:

- `studio corpus taxonomy --root {outdir} --p1 none --json` -> exit 5: a root without a source list is studio.validation.corpus.source
- `studio corpus taxonomy --check --json` -> exit 2: --check without --json-out or --md is studio.usage.corpus

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "check": {
      "description": "compare with the --json-out / --md files instead of writing; outcome equal | differs",
      "type": "boolean"
    },
    "json_out": {
      "description": "--json-out FILE: the taxonomy JSON (corpus.py format)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "md": {
      "description": "the taxonomy markdown",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace existing files",
      "type": "boolean"
    },
    "p1": {
      "description": "required (--p1 FILE|none): the P1 results file, or none for no P1 rows",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "registry": {
      "description": "the diagnostic registry (default <root>/resources/mgl/diagnostics.json)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "root": {
      "description": "the repository root the corpus paths are relative to (default .)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "sources": {
      "description": "the source list (default <root>/scripts/experiments/corpus_sources.json)",
      "maxLength": 4096,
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
    "basis": {
      "type": "string"
    },
    "codes": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "differing_files": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "families": {
      "type": "object"
    },
    "inputs": {
      "type": "object"
    },
    "outcome": {
      "enum": [
        "equal",
        "differs"
      ],
      "type": "string"
    },
    "records": {
      "type": "object"
    },
    "schema": {
      "enum": [
        "midigenesis.r6.mgl_error_taxonomy.v1"
      ],
      "type": "string"
    },
    "turn_rules": {
      "type": "string"
    },
    "unregistered": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "written": {
      "items": {
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "basis",
    "inputs",
    "records",
    "codes",
    "unregistered",
    "families",
    "turn_rules"
  ],
  "type": "object"
}
```

## studio corpus holdout-verify

verify the unsealed holdout set in tests/fixtures/r6/holdout against sealed.sha256, the evidence-build record and the unseal commit (MG-776)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `sealed`, `holdout_files_unexpected`, `holdout_files_missing`, `holdout_hash_mismatch`, `unseal_not_after_freeze`, `unseal_not_committed`, `verified`

Examples:

- `studio corpus holdout-verify --root {outdir} --evidence-build {outdir}/evidence-build.json --json` -> exit 3: a root without sealed.sha256 is studio.io.corpus

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "no positional words",
      "items": {
        "type": "string"
      },
      "maxItems": 0,
      "type": "array"
    },
    "evidence_build": {
      "description": "required (--evidence-build FILE): the evidence-build record whose source_commit the unseal record must name",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "root": {
      "description": "the repository root the corpus paths are relative to (default .)",
      "maxLength": 4096,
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
    "evidence_source_commit": {
      "type": "string"
    },
    "excluded": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "files": {
      "minimum": 0,
      "type": "integer"
    },
    "not_estimable": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "sealed",
        "holdout_files_unexpected",
        "holdout_files_missing",
        "holdout_hash_mismatch",
        "unseal_not_after_freeze",
        "unseal_not_committed",
        "verified"
      ],
      "type": "string"
    },
    "problems": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "midigenesis.r6.holdout_check.v1"
      ],
      "type": "string"
    },
    "set_sha256": {
      "type": "string"
    },
    "unseal_commit": {
      "type": "string"
    }
  },
  "required": [
    "schema",
    "outcome",
    "files",
    "set_sha256",
    "problems"
  ],
  "type": "object"
}
```

## studio chart parity

rebuild each song of a manifest from its effective MG Chart source and compare it with the delivered MIDI (canonical listing mid-canon/1); outcome match | mismatch

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 7 (refused)
- Outcomes (`result.outcome`): `match`, `mismatch`

Examples:

- `studio chart parity {outdir}/manifest.tsv --json` -> exit 2: without --out is studio.usage.chart
- `studio chart parity {outdir}/none.tsv --out {outdir}/parity.tsv --json` -> exit 3: a missing manifest is studio.io.chart

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the manifest (tab-separated: id, dialect, raw_reply, effective_source, delivered_midi[, build_date])",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "out": {
      "description": "required: the parity table to write (tab-separated, one row per song)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing --out file",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "canon": {
      "enum": [
        "mid-canon/1"
      ],
      "type": "string"
    },
    "failed": {
      "minimum": 0,
      "type": "integer"
    },
    "matched": {
      "minimum": 0,
      "type": "integer"
    },
    "mismatched": {
      "minimum": 0,
      "type": "integer"
    },
    "outcome": {
      "enum": [
        "match",
        "mismatch"
      ],
      "type": "string"
    },
    "rows": {
      "minimum": 0,
      "type": "integer"
    },
    "schema": {
      "enum": [
        "mg.chart.parity/1"
      ],
      "type": "string"
    },
    "table": {
      "type": "string"
    },
    "written": {
      "type": "object"
    }
  },
  "required": [
    "schema",
    "canon",
    "outcome",
    "rows",
    "matched",
    "mismatched",
    "failed",
    "table"
  ],
  "type": "object"
}
```

## studio chart manifest

write the MG Chart corpus manifest of one dialect from its delivered song folders and the factory's reply folders

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio chart manifest industrial {outdir} {outdir} --json` -> exit 2: without --out is studio.usage.chart
- `studio chart manifest industrial {outdir}/none {outdir} --out {outdir}/m.tsv --json` -> exit 3: a missing delivered folder is studio.io.chart

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "dialect (industrial | funk), the delivered songs folder, the factory's replies folder",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 3,
      "minItems": 3,
      "type": "array"
    },
    "out": {
      "description": "required: the manifest to write",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing --out file",
      "type": "boolean"
    },
    "status": {
      "description": "funk: the factory's status.tsv, read for each song's build date",
      "maxLength": 4096,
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
    "build_date_from": {
      "type": "object"
    },
    "dialect": {
      "enum": [
        "industrial",
        "funk"
      ],
      "type": "string"
    },
    "manifest": {
      "type": "string"
    },
    "rows": {
      "minimum": 0,
      "type": "integer"
    },
    "schema": {
      "enum": [
        "mg.chart.manifest/1"
      ],
      "type": "string"
    },
    "skipped": {
      "items": {
        "properties": {
          "folder": {
            "type": "string"
          },
          "reason": {
            "type": "string"
          }
        },
        "required": [
          "folder",
          "reason"
        ],
        "type": "object"
      },
      "type": "array"
    },
    "written": {
      "type": "object"
    }
  },
  "required": [
    "schema",
    "dialect",
    "rows",
    "skipped",
    "manifest"
  ],
  "type": "object"
}
```

## studio chart corpus

run MG Chart parity over one or more corpus manifests and report the raw first pass separately; outcome match | mismatch

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 7 (refused)
- Outcomes (`result.outcome`): `match`, `mismatch`

Examples:

- `studio chart corpus {outdir}/manifest.tsv --json` -> exit 2: without --out is studio.usage.chart
- `studio chart corpus {outdir}/none.tsv --out {outdir}/corpus.tsv --json` -> exit 3: a missing manifest is studio.io.chart

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "one or more manifests written by studio chart manifest",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 16,
      "minItems": 1,
      "type": "array"
    },
    "out": {
      "description": "required: the corpus table to write",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing --out file",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "canon": {
      "enum": [
        "mid-canon/1"
      ],
      "type": "string"
    },
    "outcome": {
      "enum": [
        "match",
        "mismatch"
      ],
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.chart.corpus/1"
      ],
      "type": "string"
    },
    "table": {
      "type": "string"
    },
    "totals": {
      "description": "each: songs, matched, mismatched, failed, raw_first_pass_yes and build_date_from counts",
      "properties": {
        "all": {
          "type": "object"
        },
        "funk": {
          "type": "object"
        },
        "industrial": {
          "type": "object"
        }
      },
      "required": [
        "industrial",
        "funk",
        "all"
      ],
      "type": "object"
    },
    "written": {
      "type": "object"
    }
  },
  "required": [
    "schema",
    "canon",
    "outcome",
    "totals",
    "table"
  ],
  "type": "object"
}
```

## studio chart check

check one MG Chart text: every located problem with a stable code, severity and phase, and accepted (no error); the same result as the MCP tool chart.check

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio chart check {outdir}/none.txt --json` -> exit 2: without --dialect is studio.usage.chart
- `studio chart check {outdir}/none.txt --dialect funk --json` -> exit 3: a missing chart is studio.io.chart

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the MG Chart text file",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "dialect": {
      "description": "required: the chart dialect",
      "enum": [
        "industrial",
        "funk"
      ],
      "type": "string"
    },
    "lanes": {
      "description": "a lane manifest JSON file: kit_revision and lanes (lane code, track name or id:<n>; low, high, articulations)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "layout": {
      "description": "a DAW lane layout file (mg.daw_layout); its lane ranges reach the chart's lanes through the lane export",
      "maxLength": 4096,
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
    "accepted": {
      "type": "boolean"
    },
    "counts": {
      "type": "object"
    },
    "dialect": {
      "enum": [
        "industrial",
        "funk"
      ],
      "type": "string"
    },
    "findings": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "findings_total": {
      "minimum": 0,
      "type": "integer"
    },
    "lane_manifest": {
      "type": "object"
    },
    "range": {
      "enum": [
        "assessed",
        "partial",
        "unassessed"
      ],
      "type": "string"
    },
    "rules": {
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.chart.check/1"
      ],
      "type": "string"
    },
    "summary": {
      "type": "object"
    },
    "timing": {
      "type": "string"
    }
  },
  "required": [
    "schema",
    "rules",
    "timing",
    "dialect",
    "accepted",
    "counts",
    "range",
    "findings",
    "findings_total",
    "summary"
  ],
  "type": "object"
}
```

## studio chart format

preview the canonical form of one MG Chart text as a diff only: named variants and whitespace normalisations proved to expand to the same score, changes to the music as proposals; the same result as the MCP tool chart.format_preview

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio chart format {outdir}/none.txt --json` -> exit 2: without the dialect is studio.usage.chart
- `studio chart format {outdir}/none.txt funk --json` -> exit 3: a missing chart is studio.io.chart

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "two words: the MG Chart text file, then its dialect (industrial or funk); the one-word form without the dialect is accepted by the schema and refused as studio.usage.chart (exit 2)",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 2,
      "minItems": 1,
      "type": "array"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "changes": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "diagnostics": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "dialect": {
      "enum": [
        "industrial",
        "funk"
      ],
      "type": "string"
    },
    "diff": {
      "type": "string"
    },
    "formatted_sha256": {
      "type": "string"
    },
    "refusals": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "rules": {
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.chart.format/1"
      ],
      "type": "string"
    },
    "source_sha256": {
      "type": "string"
    },
    "verdict": {
      "enum": [
        "identical",
        "refused"
      ],
      "type": "string"
    }
  },
  "required": [
    "schema",
    "rules",
    "dialect",
    "verdict",
    "source_sha256",
    "formatted_sha256",
    "changes",
    "diff",
    "diagnostics",
    "refusals"
  ],
  "type": "object"
}
```

## studio chart analyze

inspect an MG Chart score with explicit weights and optional comparison charts

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio chart analyze {outdir}/none.txt --json` -> exit 2: missing dialect and weights
- `studio chart analyze {outdir}/none.txt --dialect funk --weights rock --json` -> exit 3: missing input

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "MG Chart text file",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "dialect": {
      "description": "required chart dialect",
      "enum": [
        "industrial",
        "funk"
      ],
      "type": "string"
    },
    "industrial_reference": {
      "description": "MG-3705 statistics file: add its industrial reference block (descriptive, never scored; hidden unless given)",
      "minLength": 1,
      "type": "string"
    },
    "lead_lane": {
      "description": "use this sounding pitched lane alone for melody metrics, e.g. EP",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "lead_title": {
      "description": "industrial title id: take the lead lane from the pinned MG-3684 map (unknown titles score no lead); not with lead_lane",
      "pattern": "^[0-9]{3}$",
      "type": "string"
    },
    "loop_bars": {
      "description": "declared harmony loop in bars",
      "maximum": 4096,
      "minimum": 1,
      "type": "integer"
    },
    "original": {
      "description": "original (O) chart file; adds the CHART v2 candidate beside v1 (MG-3637); required with a banded profile (industrial-v2), whose composite is anchored to O (MG-3683)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "profile": {
      "description": "MG-3706: add the reporting-only range report of this profile (every term, the terms out of bounds, labels); never a target",
      "pattern": "^range-[a-z0-9-]+$",
      "type": "string"
    },
    "references": {
      "description": "JSON array of approved inline comparison charts",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "weights": {
      "description": "required explicit composite profile",
      "maxLength": 128,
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
  "additionalProperties": false,
  "properties": {
    "chart_v2": {
      "description": "MG-3637: present only with original; the CHART v2 candidate beside the official v1",
      "properties": {
        "definition_sha256": {
          "type": "string"
        },
        "status": {
          "enum": [
            "candidate"
          ],
          "type": "string"
        },
        "version": {
          "enum": [
            "mg.chart.v2/1"
          ],
          "type": "string"
        }
      },
      "type": "object"
    },
    "chords": {
      "description": "version 2 only: the declared chord list the chord metrics read",
      "properties": {
        "count": {
          "type": "integer"
        },
        "source": {
          "enum": [
            "declared"
          ],
          "type": "string"
        }
      },
      "type": "object"
    },
    "composite": {
      "properties": {
        "anchor": {
          "description": "MG-3683 amendment 003: banded profiles only; the composite is anchored to the original O (each term credits at most O's fit)",
          "properties": {
            "capped": {
              "items": {
                "type": "string"
              },
              "type": "array"
            },
            "lost": {
              "items": {
                "type": "string"
              },
              "type": "array"
            },
            "original_sha256": {
              "type": "string"
            },
            "rule": {
              "enum": [
                "mg.v2.anchor/1"
              ],
              "type": "string"
            }
          },
          "type": "object"
        },
        "basis": {
          "type": "string"
        },
        "complete": {
          "description": "MG-3683 amendment 002: banded profiles only; false when a term is unknown (partial, never compared with a pass mark)",
          "type": "boolean"
        },
        "excluded": {
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "missing_terms": {
          "description": "MG-3683 amendment 002: banded profiles only; the unknown terms (amendment 003: and the lost terms)",
          "items": {
            "type": "string"
          },
          "type": "array"
        },
        "name": {
          "enum": [
            "C_W"
          ],
          "type": "string"
        },
        "profile_sha256": {
          "description": "MG-3683: sha256 of the profile resource; present only for a resource profile",
          "type": "string"
        },
        "profile_version": {
          "description": "MG-3683: <name>-v1 for a built-in profile, industrial-v2 for the calibrated profile",
          "type": "string"
        },
        "weights": {
          "type": "string"
        }
      },
      "type": "object"
    },
    "diagnostics": {
      "type": "integer"
    },
    "dialect": {
      "enum": [
        "industrial",
        "funk"
      ],
      "type": "string"
    },
    "interpretation": {
      "type": "string"
    },
    "key_estimate": {
      "properties": {
        "scale": {
          "type": "string"
        }
      },
      "type": "object"
    },
    "lead_map": {
      "description": "MG-3684: present only with lead_title; the industrial lead-lane map entry used; also lane (a string, or null when the title is unknown or absent) and source_sha256 (a string, or null when the title is absent)",
      "properties": {
        "label": {
          "description": "lead LEAD, lead unknown (no SOUND LEAD) or lead absent (title not in the map)",
          "type": "string"
        },
        "map_sha256": {
          "type": "string"
        },
        "source_matches": {
          "type": "boolean"
        },
        "state": {
          "enum": [
            "mapped",
            "unknown",
            "absent"
          ],
          "type": "string"
        },
        "title": {
          "type": "string"
        }
      },
      "type": "object"
    },
    "leads": {
      "items": {
        "properties": {
          "lane": {
            "type": "string"
          }
        },
        "type": "object"
      },
      "type": "array"
    },
    "likeness": {
      "properties": {
        "references": {
          "items": {
            "properties": {
              "id": {
                "type": "string"
              }
            },
            "type": "object"
          },
          "type": "array"
        }
      },
      "type": "object"
    },
    "loop_bars": {
      "type": "object"
    },
    "metrics": {
      "type": "object"
    },
    "patterns": {
      "items": {
        "properties": {
          "pattern": {
            "type": "string"
          }
        },
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.chart.analysis/1"
      ],
      "type": "string"
    },
    "sections": {
      "items": {
        "properties": {
          "section": {
            "type": "string"
          }
        },
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "dialect",
    "interpretation",
    "diagnostics",
    "likeness",
    "key_estimate",
    "leads",
    "metrics",
    "composite",
    "sections",
    "loop_bars",
    "patterns"
  ],
  "type": "object"
}
```

## studio chart headroom

per-title headroom under the current guards: per weighted CHART term the current value, the best value of a passing witness and the points still needed for 90, the lanes, lane pairs and bars where the missing points sit, twelve guards with their numbers per witness, conditional ceilings, and passing_witness | no_passing_witness | no_witness (heuristic; triage only, F19 decides credit); read only; the same result as the MCP tool chart.headroom

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio chart headroom {outdir}/none.txt --json` -> exit 2: missing original, dialect and weights
- `studio chart headroom {outdir}/none.txt --original {outdir}/none.txt --dialect funk --weights funk --json` -> exit 3: missing input

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the title's current MG Chart text file",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "dialect": {
      "description": "required chart dialect",
      "enum": [
        "industrial",
        "funk"
      ],
      "type": "string"
    },
    "lead_lane": {
      "description": "use this sounding pitched lane alone for melody metrics, e.g. EP",
      "maxLength": 32,
      "minLength": 1,
      "type": "string"
    },
    "original": {
      "description": "required: the original (O) chart file",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "parent": {
      "description": "optional parent chart file (gains and E1)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "verdict": {
      "description": "accept.py mg.accept.verdict/1 files (repeat the option), matched to witnesses by hashes.final.source",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 32,
      "type": "array"
    },
    "weights": {
      "description": "required explicit composite profile",
      "maxLength": 128,
      "minLength": 1,
      "type": "string"
    },
    "witness": {
      "description": "witness chart files (repeat the option); the id is the file name",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 32,
      "type": "array"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "additionalProperties": false,
  "properties": {
    "best_witness": {
      "properties": {
        "found": {
          "type": "boolean"
        }
      },
      "type": "object"
    },
    "blocked_by": {
      "type": "object"
    },
    "ceilings": {
      "items": {
        "properties": {
          "bound_class": {
            "enum": [
              "conditional"
            ],
            "type": "string"
          },
          "id": {
            "type": "string"
          }
        },
        "type": "object"
      },
      "type": "array"
    },
    "chart_v2_assumptions": {
      "type": "string"
    },
    "current": {
      "type": "object"
    },
    "dialect": {
      "enum": [
        "industrial",
        "funk"
      ],
      "type": "string"
    },
    "goal": {
      "type": "object"
    },
    "guard_rules": {
      "type": "object"
    },
    "interpretation": {
      "type": "string"
    },
    "lead_lane": {
      "type": "string"
    },
    "original": {
      "type": "object"
    },
    "parent": {
      "properties": {
        "given": {
          "type": "boolean"
        }
      },
      "type": "object"
    },
    "proven_bound": {
      "type": "object"
    },
    "schema": {
      "enum": [
        "mg.chart.headroom/1"
      ],
      "type": "string"
    },
    "status": {
      "enum": [
        "passing_witness",
        "no_passing_witness",
        "no_witness"
      ],
      "type": "string"
    },
    "status_basis": {
      "enum": [
        "heuristic"
      ],
      "type": "string"
    },
    "terms": {
      "items": {
        "properties": {
          "term": {
            "type": "string"
          }
        },
        "type": "object"
      },
      "type": "array"
    },
    "top_unresolved_guard": {
      "type": "string"
    },
    "use": {
      "type": "string"
    },
    "weights": {
      "type": "string"
    },
    "witnesses": {
      "items": {
        "properties": {
          "first_unresolved_guard": {
            "type": "string"
          },
          "id": {
            "type": "string"
          },
          "passing": {
            "type": "boolean"
          }
        },
        "type": "object"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "use",
    "dialect",
    "weights",
    "lead_lane",
    "interpretation",
    "chart_v2_assumptions",
    "guard_rules",
    "original",
    "parent",
    "current",
    "goal",
    "status",
    "status_basis",
    "proven_bound",
    "blocked_by",
    "top_unresolved_guard",
    "best_witness",
    "ceilings",
    "terms",
    "witnesses"
  ],
  "type": "object"
}
```

## studio chart calibrate

calibrate the industrial weight profile v2 beside v1 (MG-3683): a seeded title split, per-term median and IQR bands on the calibration half, v1 and v2 distributions on the check half; writes the profile, split and report; offline

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio chart calibrate {outdir}/none.tsv --json` -> exit 2: without --out-dir and --split-seed is studio.usage.chart
- `studio chart calibrate {outdir}/none.tsv --out-dir {outdir} --split-seed 3683 --json` -> exit 3: a missing list is studio.io.chart

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the list file: one title<TAB>chart path per line (three-digit titles; # lines ignored; relative paths from the list's folder)",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "base": {
      "description": "the v1 profile whose terms are calibrated",
      "enum": [
        "industrial"
      ],
      "type": "string"
    },
    "dialect": {
      "description": "the only calibrated dialect",
      "enum": [
        "industrial"
      ],
      "type": "string"
    },
    "exclude": {
      "description": "comma-separated titles kept out of both halves (pilot and R2 titles)",
      "maxLength": 4096,
      "type": "string"
    },
    "format": {
      "description": "the industrial FORMAT document; its sha256 is recorded",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "out_dir": {
      "description": "required: existing folder for industrial-v2.json, split.tsv and report.json",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace existing outputs",
      "type": "boolean"
    },
    "split_seed": {
      "description": "required: the split seed (predeclared 3683)",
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
    "check": {
      "description": "v1 and v2 composite distributions (n, min, q1, median, q3, max) and per-title rows on the check split",
      "type": "object"
    },
    "convention": {
      "type": "string"
    },
    "counts": {
      "type": "object"
    },
    "gate": {
      "type": "string"
    },
    "profile_sha256": {
      "type": "string"
    },
    "profile_version": {
      "enum": [
        "industrial-v2"
      ],
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.profile_calibration/1"
      ],
      "type": "string"
    },
    "seed": {
      "type": "integer"
    },
    "split_sha256": {
      "type": "string"
    },
    "terms": {
      "description": "per v1 term: known, unknown, q1, median, q3, iqr, kept",
      "type": "object"
    },
    "written": {
      "type": "object"
    }
  },
  "required": [
    "schema",
    "profile_version",
    "profile_sha256",
    "split_sha256",
    "seed",
    "counts",
    "terms",
    "check",
    "convention"
  ],
  "type": "object"
}
```

## studio chart from-score

the addressed version's kept MG Chart text, unchanged or with an exact note and control delta proved against the score, or a refusal naming the first mismatch; read only; the same result as the MCP tool chart.from_score

- Side effect: read
- Needs: consent no, budget no, base revision optional, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio chart from-score --input {song} --json` -> exit 0: a song without an MG Chart source is refused (chart.project.no_source) with exit 0
- `studio chart from-score --input {song} --branch main --revision r_x --json` -> exit 2: --branch with --revision is studio.usage.snapshot

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "branch whose head is refreshed, default main",
      "maxLength": 256,
      "minLength": 1,
      "type": "string"
    },
    "revision": {
      "description": "revision id instead of a branch head",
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
    "counts": {
      "type": "object"
    },
    "delta": {
      "description": "present only when verdict is delta; mg.chart.delta/1: source_sha256, timing, notes (insert | delete | replace with old, new, trace, fan_out) and controls (with at, old, new)",
      "type": "object"
    },
    "diagnostics": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "dialect": {
      "type": "string"
    },
    "locks": {
      "type": "object"
    },
    "mismatch": {
      "description": "refused only: the first difference a delta cannot carry",
      "type": "string"
    },
    "other_changes": {
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "refusals": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "reproduces": {
      "type": "boolean"
    },
    "revision": {
      "description": "the version read",
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.chart.refresh/1"
      ],
      "type": "string"
    },
    "source_sha256": {
      "type": "string"
    },
    "text": {
      "description": "the kept MG Chart source, byte for byte",
      "type": "string"
    },
    "timing": {
      "type": "string"
    },
    "verdict": {
      "enum": [
        "unchanged",
        "delta",
        "refused"
      ],
      "type": "string"
    },
    "writer": {
      "type": "string"
    }
  },
  "required": [
    "schema",
    "verdict",
    "dialect",
    "timing",
    "writer",
    "source_sha256",
    "text",
    "reproduces",
    "refusals",
    "diagnostics",
    "locks",
    "other_changes",
    "counts"
  ],
  "type": "object"
}
```

## studio chart patch

stage one pattern or section block patch of the song's kept MG Chart source as a kept candidate, checked against its base, block, scope and fields; never applies; the same result as the MCP tool chart.patch

- Side effect: propose
- Needs: consent no, budget no, base revision required, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio chart patch --project {project} --json` -> exit 2: without --patch is studio.usage.chart
- `studio chart patch --patch {outdir}/none.json --project {project} --json` -> exit 3: a missing patch file is studio.io.chart

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "branch": {
      "description": "the branch (default: the patch's branch, else main)",
      "maxLength": 200,
      "minLength": 1,
      "type": "string"
    },
    "patch": {
      "description": "required: the patch JSON file: branch?, base_revision, source_sha256, block {kind PAT|SECTION, name}, old_block_sha256, new_block, scope {lanes, begin, end, placement?, iteration?}, fields",
      "maxLength": 4096,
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
    "block": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "candidate": {
      "description": "the kept candidate id; empty when none is kept",
      "type": "string"
    },
    "changes": {
      "type": "object"
    },
    "check": {
      "type": "object"
    },
    "preview": {
      "type": "object"
    },
    "refusals": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.chart.patch/1"
      ],
      "type": "string"
    },
    "scope": {
      "type": "object"
    },
    "verdict": {
      "enum": [
        "staged",
        "refused"
      ],
      "type": "string"
    }
  },
  "required": [
    "schema",
    "verdict",
    "refusals",
    "candidate",
    "block",
    "scope",
    "check",
    "changes",
    "preview"
  ],
  "type": "object"
}
```

## studio chart repair

repair the chart check errors of the song's kept MG Chart source, or revise named blocks (--revise, --block), over captured replies only (no provider): at most 2 attempts, one byte budget per run, every send recorded before it goes and an open send closed only by --close-uncertain; the last valid candidate kept; never applies

- Side effect: propose
- Needs: consent no, budget no, base revision optional, persistent project yes
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 7 (refused)
- Outcomes (`result.outcome`): `repaired`, `revised`, `attempts_used`, `no_progress`, `cancelled`, `uncertain`, `failed`, `budget`, `nothing_to_repair`, `refused`, `uncertain_closed`

Examples:

- `studio chart repair --project {project} --json` -> exit 2: without --replies is studio.usage.chart
- `studio chart repair --replies {outdir}/none.json --project {project} --json` -> exit 3: a missing replies file is studio.io.chart

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "block": {
      "description": "with --revise: one named block per option, PAT name or SECTION name",
      "items": {
        "maxLength": 200,
        "minLength": 5,
        "type": "string"
      },
      "maxItems": 4,
      "minItems": 1,
      "type": "array"
    },
    "branch": {
      "description": "the branch (default main)",
      "maxLength": 200,
      "minLength": 1,
      "type": "string"
    },
    "close_uncertain": {
      "description": "the person closes run RUN's open send (no outcome, or an uncertain or cancelled one); nothing is sent",
      "maxLength": 64,
      "minLength": 1,
      "type": "string"
    },
    "max_reply_bytes": {
      "description": "the run's reply byte budget (default 2 x 64 KiB)",
      "maximum": 4000000,
      "minimum": 1,
      "type": "integer"
    },
    "max_request_bytes": {
      "description": "the run's request byte budget (default 400000)",
      "maximum": 4000000,
      "minimum": 1,
      "type": "integer"
    },
    "replies": {
      "description": "required: captured replies {\"replies\": [{\"status\": ok|uncertain|failed|cancelled, \"text\"}]}, used in order; no provider is called",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "revise": {
      "description": "a revision: the person's instruction (1 to 4000 characters) for the blocks named by --block",
      "maxLength": 16000,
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
    "attempts": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "budget": {
      "description": "max, reserved and actual request and reply bytes of the run",
      "type": "object"
    },
    "candidate": {
      "description": "the kept candidate id; empty when none is kept",
      "type": "string"
    },
    "closed": {
      "description": "with --close-uncertain: the run/attempt sends closed",
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "errors": {
      "type": "object"
    },
    "kind": {
      "enum": [
        "repair",
        "revision"
      ],
      "type": "string"
    },
    "outcome": {
      "enum": [
        "repaired",
        "revised",
        "attempts_used",
        "no_progress",
        "cancelled",
        "uncertain",
        "failed",
        "budget",
        "nothing_to_repair",
        "refused",
        "uncertain_closed"
      ],
      "type": "string"
    },
    "refusals": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "run": {
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.chart.repair/1"
      ],
      "type": "string"
    }
  },
  "required": [
    "schema",
    "outcome"
  ],
  "type": "object"
}
```

## studio chart check-corpus

run chart check over one or more corpus manifests, raw reply and effective source apart, with totals per dialect, industrial 001-014 and raw_from=source apart

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 7 (refused)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio chart check-corpus {outdir}/manifest.tsv --json` -> exit 2: without --out is studio.usage.chart
- `studio chart check-corpus {outdir}/none.tsv --out {outdir}/check.tsv --json` -> exit 3: a missing manifest is studio.io.chart

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "one or more manifests written by studio chart manifest",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 16,
      "minItems": 1,
      "type": "array"
    },
    "out": {
      "description": "required: the check table to write",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing --out file",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "marks_notes": {
      "description": "MG-4187, only when there are any: raw and source, the notes of MG-4187 and MG-4221 on CHART 1 charts, which raw_notes and source_notes of the table leave out",
      "type": "object"
    },
    "rules": {
      "description": "the one check rules id every row used; rows of one chart version with different ids: its filled id; rows of several chart versions: mixed",
      "type": "string"
    },
    "rules_used": {
      "description": "only when the rows are of several chart versions: every id that occurs, oldest first",
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.chart.check-corpus/1"
      ],
      "type": "string"
    },
    "table": {
      "type": "string"
    },
    "timing": {
      "type": "string"
    },
    "totals": {
      "description": "industrial, industrial-001-014, industrial-015-200, funk, raw_from=source, all: songs, raw and source checked and accepted, raw_equals_source, error codes by songs",
      "type": "object"
    },
    "written": {
      "type": "object"
    }
  },
  "required": [
    "schema",
    "rules",
    "timing",
    "totals",
    "table"
  ],
  "type": "object"
}
```

## studio proof-d record

build the proof D live record from a project's Claude Code call records and the proof budget (hashes only); outcome ok | mismatch | over_cap

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 7 (refused)
- Outcomes (`result.outcome`): `ok`, `mismatch`, `over_cap`

Examples:

- `studio proof-d record {outdir} --json` -> exit 2: without --run is studio.usage.proofd
- `studio proof-d record {outdir} --run r1 --budget {outdir}/b.jsonl --json` -> exit 7: a project without call records is studio.refused.proofd.no_audit

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the project folder whose provider/claude-cli call records are read",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "budget": {
      "description": "required: the studio's proof-budget.jsonl",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "out": {
      "description": "the folder that receives <run>/record.json (default out/proof-d)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "outcomes": {
      "description": "optional verb outcomes, one JSON object per line",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing record.json",
      "type": "boolean"
    },
    "run": {
      "description": "required: the run id (one folder name)",
      "maxLength": 128,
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
    "attempts": {
      "minimum": 0,
      "type": "integer"
    },
    "budget_total": {
      "minimum": 0,
      "type": "integer"
    },
    "d_sends": {
      "minimum": 0,
      "type": "integer"
    },
    "outcome": {
      "enum": [
        "ok",
        "mismatch",
        "over_cap"
      ],
      "type": "string"
    },
    "over_cap": {
      "type": "boolean"
    },
    "schema": {
      "enum": [
        "mg.proofd.record/1"
      ],
      "type": "string"
    },
    "stop_rule": {
      "description": "the first refusal that stops the protocol, or none",
      "type": "string"
    },
    "summary": {
      "type": "string"
    },
    "written": {
      "type": "object"
    }
  },
  "required": [
    "schema",
    "outcome",
    "attempts",
    "d_sends",
    "budget_total",
    "over_cap",
    "summary"
  ],
  "type": "object"
}
```

## studio audibility plan

check the operator permit and pinned setup, then write the REAPER probe jobs of a cell list (MG-3608)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `planned`

Examples:

- `studio audibility plan {outdir}/cells.json --json` -> exit 2: without --template and --permit is studio.usage.audibility

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the cell list (mg.audibility.cells/1)",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "kit": {
      "description": "required: the kit folder (fx-funk2.tsv, kset.tsv, levels.tsv)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "mix": {
      "description": "required: one folder per title with gain.tsv, lowcut.tsv, fxset.tsv, delay.txt",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "permit": {
      "description": "required: the operator permit; its sha256 must be in MG_AUDIBILITY_PERMIT",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "root": {
      "description": "required: the working root (MG_ROOT), never inside build/funk-coordination",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "template": {
      "description": "required: the pinned REAPER template project (.RPP)",
      "maxLength": 4096,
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
    "cells": {
      "minimum": 1,
      "type": "integer"
    },
    "dry_run": {
      "type": "boolean"
    },
    "fx_state_sha256": {
      "type": "string"
    },
    "outcome": {
      "enum": [
        "planned"
      ],
      "type": "string"
    },
    "permit_sha256": {
      "type": "string"
    },
    "template_sha256": {
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "cells",
    "template_sha256",
    "fx_state_sha256",
    "permit_sha256"
  ],
  "type": "object"
}
```

## studio audibility probe-cells

list probe cells of existing notes at any velocity 1..127, with a control velocity (MG-3608)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `listed`

Examples:

- `studio audibility probe-cells {outdir}/probes.json --json` -> exit 2: without --cells is studio.usage.audibility

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the probe list (mg.audibility.probes/1)",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 1,
      "type": "array"
    },
    "cells": {
      "description": "required: where the cell list is written",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing --cells file",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "cells": {
      "minimum": 1,
      "type": "integer"
    },
    "outcome": {
      "enum": [
        "listed"
      ],
      "type": "string"
    },
    "probes": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "written": {
      "type": "object"
    }
  },
  "required": [
    "outcome",
    "cells",
    "probes"
  ],
  "type": "object"
}
```

## studio audibility receipt

turn each rendered probe measurement into one immutable receipt: pass, fail or unavailable (MG-3608)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `receipted`

Examples:

- `studio audibility receipt --json` -> exit 2: without --root is studio.usage.audibility

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "legacy": {
      "description": "MG-3608 amendment 002: read an mg.calibration-evidence events.tsv export instead of jobs/ and judge each row as recorded evidence (never accepted by check); the export is only read",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "receipts": {
      "description": "receipt folder (default <root>/receipts)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "rendered": {
      "description": "with --legacy: seconds the calibration rendered after each attack (the export does not record it)",
      "maximum": 3600,
      "minimum": 0,
      "type": "number"
    },
    "root": {
      "description": "required: the working root holding jobs/<cell>/cell.json and measurement.json",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "rows": {
      "description": "with --legacy: keep only these rows, title:written[:velocity] separated by commas",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "rule": {
      "description": "a mg.audibility.rule/2 file replacing the default pass rule (owner decision 110)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "script": {
      "description": "the probe Lua that rendered, for measurements naming no render.script_path; the tool hashes it into pins.probe_script_sha256 and a script other than this build's audibility_probe.lua makes the cell unavailable",
      "maxLength": 4096,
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
    "created": {
      "minimum": 0,
      "type": "integer"
    },
    "fail": {
      "minimum": 0,
      "type": "integer"
    },
    "outcome": {
      "enum": [
        "receipted"
      ],
      "type": "string"
    },
    "pass": {
      "minimum": 0,
      "type": "integer"
    },
    "receipts": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "rule": {
      "type": "object"
    },
    "unavailable": {
      "minimum": 0,
      "type": "integer"
    }
  },
  "required": [
    "outcome",
    "pass",
    "fail",
    "unavailable",
    "created",
    "rule",
    "receipts"
  ],
  "type": "object"
}
```

## studio audibility check

refuse a candidate whose new low velocities lack a passing receipt on the same template (MG-3608)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 7 (refused)
- Outcomes (`result.outcome`): `ok`, `refused`

Examples:

- `studio audibility check {song} --json` -> exit 2: without --parent, --setup and --receipts is studio.usage.audibility

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the candidate MIDI file (not with --keys)",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 1,
      "minItems": 0,
      "type": "array"
    },
    "cells": {
      "description": "write the cell list of every new low velocity here",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "keys": {
      "description": "mg.audibility.keys/1 key cells (title, track, key, velocity and their context: mix_sha256, shift, cc7, cc11, keyswitch, optional gate_ticks within +-1 tick): is there a passing receipt for exactly each key cell in that context (owner decisions 140 and 141)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "overwrite": {
      "description": "replace an existing --cells file",
      "type": "boolean"
    },
    "parent": {
      "description": "required: the parent MIDI whose per-key minimum velocities are the old floor",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "receipts": {
      "description": "required: the receipt folder",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "setup": {
      "description": "required: mg.audibility.setup/1 (template, title, mix_sha256, lanes)",
      "maxLength": 4096,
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
    "cells": {
      "minimum": 0,
      "type": "integer"
    },
    "invalid_receipts": {
      "minimum": 0,
      "type": "integer"
    },
    "keys": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "new_low_notes": {
      "minimum": 0,
      "type": "integer"
    },
    "notes": {
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "outcome": {
      "enum": [
        "ok",
        "refused"
      ],
      "type": "string"
    },
    "proven": {
      "minimum": 0,
      "type": "integer"
    },
    "refused": {
      "minimum": 0,
      "type": "integer"
    },
    "written": {
      "type": "object"
    }
  },
  "required": [
    "outcome",
    "new_low_notes",
    "proven",
    "refused",
    "cells",
    "invalid_receipts",
    "notes"
  ],
  "type": "object"
}
```

## studio sound check

decisions 140 and 141 in the product: newly silent, unknown or unresolved notes against a kit key map, and notes shorter than O's lane minimum (MG-3678)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 7 (refused)
- Outcomes (`result.outcome`): `pass`, `fail`, `pending`

Examples:

- `studio sound check --json` -> exit 2: without a candidate is studio.usage.sound

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "args": {
      "description": "the candidate MIDI, then (relative mode) the chain from O up to but not including the parent, O first",
      "items": {
        "maxLength": 4096,
        "minLength": 1,
        "type": "string"
      },
      "maxItems": 64,
      "minItems": 1,
      "type": "array"
    },
    "enforce": {
      "description": "refuse (exit 7) a fail or pending status",
      "type": "boolean"
    },
    "keymap": {
      "description": "the render setup's kit key map (mg.kit.keymap/1); without it the status is pending, never pass",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "keymap_profile": {
      "description": "MG-3685: the pinned key map of a genre profile (industrial: kit full5, the album-1 render kit), instead of --keymap",
      "enum": [
        "industrial"
      ],
      "type": "string"
    },
    "original": {
      "description": "O, the original MIDI (relative mode)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "parent": {
      "description": "the real parent MIDI (relative mode, decisions 140 and 141); without it each note's own key state is checked (absolute mode)",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "proven": {
      "description": "cells an MG-3608 receipt proves audible: [{track, key, velocity, cc7, cc11, gate_ticks}]",
      "maxLength": 4096,
      "minLength": 1,
      "type": "string"
    },
    "report_only": {
      "description": "mark the sections non-blocking (diagnostics); counts and status unchanged",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "keymap_profile": {
      "type": "string"
    },
    "lengths": {
      "type": "object"
    },
    "mode": {
      "enum": [
        "relative",
        "absolute"
      ],
      "type": "string"
    },
    "outcome": {
      "enum": [
        "pass",
        "fail",
        "pending"
      ],
      "type": "string"
    },
    "reason": {
      "type": "string"
    },
    "report_only": {
      "type": "boolean"
    },
    "schema": {
      "enum": [
        "mg.sound.check/1"
      ],
      "type": "string"
    },
    "status": {
      "enum": [
        "pass",
        "fail",
        "pending"
      ],
      "type": "string"
    }
  },
  "required": [
    "outcome",
    "schema",
    "status",
    "mode",
    "report_only"
  ],
  "type": "object"
}
```

## studio stats describe

registered constants and validated method ids of the experiment statistics module (no song needed)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio stats describe --json` -> exit 0: registered constants and validated method ids of the statistics module
- `studio stats describe extra --json` -> exit 2: an extra word is a usage error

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
    "constants": {
      "description": "every registered constant of the statistics module under its stats.py name (one source, research B1)",
      "type": "object"
    },
    "generators": {
      "properties": {
        "bootstrap": {
          "type": "string"
        },
        "power_permutation_multiverse": {
          "type": "string"
        }
      },
      "required": [
        "bootstrap",
        "power_permutation_multiverse"
      ],
      "type": "object"
    },
    "schema": {
      "enum": [
        "mg.stats.describe/1"
      ],
      "type": "string"
    },
    "source": {
      "type": "string"
    },
    "tolerance": {
      "properties": {
        "closed": {
          "type": "number"
        },
        "resampled": {
          "type": "number"
        }
      },
      "required": [
        "closed",
        "resampled"
      ],
      "type": "object"
    },
    "validated_methods": {
      "description": "validated method id -> stats.py function (VALIDATED_METHODS)",
      "type": "object"
    }
  },
  "required": [
    "schema",
    "source",
    "constants",
    "validated_methods",
    "tolerance",
    "generators"
  ],
  "type": "object"
}
```

## studio stats paired

paired tests (Wilcoxon, sign, permutation), Hodges-Lehmann, MDE and TOST equal to stats.py (no song needed)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio stats paired --params {"diffs": [0.4, -0.1, 0.7, 0.2, 0.0, 0.5]} --json` -> exit 0: Wilcoxon signed-rank test of paired differences
- `studio stats paired --params {"diffs": [0.4, -0.1, 0.7], "test": "ttest"} --json` -> exit 2: an unknown test is refused

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "alpha": {
      "description": "open interval (0, 1)",
      "maximum": 1,
      "minimum": 0,
      "type": "number"
    },
    "alternative": {
      "enum": [
        "two-sided",
        "greater",
        "less"
      ],
      "type": "string"
    },
    "clusters": {
      "description": "differences per cluster; tests use them flattened, hl the cluster bootstrap (inline entries are numbers; a --data file may also hold null or non-numeric entries, dropped as stats.py _finite)",
      "items": {
        "items": {
          "type": "number"
        },
        "type": "array"
      },
      "type": "array"
    },
    "data": {
      "description": "JSON object file with the same params; its keys fill the ones not given inline",
      "type": "string"
    },
    "diffs": {
      "description": "paired differences (inline entries are numbers; a --data file may also hold null or non-numeric entries, dropped as stats.py _finite)",
      "items": {
        "type": "number"
      },
      "type": "array"
    },
    "hl": {
      "type": "boolean"
    },
    "level": {
      "description": "open interval (0, 1)",
      "maximum": 1,
      "minimum": 0,
      "type": "number"
    },
    "mde_power": {
      "description": "open interval (0, 1)",
      "maximum": 1,
      "minimum": 0,
      "type": "number"
    },
    "reps": {
      "minimum": 1,
      "type": "integer"
    },
    "resamples": {
      "minimum": 1,
      "type": "integer"
    },
    "seed": {
      "minimum": 0,
      "type": "integer"
    },
    "test": {
      "enum": [
        "wilcoxon",
        "sign",
        "permutation"
      ],
      "type": "string"
    },
    "tost_margin": {
      "description": "a positive number (0 is refused)",
      "minimum": 0,
      "type": "number"
    },
    "zero_method": {
      "enum": [
        "wilcox",
        "pratt",
        "drop"
      ],
      "type": "string"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "Keys outside the schema subset: p_two_sided, p_greater, p_less, p (always present; each a number, or null when not estimable; p_greater and p_less are null for the permutation test), rank_biserial (MG-1919: zero_method other than pratt, and the permutation test; the rank-biserial correlation [W+ - W-] / [W+ + W-] over the non-zero differences with mid-ranks; a number, or null when W+ + W- = 0), rank_biserial_pratt (zero_method pratt; exactly one of the two keys is present).",
  "properties": {
    "alternative": {
      "type": "string"
    },
    "estimable": {
      "type": "boolean"
    },
    "hl": {
      "description": "stats.py hodges_lehmann row",
      "type": "object"
    },
    "mde": {
      "description": "MDE of the one-sided Wilcoxon test (value, reached, note, n, target, alpha, reps, seed, bound, tol)",
      "type": "object"
    },
    "method": {
      "description": "validated method id (wilcoxon_signed_rank_exact, sign_test, permutation_test)",
      "type": "string"
    },
    "n": {
      "type": "integer"
    },
    "overrides": {
      "description": "registered constants given another value: {NAME: {registered, given}}",
      "type": "object"
    },
    "pairs": {
      "type": "integer"
    },
    "reason": {
      "description": "why the input is not estimable (no units; no non-zero differences)",
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.stats.paired/1"
      ],
      "type": "string"
    },
    "test": {
      "enum": [
        "wilcoxon",
        "sign",
        "permutation"
      ],
      "type": "string"
    },
    "test_result": {
      "description": "the full stats.py output of the test",
      "type": "object"
    },
    "tost": {
      "description": "stats.py tost_paired row",
      "type": "object"
    },
    "zero_method": {
      "type": "string"
    },
    "zeros": {
      "type": "integer"
    }
  },
  "required": [
    "schema",
    "test",
    "method",
    "alternative",
    "n",
    "pairs",
    "zeros",
    "test_result",
    "estimable"
  ],
  "type": "object"
}
```

## studio stats proportion

Wilson, Clopper-Pearson, exact binomial, rule of three, McNemar, Fisher, Newcombe and binomial MDE equal to stats.py (no song needed)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio stats proportion --params {"k": 3, "n": 20} --json` -> exit 0: Wilson and Clopper-Pearson intervals, exact binomial test and rule of three of 3 in 20
- `studio stats proportion --params {"k": 3} --json` -> exit 2: a count form needs all its counts

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "a": {
      "description": "paired table: both arms succeed",
      "minimum": 0,
      "type": "integer"
    },
    "alpha": {
      "description": "open interval (0, 1); single form: MDE level (default 0.05)",
      "maximum": 1,
      "minimum": 0,
      "type": "number"
    },
    "alternative": {
      "enum": [
        "two-sided",
        "greater",
        "less"
      ],
      "type": "string"
    },
    "b": {
      "description": "paired table: arm 1 only",
      "minimum": 0,
      "type": "integer"
    },
    "c": {
      "description": "paired table: arm 2 only",
      "minimum": 0,
      "type": "integer"
    },
    "d": {
      "description": "paired table: neither",
      "minimum": 0,
      "type": "integer"
    },
    "data": {
      "description": "JSON object file with the same params; its keys fill the ones not given inline",
      "type": "string"
    },
    "k": {
      "description": "single form: successes",
      "maximum": 10000,
      "minimum": 0,
      "type": "integer"
    },
    "k1": {
      "minimum": 0,
      "type": "integer"
    },
    "k2": {
      "minimum": 0,
      "type": "integer"
    },
    "level": {
      "description": "open interval (0, 1)",
      "maximum": 1,
      "minimum": 0,
      "type": "number"
    },
    "mde_power": {
      "description": "open interval (0, 1); single form: binomial MDE at this power",
      "maximum": 1,
      "minimum": 0,
      "type": "number"
    },
    "n": {
      "description": "single form: trials",
      "maximum": 10000,
      "minimum": 0,
      "type": "integer"
    },
    "n1": {
      "minimum": 0,
      "type": "integer"
    },
    "n2": {
      "minimum": 0,
      "type": "integer"
    },
    "newcombe_method": {
      "description": "paired form: Newcombe 1998 paired interval method, 8 (default, plain phi) or 10 (corrected phi)",
      "enum": [
        8,
        10
      ],
      "type": "integer"
    },
    "p0": {
      "description": "single form: null rate of the binomial test (default 0.5)",
      "maximum": 1,
      "minimum": 0,
      "type": "number"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "Keys outside the schema subset: p, reason (always present), estimate, wilson, clopper_pearson (single form). p is the p of the chosen alternative from the form's test (binomial, McNemar, Fisher), or null; reason is null, or why the input is not estimable (no trials; no pairs; an arm is empty); estimate is k / n or null; wilson and clopper_pearson are the stats.py [low, high] intervals, [null, null] with no trials.",
  "properties": {
    "a": {
      "type": "integer"
    },
    "alternative": {
      "type": "string"
    },
    "b": {
      "type": "integer"
    },
    "binomial": {
      "description": "stats.py binomial_exact output",
      "type": "object"
    },
    "c": {
      "type": "integer"
    },
    "d": {
      "type": "integer"
    },
    "estimable": {
      "type": "boolean"
    },
    "fisher": {
      "description": "stats.py fisher_exact output",
      "type": "object"
    },
    "form": {
      "enum": [
        "single",
        "paired",
        "independent"
      ],
      "type": "string"
    },
    "k": {
      "type": "integer"
    },
    "k1": {
      "type": "integer"
    },
    "k2": {
      "type": "integer"
    },
    "level": {
      "type": "number"
    },
    "mcnemar": {
      "description": "stats.py mcnemar_exact {p, p_two_sided, p_greater, p_less, b, c, n_discordant}",
      "type": "object"
    },
    "mde": {
      "description": "binomial MDE {value, power, alpha, p0, n, note}",
      "type": "object"
    },
    "n": {
      "type": "integer"
    },
    "n1": {
      "type": "integer"
    },
    "n2": {
      "type": "integer"
    },
    "odds_ratio": {
      "description": "stats.py mcnemar_odds_ratio row",
      "type": "object"
    },
    "overrides": {
      "description": "registered constants given another value: {NAME: {registered, given}}",
      "type": "object"
    },
    "p0": {
      "type": "number"
    },
    "risk_difference": {
      "description": "stats.py risk_difference (independent) or paired row: paired_risk_difference (Newcombe method 8, default) or paired_risk_difference_m10 (newcombe_method 10)",
      "type": "object"
    },
    "rule_of_three": {
      "description": "stats.py rule_of_three output",
      "type": "object"
    },
    "schema": {
      "enum": [
        "mg.stats.proportion/1"
      ],
      "type": "string"
    }
  },
  "required": [
    "schema",
    "form",
    "alternative",
    "level",
    "estimable",
    "overrides"
  ],
  "type": "object"
}
```

## studio stats association

Spearman, Kendall, ICC(1), AUC, Cliff's delta, kappa, cluster mean t, correlation matrix, effective number and MTMM equal to stats.py (no song needed)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio stats association --params {"method": "spearman", "x": [1, 2, 3, 4], "y": [2, 1, 4, 3]} --json` -> exit 0: Spearman rho of four pairs
- `studio stats association --params {"method": "pearsonish"} --json` -> exit 2: an unknown method is refused

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "ci": {
      "type": "boolean"
    },
    "clusters": {
      "description": "cluster_mean_t: values per cluster (inline entries are numbers; a --data file may also hold null or non-numeric entries, dropped as stats.py _finite)",
      "items": {
        "items": {
          "type": "number"
        },
        "type": "array"
      },
      "type": "array"
    },
    "data": {
      "description": "JSON object file with the same params; its keys fill the ones not given inline",
      "type": "string"
    },
    "effective_number": {
      "type": "boolean"
    },
    "groups": {
      "description": "icc: values per cluster (inline entries are numbers; a --data file may also hold null or non-numeric entries, dropped as stats.py _finite)",
      "items": {
        "items": {
          "type": "number"
        },
        "type": "array"
      },
      "type": "array"
    },
    "high": {
      "description": "auc/cliff (inline entries are numbers; a --data file may also hold null or non-numeric entries, dropped as stats.py _finite)",
      "items": {
        "type": "number"
      },
      "type": "array"
    },
    "interval": {
      "description": "spearman/kendall: bootstrap row",
      "type": "boolean"
    },
    "level": {
      "description": "open interval (0, 1)",
      "maximum": 1,
      "minimum": 0,
      "type": "number"
    },
    "low": {
      "description": "auc/cliff (inline entries are numbers; a --data file may also hold null or non-numeric entries, dropped as stats.py _finite)",
      "items": {
        "type": "number"
      },
      "type": "array"
    },
    "max_unknown": {
      "maximum": 1,
      "minimum": 0,
      "type": "number"
    },
    "method": {
      "enum": [
        "spearman",
        "kendall",
        "icc",
        "auc",
        "cliff",
        "kappa",
        "cluster_mean_t",
        "matrix",
        "mtmm"
      ],
      "type": "string"
    },
    "methods": {
      "type": "object"
    },
    "min_abs_rho": {
      "maximum": 1,
      "minimum": 0,
      "type": "number"
    },
    "mu": {
      "type": "number"
    },
    "pair_clusters": {
      "description": "spearman/kendall: per cluster, a list of [x, y] pairs (stats.py clusters=)",
      "items": {
        "items": {
          "items": {
            "type": "number"
          },
          "type": "array"
        },
        "type": "array"
      },
      "type": "array"
    },
    "pearson": {
      "type": "boolean"
    },
    "rater1": {
      "description": "kappa labels; integer labels are given in a --data file (all strings or all integers)",
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "rater2": {
      "description": "kappa labels, as rater1",
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "records": {
      "description": "[{song, metric, value}] averaged per song (stats.py song_means)",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "resamples": {
      "minimum": 1,
      "type": "integer"
    },
    "seed": {
      "minimum": 0,
      "type": "integer"
    },
    "songs": {
      "description": "auc/cliff: one [high_values, low_values] pair per song (known groups)",
      "items": {
        "items": {
          "items": {
            "type": "number"
          },
          "type": "array"
        },
        "type": "array"
      },
      "type": "array"
    },
    "table": {
      "description": "{metric: {song: number or null}}",
      "type": "object"
    },
    "traits": {
      "type": "object"
    },
    "x": {
      "items": {
        "type": "number"
      },
      "type": "array"
    },
    "y": {
      "items": {
        "type": "number"
      },
      "type": "array"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "Keys outside the schema subset: estimate (spearman, kendall_tau_b, auc_mann_whitney or cliffs_delta value; a number, or null when undefined), linkage (stats.py average_linkage merges [members_a, members_b, height]).",
  "properties": {
    "clusters": {
      "description": "stats.py clusters_at",
      "items": {
        "items": {
          "type": "string"
        },
        "type": "array"
      },
      "type": "array"
    },
    "effective_number": {
      "description": "stats.py effective_number",
      "type": "object"
    },
    "effective_number_ci": {
      "description": "stats.py effective_number_ci row",
      "type": "object"
    },
    "kappa": {
      "description": "stats.py cohen_kappa",
      "type": "object"
    },
    "known_groups": {
      "description": "stats.py known_groups",
      "type": "object"
    },
    "matrix": {
      "description": "stats.py correlation_matrix",
      "type": "object"
    },
    "method": {
      "type": "string"
    },
    "mtmm": {
      "description": "stats.py mtmm",
      "type": "object"
    },
    "n": {
      "description": "number of (x, y) pairs",
      "type": "integer"
    },
    "overrides": {
      "description": "registered constants given another value: {NAME: {registered, given}}",
      "type": "object"
    },
    "row": {
      "description": "stats.py spearman_row, kendall_row or icc1 row",
      "type": "object"
    },
    "schema": {
      "enum": [
        "mg.stats.association/1"
      ],
      "type": "string"
    },
    "test": {
      "description": "stats.py cluster_mean_t",
      "type": "object"
    }
  },
  "required": [
    "schema",
    "method",
    "overrides"
  ],
  "type": "object"
}
```

## studio stats adjust

Holm per confirmatory family and BH per exploratory family of a multiplicity registry, or Holm/BH over a p list, equal to stats.py (no song needed)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio stats adjust --params {"correction": "holm", "p": [0.01, 0.04, 0.03]} --json` -> exit 0: Holm over three p values
- `studio stats adjust --params {"correction": "bonferroni", "p": [0.1]} --json` -> exit 2: an unknown correction is refused

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "alpha": {
      "description": "open interval (0, 1); holm, default 0.05",
      "maximum": 1,
      "minimum": 0,
      "type": "number"
    },
    "correction": {
      "description": "list form",
      "enum": [
        "holm",
        "bh"
      ],
      "type": "string"
    },
    "data": {
      "description": "JSON object file with the same params; its keys fill the ones not given inline",
      "type": "string"
    },
    "ids": {
      "description": "list form row ids (default: integer index)",
      "items": {
        "type": "string"
      },
      "type": "array"
    },
    "p": {
      "description": "list form: raw p values (null marks a test not run; give null entries in a --data file)",
      "items": {
        "type": "number"
      },
      "type": "array"
    },
    "p_file": {
      "description": "registry form: JSON file {key: number or null} of raw p values (read only)",
      "type": "string"
    },
    "p_map": {
      "description": "registry form: raw p values inline {key: number or null}",
      "type": "object"
    },
    "q": {
      "description": "open interval (0, 1); bh, default 0.05",
      "maximum": 1,
      "minimum": 0,
      "type": "number"
    },
    "registry": {
      "description": "multiplicity registry file (read, never written); registry form",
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
    "families": {
      "description": "stats.py adjust_families: {family: {kind, correction, rows}}",
      "type": "object"
    },
    "form": {
      "enum": [
        "registry",
        "list"
      ],
      "type": "string"
    },
    "rows": {
      "description": "stats.py holm or bh rows: {id, p, run, adjusted_p, rejected}",
      "items": {
        "type": "object"
      },
      "type": "array"
    },
    "schema": {
      "enum": [
        "mg.stats.adjust/1"
      ],
      "type": "string"
    }
  },
  "required": [
    "schema",
    "form"
  ],
  "type": "object"
}
```

## studio stats bootstrap

Percentile, cluster and BCa bootstrap intervals of the mean or median equal to stats.py (no song needed)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio stats bootstrap --params {"method": "percentile", "units": [1, 2, 3, 4]} --resamples 200 --json` -> exit 0: percentile interval of the mean over 200 resamples
- `studio stats bootstrap --params {"method": "percentile", "clusters": [[1]]} --json` -> exit 2: percentile takes units

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "clusters": {
      "description": "cluster, bca",
      "items": {
        "items": {
          "type": "number"
        },
        "type": "array"
      },
      "type": "array"
    },
    "data": {
      "description": "JSON object file with the same params; its keys fill the ones not given inline",
      "type": "string"
    },
    "effect": {
      "description": "row label, default statistic",
      "type": "string"
    },
    "level": {
      "description": "open interval (0, 1)",
      "maximum": 1,
      "minimum": 0,
      "type": "number"
    },
    "method": {
      "enum": [
        "percentile",
        "cluster",
        "bca"
      ],
      "type": "string"
    },
    "resamples": {
      "minimum": 1,
      "type": "integer"
    },
    "seed": {
      "minimum": 0,
      "type": "integer"
    },
    "statistic": {
      "enum": [
        "mean",
        "median"
      ],
      "type": "string"
    },
    "units": {
      "description": "percentile, bca",
      "items": {
        "type": "number"
      },
      "type": "array"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "properties": {
    "method": {
      "type": "string"
    },
    "overrides": {
      "description": "registered constants given another value: {NAME: {registered, given}}",
      "type": "object"
    },
    "row": {
      "description": "stats.py percentile_bootstrap_ci, cluster_bootstrap_ci or bca_ci row",
      "type": "object"
    },
    "schema": {
      "enum": [
        "mg.stats.bootstrap/1"
      ],
      "type": "string"
    },
    "statistic": {
      "type": "string"
    }
  },
  "required": [
    "schema",
    "method",
    "statistic",
    "row",
    "overrides"
  ],
  "type": "object"
}
```

## studio stats power

power, MDE, design analysis and entry sizing equal to stats.py size_entry and freeze_problem (no song needed)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio stats power --params {"design": {"test": "retrodesign", "true_effect": 0.2, "se": 0.1}} --json` -> exit 0: Gelman-Carlin power, type S and type M of a design
- `studio stats power --params {"units_text": "n = 24 songs, Wilcoxon signed-rank, one-sided alpha 0.05, d 0.6", "searches": false} --reps 2000 --json` -> exit 0: sizes an entry's units text as the freeze gate does
- `studio stats power --params {"design": {"test": "ttest", "n": 3}} --json` -> exit 2: an unknown design test is refused
- `studio stats power --entry E-x --experiments {outdir}/experiments.md --json` -> exit 2: an entry id that is not E-NN is refused
- `studio stats power --entry E02 --json` -> exit 2: the entry form without --experiments is studio.usage.input_missing

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "data": {
      "description": "JSON object file with the same params; its keys fill the ones not given inline",
      "type": "string"
    },
    "design": {
      "description": "design form: {test, ...arguments}; tests wilcoxon and sign (n, effect, alpha 0.05, search false), mcnemar (n, p_b, p_c, alpha 0.05, alternative greater|less|two-sided, search false), tost (n, margin, effect 0.0, sd 1.0, alpha 0.05), binomial_less (n, p1, p0, alpha 0.05), binomial_mde (n >= 0, p0, alpha 0.05, power 0.8), wilson_halfwidth (n, p, z 1.959963984540054), newcombe_halfwidth (n1, p1, n2, p2, z), spearman_halfwidth (n, rho, level 0.95), retrodesign (true_effect, se, alpha 0.05), design_effect (cluster_size, icc 0.3), effective_n (units, cluster_size 1, icc 0.3)",
      "type": "object"
    },
    "entry": {
      "description": "entry form (--entry): an experiment id such as E02, E2 or E-02",
      "type": "string"
    },
    "experiments": {
      "description": "entry form only, required there (--experiments FILE): the experiments table (read only)",
      "type": "string"
    },
    "reps": {
      "description": "simulation replications, default 10000 (POWER_REPS); entry, units and the wilcoxon/sign designs",
      "minimum": 1,
      "type": "integer"
    },
    "searches": {
      "description": "entry and units forms: also search the n for power 0.8 and the MDE, default true",
      "type": "boolean"
    },
    "seed": {
      "description": "simulation seed, default 20261203 (POWER_SEED); entry, units and the wilcoxon/sign designs",
      "minimum": 0,
      "type": "integer"
    },
    "units_text": {
      "description": "units form: the text of an entry's 'Units, sample size and power or precision' field",
      "type": "string"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "Keys outside the schema subset: freeze_problem (entry and units forms; the stats.py freeze_problem refusal text, or null), n_for_power (design form; the smallest n with power 0.8 or more, or null when not searched or not reached), mde (design form; the minimum detectable effect, or null when not searched, not reached or McNemar).",
  "properties": {
    "entry": {
      "description": "entry form: the normalized id (E + at least two digits)",
      "type": "string"
    },
    "form": {
      "enum": [
        "entry",
        "units",
        "design"
      ],
      "type": "string"
    },
    "overrides": {
      "description": "registered constants given another value: {NAME: {registered, given}}",
      "type": "object"
    },
    "row": {
      "description": "design form: the stats.py function result ({value: x} for functions returning a number; NaN and infinities as null)",
      "type": "object"
    },
    "schema": {
      "enum": [
        "mg.stats.power/1"
      ],
      "type": "string"
    },
    "sizing": {
      "description": "entry and units forms: stats.py size_entry(text, reps, seed, searches), None as null",
      "type": "object"
    },
    "test": {
      "description": "design form: the design test",
      "type": "string"
    }
  },
  "required": [
    "schema",
    "form",
    "overrides"
  ],
  "type": "object"
}
```

## studio stats multiverse

specification curve and SVG of a frozen primary from its raw table, equal to stats.py (no song needed; writes no file)

- Side effect: read
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio stats multiverse --json` -> exit 2: the raw table and a declaration are required
- `studio stats multiverse --params {"declaration": {}} --json` -> exit 2: --raw FILE is required

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "data": {
      "description": "JSON object file with the same params; its keys fill the ones not given inline",
      "type": "string"
    },
    "declaration": {
      "description": "inline mg.multiverse.declaration/1 (or --declaration FILE)",
      "type": "object"
    },
    "declaration_file": {
      "description": "--declaration FILE: the declaration as JSON (read only)",
      "type": "string"
    },
    "frozen_estimate": {
      "description": "frozen estimate when the declaration has none (equal to the declared one when both are given)",
      "type": "number"
    },
    "manifest": {
      "description": "--manifest FILE: the source run's manifest.json; raw_tables['raw.json'] must list the raw table's sha256 (read only)",
      "type": "string"
    },
    "raw": {
      "description": "--raw FILE (required): the mg.multiverse.raw/1 raw table; its bytes must hash to the declaration's raw_sha256 (read only)",
      "type": "string"
    },
    "result": {
      "description": "--result FILE: the source run's result.json; its numeric primary.estimate is the frozen estimate (read only)",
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
    "curve": {
      "description": "stats.py specification_curve: mg.multiverse.curve/1 (estimates, intervals and p values are numbers or null; NaN and infinities as null)",
      "type": "object"
    },
    "overrides": {
      "description": "registered constants given another value: {NAME: {registered, given}}",
      "type": "object"
    },
    "raw_sha256": {
      "description": "sha256 of the raw table bytes (checked against the declaration and the manifest)",
      "type": "string"
    },
    "schema": {
      "enum": [
        "mg.stats.multiverse/1"
      ],
      "type": "string"
    },
    "svg": {
      "description": "stats.py curve_svg(curve), byte for byte",
      "type": "string"
    },
    "svg_sha256": {
      "type": "string"
    }
  },
  "required": [
    "schema",
    "curve",
    "svg",
    "svg_sha256",
    "raw_sha256",
    "overrides"
  ],
  "type": "object"
}
```

## studio stats validate

validate every stats method id against its reference file with the C++ functions and write the re-bound document (no song needed)

- Side effect: write
- Needs: consent no, budget no, base revision none, persistent project no
- Exit codes: 0 (ok) 1 (internal) 2 (usage)
- Outcomes (`result.outcome`): none (no verdict field)

Examples:

- `studio stats validate --reference-dir {outdir}/no-such-folder --json` -> exit 2: an unreadable reference folder is refused (run from the repository root, the defaults validate the 20 ids)
- `studio stats validate --record-out x.json --json` -> exit 2: --record-out needs --simulate

Parameter schema:

```json
{
  "additionalProperties": false,
  "properties": {
    "data": {
      "description": "JSON object file with the same params; its keys fill the ones not given inline",
      "type": "string"
    },
    "out": {
      "description": "--out FILE: write the validated-methods document (indent 2, LF)",
      "type": "string"
    },
    "record": {
      "description": "--record FILE: the coverage record, default tests/r6/stats/cluster_bootstrap_coverage.json (read only; no file means no record, as stats.py)",
      "type": "string"
    },
    "record_out": {
      "description": "--record-out FILE: write the simulated record (indent 1, LF); only with --simulate",
      "type": "string"
    },
    "reference_dir": {
      "description": "--reference-dir DIR: the MG-721 reference files, default tests/r6/stats/reference (read only)",
      "type": "string"
    },
    "simulate": {
      "description": "--simulate: re-run the full coverage simulation (4 threads, 16 cells x 1000 replications)",
      "type": "boolean"
    }
  },
  "type": "object"
}
```

Output schema (`result`):

```json
{
  "description": "Keys outside the schema subset: record (the simulated coverage record, or null without --simulate).",
  "properties": {
    "document": {
      "description": "mg.stats.validated_methods/1: methods {id: {status, function (C++), command, oracle (stats.py), reference, cases, failures}}, deviations, notes",
      "type": "object"
    },
    "failed": {
      "type": "integer"
    },
    "schema": {
      "enum": [
        "mg.stats.validate/1"
      ],
      "type": "string"
    },
    "simulated": {
      "type": "boolean"
    },
    "validated": {
      "type": "integer"
    },
    "written": {
      "description": "file names (without folders) of the files written",
      "items": {
        "type": "string"
      },
      "type": "array"
    }
  },
  "required": [
    "schema",
    "document",
    "simulated",
    "written",
    "validated",
    "failed"
  ],
  "type": "object"
}
```
