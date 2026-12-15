# Contract: planned export and lane references

`Result<PlannedExport> exportMidiPlanned(const Composition&, const ExportOptions&)`

| Case | Result |
|---|---|
| fits document channels, no clash | files byte-identical to the pre-feature export |
| 32 lanes, ports=1, fits with compatible sharing | one file; report lists shares |
| lanes need more ports than allowed | `export.channels.needs_ports` naming lanes; no file |
| document channel outside 0..15 | `export.channels.invalid`; no file |
| ports=2, two used | `<name>-port1.mid`, `<name>-port2.mid`; ids, names, locks unchanged |
| ports=2, one used | one file, plain name; report says 1 port |
| source routes kept | each routed lane on its route; canonical hash equals the imported file's |

Lane references (every MCP track field): `id:<n>` exact; unique name as before; shared name → `lane.ambiguous`
(lists ids); unknown id → `lane.unknown`.

CLI: `midigenesis export ... --ports N [--no-source-routes]`. MCP: `ports`, `keep_source_routes`. Studio: two choices.
