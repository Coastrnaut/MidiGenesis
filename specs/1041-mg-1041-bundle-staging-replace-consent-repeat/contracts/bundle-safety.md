# Contract: MG-1041
- `exportBundle(..., opt)`: opt.replace=false refuses an existing target with `bundle.exists`; true replaces after the
  new bundle is complete; failure restores the old bundle (`bundle.swap`).
- `midigenesis export <project> --dir D --name N [--no-audio] [--replace]`.
- Studio: prompt text and buttons per spec Clarifications answer 4.
- manifest.json gains `identity` (Clarifications answer 5).
