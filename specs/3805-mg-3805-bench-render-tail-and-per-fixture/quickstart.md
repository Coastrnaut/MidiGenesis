# Quickstart

```text
midigenesis_ws studio bench run --params "{\"part\":\"render\"}" --json
midigenesis_ws studio bench run --params "{\"part\":\"fixtures\",\"grid\":\"full\"}" --json
ctest -R "^backlog\.cap_0315\.ac0[67]_"
```

Expected: `render latency check: OK` and `fixture latency check: OK`. The times in the report belong to the machine; the
tail does not.
