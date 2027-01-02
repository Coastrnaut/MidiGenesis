# Quickstart: MG-4798

```text
ctest --preset agent-ninja-release -R "^(core\.album|cli\.album_export_contracts)$" -j 8 --timeout 900 -V
```

Expected: an album with no chosen order and an order that breaks the classic rules passes, with every order rule
`not_counted`; with `order_profile` rise-v1 and falling energy it fails by `rise-v1_order`.
