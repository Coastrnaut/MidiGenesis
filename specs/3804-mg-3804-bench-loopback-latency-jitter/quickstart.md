# Quickstart

Build `mg_studio_tests`, then (Qt's bin folder on PATH):

```text
mg_studio_tests loopback_latency_bench --out <new file> --output "<name>" --input "<name>"    the operator's cable or loopback driver
ctest -R "^backlog\.cap_0315\.ac04_loopback_latency_jitter$"                                  without a device
```

The names are those of the MIDI devices dialog. Expected with a loopback: one line with round trip and jitter. Expected
without: "round trip: not measured" and the reason. The check ends with `loopback latency check: OK`.
