# Contract: bridge pipe protocol (MG-1210 server side, MG-1211 host side)

One JSON object per line (UTF-8, LF), at most 1 MiB per line, over the local socket named on the bridge's command line.

| Direction | Message | Answer |
|---|---|---|
| bridge → host | `{"op":"list"}` | `{"ok":true,"tools":[{"name":..,"description":..,"inputSchema":{..}}, ...]}` |
| bridge → host | `{"op":"call","id":"mcp-<n>","name":..,"input":{..}}` | `{"ok":true,"content":"text","isError":false}` or `{"ok":false,"code":"..","message":".."}` |
| bridge → host | `{"op":"refused","name":"<unlisted name, clipped to 64>"}` | `{"ok":true}` |

A host that stopped the loop answers every later call `{"ok":false,"code":"bridge.stopped",...}`. The bridge relays
`ok:false` answers to the CLI as a tool result with `isError: true` and the text `<code>: <message>`.
