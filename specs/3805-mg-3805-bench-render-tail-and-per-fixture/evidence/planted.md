# Planted faults, 2026-12-21 13:45 EST

A temporary build, never committed. Both tests failed, 2 of 2:

| plant | failing line |
|---|---|
| `render_latency` holds one `render_ms` in place of both numbers | `render latency check: no tail` |
| `fixture_latency.edit` holds one timing over all fixtures | `fixture latency check: edit over all fixtures is OBJECT, expected a sentence` |

In every normal run eleven planted reports are refused too, six for the first check and five for the second.
