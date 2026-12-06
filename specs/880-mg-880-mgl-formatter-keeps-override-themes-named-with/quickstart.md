# Quickstart (MG-880)

```text
cmake --build --preset agent-ninja-release
ctest --preset agent-ninja-release -R "^(core\.r6_mgl_roundtrip_properties|core\.r6_mgl_roundtrip_shrink|core\.r6_mgl_fmt_keyword_theme)$"
```

Expected: all three pass; `r6_mgl_fmt_keyword_theme: OK keywords=53`; recorded-product.json has an empty
counterexample list and the properties test reports no stale entry.
