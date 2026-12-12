# Contract: MCP subset served by the bridge (MG-1210)

- `initialize` → `{"protocolVersion":V,"capabilities":{"tools":{"listChanged":false}},"serverInfo":{"name":"mgcell","version":"1"}}`
- `notifications/*` → no answer
- `ping` → `{}`
- `tools/list` → `{"tools":[...]}` exactly the cell tool set
- `tools/call {name, arguments}` → listed: forwarded, `{"content":[{"type":"text","text":T}],"isError":E}`; unlisted:
  error -32602 "unknown tool" + refusal notice; arguments not an object: error -32602 "arguments must be an object"
- any other method → error -32601; unparsable line → error -32700 with id null
