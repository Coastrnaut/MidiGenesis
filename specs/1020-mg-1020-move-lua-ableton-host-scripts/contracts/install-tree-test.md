# Contract: cli.r8_install_tree_offline (MG-1020)

`cmake -DBUILD=<build dir> -DCLI=<build-tree midigenesis> -DREPO=<repo> -DWORK=<dir> -P tests/r8/install/install_tree.cmake`

Pass line: `r8_install_tree: OK (2/2 scripts unchanged, <n> files installed, generate equal 1/1, 2/2 runs docs-free,
planted 1/1 caught)`. Any failure prints `FAIL <reason>` lines and exits non-zero.
