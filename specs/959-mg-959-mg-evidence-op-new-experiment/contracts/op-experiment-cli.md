# Contract: `mg_evidence op new-experiment|freeze` (MG-959)

```
mg_evidence op new-experiment NAME [--root DIR]
mg_evidence op freeze NAME [--root DIR]
```

Outputs (mg.r6.operator/0 document), files and codes equal studio.py's: exit 0 with the result; exit 7
op.scaffold.name, op.freeze.frozen, op.freeze.field_missing ("field <F>: empty or missing"), op.freeze.cost_not_offline
("field Cost class: <v> is not offline"), op.freeze.fixture_hash ("fixture <path>: sha256 differs or file missing");
exit 3 op.io.no_experiment; exit 2 op.usage.unknown_option.
