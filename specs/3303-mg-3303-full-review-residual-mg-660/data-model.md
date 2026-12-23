# Data model: MG-3303

No stored data. Test-time entities:

- **Census hit**: file (repo-relative), line, token. Allowed set: `src/qt/llm.cpp` (any token), `src/qt/netpolicy.cpp`
  (`QHostInfo` only). Any other hit is a defect.
- **Manager balance**: managers created in `src/qt/llm.cpp` (n) and manual-policy settings (m); defect when n != m or
  n == 0.
- **Path case**: path (get | post | stream) x status (301, 302, 307, 308); outcome: failure code `net.redirect`, target
  connections 0, first-server requests +1.
