# Contract: public layout after RP-186

## Public tree

```
README.md  CONTRIBUTING.md  LICENSE
docs/README.md                      index of the pages below
docs/guides/quickstart.md           getting started (studio AI-first + first song on the CLI)
docs/guides/build.md                build and test
docs/guides/professional.md         studio user guide (incl. generator browser, instrument preview, export, versions)
docs/guides/ai-composer.md          AI guide (providers, modes, consent, cost, song and album in brief)
docs/guides/engines.md              engines, profiles, forms, prompt words, pipelines, metrics, engine limits
docs/guides/privacy-security.md     privacy and security
docs/guides/troubleshooting.md      troubleshooting
docs/cli/README.md                  CLI reference (midigenesis, midigenesis_ws, studio command family, exit codes)
docs/mcp/README.md                  MCP setup and reference (incl. the Supported revisions line)
docs/mcp/tool-catalog.md            generated MCP tool catalog
docs/mgl/README.md, docs/mgl/grammar.md   MGL reference
docs/architecture/README.md         architecture overview
docs/samples/README.md              sample pieces
```
Data files and folders that stay: docs/guides/images/, docs/cli/schema/, docs/mcp/tool-registry.schema.json,
docs/mgl/mgl-1.schema.json, docs/mgl/grammar/, docs/architecture/dependency-rules.json, docs/catalog/fixtures.json,
docs/metrics/metric-registry.json, docs/metrics/metric-schema-v1.json, docs/samples/*, docs/licenses/.

## Move map

Every row of classification-v2.csv with decision `move` or `merge-into`: `docs/<p>` → `docs/lab/reference/<p>`
(`docs/process/speckit.md` → `docs/lab/process/speckit.md`). Kept pages trimmed: full copy at
`docs/lab/reference/<p>`; root files at `docs/lab/reference/root/<name>`.

## Merge targets (links from public pages)

| merge source | public page |
|---|---|
| docs/architecture/boundaries.md, docs/guides/developer-architecture.md | docs/architecture/README.md |
| docs/cli/studio-cli.md, docs/guides/workspace-cli.md | docs/cli/README.md |
| docs/guides/api-mcp-setup.md, docs/mcp/host-configuration.md | docs/mcp/README.md |
| docs/guides/composer-session.md | docs/guides/ai-composer.md |
| docs/guides/generator-browser.md, docs/guides/instrument-preview.md, docs/production/midi-production-export.md | docs/guides/professional.md |
| docs/guides/tutorial.md | docs/guides/quickstart.md |
| docs/metrics/README.md | docs/guides/engines.md |

## Check-string locations

Filled in by implementation; final list in docs/lab/process/rp186-engineering-followup.md.
