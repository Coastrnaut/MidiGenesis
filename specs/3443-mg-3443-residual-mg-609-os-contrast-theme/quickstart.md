# Quickstart: MG-3443

1. Build `mg_repo_check` and `screenshot_inventory` through the build token.
2. `ctest -R "^backlog\.mg_3443\.ac01$"` -> pass; the regression regex of plan.md -> pass.
3. A native run under a Windows contrast theme is an owner step (the owner switches the theme on; the lead runs the capture with the owner's agreement).
