# Data model: MG-1741

**Worker state of an extension** (in memory, per extension id, in the studio's extension host):

| State | Meaning | Command | Extensions window row |
|---|---|---|---|
| disabled | never enabled, or disabled by the person | "No extension is enabled" | `disabled` |
| running | enabled, worker process running | available | `enabled (isolated process)` |
| stopped | enabled, worker process no longer running | unavailable, reason named | `unavailable: its worker process stopped; enable it again` |
| could not start | the last enable failed | "No extension is enabled" | `disabled (could not start: <reason>)` |

Transitions: enable → running or could not start; running → stopped (process ends); stopped/running → disabled (Disable);
stopped → running (Enable again). Nothing moves to running by itself.
