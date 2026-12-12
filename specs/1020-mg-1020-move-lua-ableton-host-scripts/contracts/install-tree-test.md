# Contract: cli.r8_install_tree_offline (MG-1020)

`cmake -DBUILD=<build dir> -DCLI=<build-tree midigenesis> -DREPO=<repo> -DWORK=<dir> -P tests/r8/install/install_tree.cmake`

Pass line: `r8_install_tree: OK (2/2 scripts unchanged, <n> files installed into 2/2 prefixes, generate equal 2/2,
4/4 runs docs-free, planted 2/2 caught)`. The two prefixes are `<WORK>/mg install tree` (spaces) and the same name with
non-ASCII characters added; the manifests are `installed-manifest.txt` and `installed-manifest-unicode.txt`. Any failure prints `FAIL <reason>` lines and exits non-zero.
