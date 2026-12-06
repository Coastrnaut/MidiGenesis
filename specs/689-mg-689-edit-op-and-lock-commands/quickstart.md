# Quickstart: Edit-op and lock commands (MG-689)

```text
midigenesis_ws studio snapshot --project DIR --out song.json --json        # note ids
midigenesis_ws studio edit apply --ops ops.json --project DIR --dry-run --json
midigenesis_ws studio edit apply --ops ops.json --project DIR --base-revision <head> --json
midigenesis_ws studio lock add --kind track --track 3 --project DIR --base-revision <head> --json
midigenesis_ws studio lock list --project DIR --json
midigenesis_ws studio lock remove --kind track --track 3 --allow-lock-override --project DIR --base-revision <head> --json
```

Validation: `ctest --preset agent-ninja-release -R "^(core\.r6_studio_edit_ops|core\.r6_studio_locks|cli\.r6_studio_edit)"`
(3 tests). Expected: exit codes per [contracts/studio-edit.md](contracts/studio-edit.md); refusals leave the project
unchanged.
