# Contract: cmake/repro_policy.cmake (MG-3064)

    cmake -DROOT=<repository root> -P cmake/repro_policy.cmake

Reads only. Exit 0 and `repro_policy: OK (11 rules)` when every rule holds; otherwise one line per broken rule, then a
fatal message `repro_policy: <n> rule(s) broken` (non-zero exit). A missing input: fatal `repro_policy: cannot read <file>`.

| Reason | Rule (comments removed first) |
|---|---|
| job-missing | windows-ci.yml has a job block `  repro-release:` |
| job-condition | the block's `if:` is exactly `${{ github.event_name == 'workflow_dispatch' && inputs.repro }}` |
| input-default | the `repro:` input under `workflow_dispatch:` has `type: boolean` and `default: false` |
| schedule-trigger | windows-ci.yml has no `schedule:` key |
| compare-elsewhere | no text outside the job block of windows-ci, and no other workflow file, holds `repro_manifest.cmake` together with `MODE=compare` (any file naming `repro_manifest.cmake` outside the block fails) |
| compare-in-ctest | under tests/, only tests/cmake/repro_manifest_test.cmake, tests/cmake/repro_policy_test.cmake and tests/build.cmake name `repro_manifest.cmake` |
| job-cache | the block holds `-DMIDIGENESIS_SCCACHE=OFF` and no `sccache`/`ccache` action or `MIDIGENESIS_SCCACHE=ON` |
| job-two-folders | the block checks out a second folder (`path: repro-second-checkout-b`) and its build loop names both `'a'` and `'repro-second-checkout-b'` |
| job-steps | the block holds `-DMIDIGENESIS_REPRODUCIBLE_PATHS=ON`, `MODE=write` and `MODE=compare` |
| brepro-compile | the MSVC `target_compile_options` list of `mg_apply_flags` holds `/Brepro` |
| brepro-link | `target_link_options(${target} PRIVATE /Brepro)` and `STATIC_LIBRARY_OPTIONS /Brepro` are present |
| path-flags | the MG-1012 repro block holds `/d1trimfile:` and `-ffile-prefix-map=` |

The success line counts the rules evaluated: 11 (every reason above except job-missing, which instead stops the
job rules when it fires).
