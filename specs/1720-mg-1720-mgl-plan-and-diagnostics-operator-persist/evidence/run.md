# MG-1720 evidence (slot-6, 2026-12-22)

- T001 tree run: `backlog.cap_0263.ac01: OK (564 links in the tree, 0 broken; 2 of 2 planted defects reported)`.
  No broken link was found, so no documentation file changed for MG-1720.
- Planted root (build folder): `LINK README.md:2 missing link target: docs/guides/old-place.md` and
  `ANCHOR README.md:3 no heading for anchor: docs/guides/target.md#missing-heading`, exit 1, 2 defects; the valid
  anchor and the external link give no defect.
- Planted fault in the tree (temporary docs/guides/zz_mg1720_tmp.md linking moved-away.md, removed after the run):
  the test fails with `LINK docs/guides/zz_mg1720_tmp.md:2 missing link target: moved-away.md`.
- The docs/mgl/README.md change of MG-1719 is inside the 564 links checked (no links in its new block).
