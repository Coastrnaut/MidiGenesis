# Contract: mg_core_tests smf_contract_tool (MG-1038)

- `export <case> OUT.mid` : writes the case with the current export version; prints each report line or `no rewrites`.
- `import FILE.mid` : product read + import; prints sorted note lines then warning lines; on refusal the read line.
- `roundtrip <case>` : export then import in memory; per track name: `program P`, note lines, `control <type> tick a b`.
- `read FILE.mid` : `ok` or `refused: <code>: <message>`.
Exit 0 on success, 1 on a refused file (read/import), 2 on usage.

Reader message rule: every refusal message of the product reader ends with ` at offset N` (0-based file offset as in
the MG-1037 oracle); codes unchanged.
