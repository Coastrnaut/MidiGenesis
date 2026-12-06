# Research: MG-872
- Decision: host port for the vault (Host::keyRing). Rationale: mg_studio_cli is Qt-free; the credential store is Qt.
  Alternative: calling wincred from mg_studio_cli (rejected: second secret path beside MG-169).
- Decision: keys from stdin or clipboard only; tests use stdin (the person's real clipboard is never touched by a test).
- Decision: panel opened from the Provider studio instead of a new main-window dock (keeps the dock consolidation and
  keyboard maps unchanged).
