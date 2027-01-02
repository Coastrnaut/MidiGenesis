# Quickstart: MG-4111

After a build of this branch:

```powershell
ctest --test-dir <build> -C Release -N -R "^(cli\.(version|r6_version_json|commit_free_exports)|governance\.drop_commit(_selftest)?)$"   # 5 tests
<build>/bin/midigenesis --version          # midigenesis 0.1.0 commit <10 hex>[ with changes]
<build>/bin/mg_evidence --version --json   # result.sourceCommit
cmake -DDROP=C:/GIT/MidiGenesis-tmp/build-proto-<sha> -P cmake/drop_commit.cmake   # before build-proto-LATEST.txt is updated
```

The drop of the fault (build-proto-1996e5c352, whose midigenesis names 6322d454fc) is refused with exit 1 (SC-003).
US2 by hand: build twice with no change (no compile line in the Ninja log), commit, build (one compile line, build_provenance.cpp).
