# Quickstart: MG-1182 (validation guide, after implementation)

1. With the locked docs environment installed (MG-1172), run `python -I manual/_env/docs.py release --version
   v0.0.0-rc.0` on the fixtures; expect `release docs: OK` and HTML under `build/manual/release/v0.0.0-rc.0/html/`.
2. Run each planted fixture; each fails with its own code and writes no output.
3. Run the release step twice; compare the two output trees byte for byte (identical).
4. Run with `--pdf`; one PDF per manual appears with version and commit on the title page.
5. Confirm with `git status` that nothing under `build/` is tracked and no tag was created.
