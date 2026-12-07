# Chore C18: default-build outputs before and after (arm 1, dev fixtures)

Chore C18 (fa52307bf) compiles `src/core/portable_math.cpp` with precise floating point in every configuration.
This record backs certificate B check (b): the default build (arm 1) gives the same outputs before and after C18.

- Before: e03ec4c07, the commit before C18. After: e49760225 (C18). Both are agent-ninja-release builds with /Brepro.
- `portable_math.cpp.obj` is byte-identical before and after.
- Inputs are dev fixtures only:
  - `generate` jazz, techno and ambient with seeds 1 and 42;
  - `preview` lorenz, rossler, logistic and henon with seed 7.
- Files: 10 SMF, 10 `analyze --all` metric files and 10 generation logs. All 30 sha256 values are equal before and after.
- Scope note (research, E01 pre-run row): arm 3 (/fp:fast) no longer covers portable_math. The paper says "with portable_math held at precise floating point".
- Check (a), the fp-fast-probe compile record showing /fp:fast configured and /fp:precise on portable_math.cpp, comes from the MG-769 rehearsal's evidence-build.json and compile log.

## sha256, identical before and after

```
7b7ba1cd5e86ca3a7ce082a0b041a82fea8b6420e877b9071e77b3c48e92d2bb *ambient-1.mid
b26fab61ef909526d5b170b2dbe5e42e790fe9d51599157afbfe9e395e4d2e51 *ambient-42.mid
f6d02d05c8702b25752141b99c0773d87c91df7bb8f217be0d06ebf86a983ad3 *henon_melody.mid
96a16abcb0ecafd2090f055b995f832b55ae61e8e3becf0569e4a6a3bdf716d2 *jazz-1.mid
ddc377267e7319df1f62e43150fb4e5763532b4c91c0ffaf9d72fef31e68a452 *jazz-42.mid
4d90dbede7af2dd7e22276ebd48bf6c079d3533d032bd2e42888abce8290ed20 *logistic_melody.mid
08c964adc10bdbe3b1f701f34828d716fb49fbc658f2b71ccdc2472f0bf80b1c *lorenz_melody.mid
8150a5a499d6d2fb432142bd424e3282f0455d9b567bffafde30c652529fd4e5 *rossler_melody.mid
d8ddcb2d7a0325bb11e9953506fb3d8e3a62f5db2a4b4c2f9a2fb712af347f39 *techno-1.mid
af58ce1936324247cd89595b805eb77b993e28a1d4383701267c6837715372ee *techno-42.mid
fc840770c0d961212ea5cc0e73c2f5dd9a0e4e99ebc2663f7608b07258909b8f *ambient-1.gen.txt
2a3c954530f60c0cea3152196f43b258dfe3c6171105ff43631916c39efe1130 *ambient-1.metrics.txt
e5d1054df8bcd8e37c01ae6d34f306dafb1aa9a1f29be0b6c6e4592e8765d181 *ambient-42.gen.txt
91ee1ab9aec9b6ff541834ee6d30152fc193d97ff80190de6030c76efe1759b7 *ambient-42.metrics.txt
f535a7c1d9e278b489f887b4799fd07d4a7c0da29de295cef8e7766a88c9523e *henon_melody.metrics.txt
73ede14f16350d42611f87e1e79a88445825908f1b6fb091ec8800f08fe0dba5 *henon_melody.preview.txt
60abae40a37601c053288e732853226e5aac5878b8bde805a60adf0f67ba5f89 *jazz-1.gen.txt
798faddda7802a4ea20ae577672bbfd0566bbc76ec75fcad0b1c01ed55080653 *jazz-1.metrics.txt
db33fd7772f1882ad7c44290efec966539b55a16bbe9d51d6af2c34580e21ba8 *jazz-42.gen.txt
9455f2bfc136a186389c714e2ddcc7ab1a631fc72f59d9c5a980dcdd808ac8a9 *jazz-42.metrics.txt
f12f197c3ad588221e82fd2434658878a8ffe4045560d372480f0d0578eddc14 *logistic_melody.metrics.txt
0942ee82a628c628f7b3c85b8316a9a0c47c46b2b1dc00456fab7c421d884ee9 *logistic_melody.preview.txt
bfdfe33645e7c40f7c45d822e4179c92a0ba4889bb2848136b7fc2dfb011ee9f *lorenz_melody.metrics.txt
d300ffb591a049cc87dd3005ecdf26c2c3dc25d24e3323c5555979b3099e91ef *lorenz_melody.preview.txt
2e46c268dd0f342411d04aee57ee653b9a8ef05ac0beb9670c7eac5809edaa17 *rossler_melody.metrics.txt
209936e50193d66b4a8b60af4ec0d8d5110b519cc449c1941ef74aad65f5f439 *rossler_melody.preview.txt
bcdbcab211620afb53961abc72f53fc95e7b861beaeb1fedd74c4d2c30b44842 *techno-1.gen.txt
2970fb4866a2cc1c7bcf0f29a580cab7be339bc12537bcd2ab4024643c34de22 *techno-1.metrics.txt
2a8024594eac063af173c8be11fda96b55f628533228f4e5e8edb24acc9bfb2a *techno-42.gen.txt
35cc3de02f5e568314f603933bd21f60caabc4dcc0d1dbc8dac77a3609df887c *techno-42.metrics.txt
```
