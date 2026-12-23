# Quickstart: MG-1564

After the shared build: `ctest --test-dir <build> -C Release -R "^backlog\.cap_0197\.ac0[345]_|^backlog\.cap_0192\.ac03_" -V`. Expected: four tests pass, each new one prints its plant as caught; the existing pianoroll selection and tools checks pass.
