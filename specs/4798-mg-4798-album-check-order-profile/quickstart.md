# Quickstart: MG-4798

```text
ctest --preset agent-ninja-release -R "^(core\.album|cli\.album_export_contracts)$" -j 8 --timeout 900 -V
```

Expected: an album with no chosen order and an order that breaks the classic rules passes, with every order rule
`not_chosen`; with `order_profile` set it fails as today.
