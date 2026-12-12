# MidiGenesis documentation

What this is: the index of the documentation for people who use MidiGenesis and for developers who build it.
How to run it: nothing to run; open the page you need from the table below, starting with the quick start.

Pages for people who use MidiGenesis and for developers who build it. New here? Start with the
[quick start](guides/quickstart.md).

| Page | Contents |
|---|---|
| [Quick start](guides/quickstart.md) | First song in the studio (AI-first) and on the command line |
| [Build and install](guides/build.md) | Windows setup, presets, tests, Qt-free core, install and package |
| [Studio guide](guides/professional.md) | Panels, piano roll, arrangement, versions, export, instrument preview, recovery |
| [AI composer](guides/ai-composer.md) | Local or cloud models, modes, consent, cost, connecting a provider |
| [Engines](guides/engines.md) | Strategies, genre profiles, forms, prompt words, pipelines, metrics, engine limits |
| [Privacy and security](guides/privacy-security.md) | What is sent, stored and recorded |
| [Troubleshooting](guides/troubleshooting.md) | Qt problems, crash recovery, library database |
| [Command line](cli/README.md) | `midigenesis`, `midigenesis_ws` and the studio command family, exit codes |
| [MCP server](mcp/README.md) | Setup in Claude Code or Claude Desktop, grants, limits; [tool catalog](../tests/resources/generated/mcp/tool-catalog.md) |
| [MGL](mgl/README.md) | The plan language; [grammar](mgl/grammar.md) |
| [Architecture](architecture/README.md) | Layers, dependency rules, workspace authority |
| [Samples](samples/README.md) | Short sample pieces, reproducible by hash |
| [Licenses](licenses/THIRD_PARTY_NOTICES.md) | Third-party notices |

Machine-readable data used by the tools stays next to these pages (`catalog/fixtures.json`,
`metrics/metric-registry.json`, the JSON schemas). Everything else (reference tables, design records, evidence,
plans and the research notebook) is in [lab/](lab/README.md); the former pages of this folder are under
[lab/reference/](lab/reference/README.md).
