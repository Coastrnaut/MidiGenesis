# Contract: durable flush counters and plant switch (midigenesis/core/platform.h)

```cpp
struct DurableFlushCounts { std::uint64_t fullAsked = 0, fullRefused = 0, plain = 0; };
DurableFlushCounts durableFlushCounts();      // MG-3838: process-wide; tests only
void setPlainFlushOnlyForTest(bool on);        // MG-3838: test switch: an fsync-only build; no product caller
```
- macOS: each flush of a durable save adds 1 to fullAsked; a refused full flush adds 1 to fullRefused and 1 to plain.
- Linux: each flush adds 1 to plain.
- Windows: all 0; the switch does nothing.
