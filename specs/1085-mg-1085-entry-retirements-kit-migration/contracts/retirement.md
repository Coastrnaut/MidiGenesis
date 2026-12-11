# Contract: retirement and history check

- `mg_evidence entry retired --root <repo> [--verify-history]`: prints one line per retired row
  `<entry>\t<path>\t<state>\t<ok|mismatch|missing|not-verified>`; exit 0 all ok or not-verified, 1 any mismatch or
  missing, 2 unreadable input.
- Registry readers list a retired id as `retired <commit>`, never as missing.
- Retirement acts only when MG-1015's query allows; otherwise the query's named reason is printed and nothing changes.
- Each kit operation is listed by `mg_evidence kit operations` with `source_entry`.
