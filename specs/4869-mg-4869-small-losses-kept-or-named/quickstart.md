# Quickstart: MG-4869

After a build: `ctest -R "^(core\.small_losses_.*|cli\.small_losses(_ws)?)$"`.

By hand: `midigenesis_ws restore BACKUP --into "song "` on Windows is refused, no folder appears, and `--into song` works. The lines are in
[contracts/lines.md](contracts/lines.md).
