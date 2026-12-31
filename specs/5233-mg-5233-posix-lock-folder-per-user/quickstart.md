# Quickstart: MG-5233

On macOS or Linux, from the repository, with the core preset of the platform built in Release:

```bash
ctest --test-dir build/<core tree> -C Release -R '^core\.(posix_lock_folder|r7_platform_seam)$' --output-on-failure
```

Expected: both green. `core.posix_lock_folder` prints one line per part and ends with `posix_lock_folder_check: OK`.

By hand: start two programs that write the same log with `TMPDIR` set to two different folders. One waits for the other.

The planted fault: [planted-fault.patch](planted-fault.patch) puts the lock back in the temporary folder. It is **not to be applied without the owner's own yes**. With it, `core.posix_lock_folder` must be red in the part "other TMPDIR".
