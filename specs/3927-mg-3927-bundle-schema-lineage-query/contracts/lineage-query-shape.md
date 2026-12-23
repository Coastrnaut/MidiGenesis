# Contract: lineage query shape (MG-3927)

```json
"lineage_query": {"type": "object", "required": ["id", "complete", "missing", "chain"], "additionalProperties": false,
  "properties": {"id": {"type": "string"}, "complete": {"type": "boolean"}, "missing": {"type": ["string", "null"]},
                 "chain": {"type": "array", "items": {"type": "object"}}}}
```

| Input | Shapes matched |
|---|---|
| a real result of each of the six commands | exactly 1 |
| `{"hello": 1}` | 0 |
| a bundle write result without content_root | 0 |
