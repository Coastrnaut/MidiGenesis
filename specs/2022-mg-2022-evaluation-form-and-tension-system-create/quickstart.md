# Quickstart: MG-2022

```text
cmake --build --preset <linux|macos preset> --target mg_qt_tests net_probe_extension
ctest --preset <preset> -R platform.extension_isolation
```

Expected on Linux/macOS: probe enabled, isolated, IPv4/IPv6 sockets refused, notes returned; with
MG_TEST_NET_ISOLATION=unavailable enabling is refused. Windows: the test reports the platform as outside the acceptance.
