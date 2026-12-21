# Quickstart: MG-1546

1. `midigenesis strategies --role brass` lists the three brass strategies.
2. `midigenesis generate --preset cinematic --seed 5 --strategy brass=own --out own.mid`: the brass plays `ii_brass_section_hits`.
3. Test: `backlog.cap_0184.ac01_family_specific_strategies`.

After a build the catalog snapshots are written again, in this order (`catalog_tool` and `r6_mt_engines_check` are programs of `mg_core_tests`):

    mg_core_tests catalog_tool fixtures .
    mg_core_tests catalog_tool limits-report .
    mg_core_tests catalog_tool integration-report .
    mg_core_tests catalog_tool diversity-report .
    mg_core_tests r6_mt_engines_check tests/r6/metamorphic/engines/verdicts.json --write

and the metadata, verification matrix, parameter contracts and MCP tool catalog by the write mode of their own checks.
