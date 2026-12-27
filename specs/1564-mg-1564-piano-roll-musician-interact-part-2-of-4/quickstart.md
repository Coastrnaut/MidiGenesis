# Quickstart: MG-1564

After the shared build: `ctest --test-dir <build> -C Release -R "^backlog\.cap_0197\.ac0[345]_|^backlog\.cap_0192\.ac03_" -V`. Expected: four tests pass, and each new one fails under its planted-fault patch; the existing pianoroll selection and tools checks pass.
