cmake_minimum_required(VERSION 3.25)
# MG-1876 (AC-3, AC-4) governance.r6_experiment_design_guards: with a design.json in the experiment folder, `op freeze`
# reads each named method's minimum from scripts/experiments/validated_methods.json (never from the check) and refuses
# (exit 7, no lock) 8 of 8 planted designs, each with its own code: an ill-typed field, a method not in the record,
# 8 clusters below cluster_bootstrap_ci's min_clusters 12, the cluster count not stated, arms differing in a field not
# listed in varied_fields, two identical arms, a credential field (whose value never appears in the message) and a
# duplicated arm id. A good design seals: the lock lists cluster_bootstrap_ci as meets and wilson_ci as
# no_validated_minimum, each arm's request sha256 and the design's sha256; a design edited after the seal is refused
# by the runner (freeze_mismatch: design.json). An experiment without design.json gets none of the new lock keys.
# `cmake -P` with -DPYTHON -DREPO -DWORK; offline, no binary besides mg_evidence.
include("${CMAKE_CURRENT_LIST_DIR}/scaffold_common.cmake")
file(MAKE_DIRECTORY "${R}/scripts/experiments")
file(COPY_FILE "${REPO}/scripts/experiments/validated_methods.json" "${R}/scripts/experiments/validated_methods.json")

set(base_arms "[{\"id\":\"A\",\"request\":{\"prompt\":\"p\",\"provider\":{\"tier\":\"small\"},\"seed\":1}},{\"id\":\"B\",\"request\":{\"prompt\":\"p\",\"provider\":{\"tier\":\"large\"},\"seed\":1}}]")
set(cases
    "typed|{\"methods\":\"wilson_ci\"}|op.freeze.design|field methods"
    "unknown|{\"methods\":[\"no_such_method\"]}|op.freeze.method_not_validated|method no_such_method"
    "below|{\"methods\":[\"cluster_bootstrap_ci\"],\"clusters\":8}|op.freeze.method_minimum|clusters 8 is below its validated min_clusters 12"
    "unstated|{\"methods\":[\"cluster_bootstrap_ci\"]}|op.freeze.method_minimum|clusters not stated"
    "unregistered|{\"methods\":[\"wilson_ci\"],\"varied_fields\":[\"provider.tier\"],\"arms\":[{\"id\":\"A\",\"request\":{\"prompt\":\"p\",\"seed\":1}},{\"id\":\"B\",\"request\":{\"prompt\":\"p\",\"seed\":2}}]}|op.freeze.unregistered_difference|arms A and B differ in seed"
    "identical|{\"methods\":[\"wilson_ci\"],\"varied_fields\":[\"provider.tier\"],\"arms\":[{\"id\":\"B\",\"request\":{\"prompt\":\"p\"}},{\"id\":\"C\",\"request\":{\"prompt\":\"p\"}}]}|op.freeze.identical_arms|arms B and C"
    "credential|{\"methods\":[\"wilson_ci\"],\"arms\":[{\"id\":\"A\",\"request\":{\"prompt\":\"p\",\"auth\":{\"Api_Key\":\"planted-secret-value\"}}}]}|op.freeze.credential|auth.Api_Key"
    "dupid|{\"methods\":[\"wilson_ci\"],\"arms\":[{\"id\":\"A\",\"request\":{\"prompt\":\"p\"}},{\"id\":\"A\",\"request\":{\"prompt\":\"q\"}}]}|op.freeze.design|arm id A repeats")
set(refused 0)
foreach(c IN LISTS cases)
    string(REPLACE "|" ";" c "${c}")
    list(GET c 0 tag)
    list(GET c 1 design)
    list(GET c 2 code)
    list(GET c 3 named)
    set(name "design-${tag}")
    mg_sc_op(n new-experiment ${name})
    mg_sc_fill(${name})
    file(WRITE "${R}/docs/lab/experiments/${name}/design.json" "${design}\n")
    mg_sc_op(f freeze ${name})
    mg_sc_refused(f ${code} "planted ${tag} design")
    string(JSON msg ERROR_VARIABLE jerr GET "${f_OUT}" error message)
    if(NOT msg MATCHES "${named}")
        mg_op_fail("planted ${tag} design: message '${msg}' does not name '${named}'")
    elseif(f_OUT MATCHES "planted-secret-value" OR f_ERR MATCHES "planted-secret-value")
        mg_op_fail("planted ${tag} design: the credential value was echoed")
    elseif(f_CODE EQUAL 7)
        math(EXPR refused "${refused} + 1")
    endif()
    if(EXISTS "${R}/docs/lab/experiments/${name}/prereg.lock.json")
        mg_op_fail("planted ${tag} design: a lock was written")
    endif()
endforeach()

# A good design seals with its verdicts and arm hashes.
mg_sc_op(n new-experiment good)
mg_sc_fixture(good "fixtures/good.mgl")
mg_sc_fill(good)
set(x "${R}/docs/lab/experiments/good")
file(WRITE "${x}/design.json" "{\"methods\":[\"cluster_bootstrap_ci\",\"wilson_ci\"],\"clusters\":12,\"varied_fields\":[\"provider.tier\"],\"arms\":${base_arms}}\n")
mg_sc_op(f freeze good)
mg_op_expect(f 0 - "op freeze good")
file(READ "${x}/prereg.lock.json" lock)
file(SHA256 "${x}/design.json" hdesign)
string(JSON ldesign ERROR_VARIABLE jerr GET "${lock}" design_sha256)
string(JSON v0 ERROR_VARIABLE jerr GET "${lock}" methods 0 verdict)
string(JSON m0 ERROR_VARIABLE jerr GET "${lock}" methods 0 minimum value)
string(JSON v1 ERROR_VARIABLE jerr GET "${lock}" methods 1 verdict)
string(JSON na ERROR_VARIABLE jerr LENGTH "${lock}" arms)
string(JSON ha ERROR_VARIABLE jerr GET "${lock}" arms 0 request_sha256)
string(JSON hb ERROR_VARIABLE jerr GET "${lock}" arms 1 request_sha256)
if(NOT ldesign STREQUAL hdesign OR NOT v0 STREQUAL "meets" OR NOT m0 STREQUAL "12" OR NOT v1 STREQUAL "no_validated_minimum"
   OR NOT na EQUAL 2 OR NOT ha MATCHES "^[0-9a-f]+$" OR ha STREQUAL hb)
    mg_op_fail("good design lock: design ${ldesign} (${hdesign}), verdicts ${v0}/${m0}/${v1}, arms ${na} ${ha} ${hb}")
endif()
# The runner refuses a design edited after the seal.
file(READ "${x}/design.json" keep)
file(APPEND "${x}/design.json" " ")
mg_sc_runner(r good)
if(NOT r_CODE EQUAL 7 OR NOT r_ERR MATCHES "freeze_mismatch: design.json")
    mg_op_fail("edited design.json after freeze: runner exit ${r_CODE}: ${r_ERR}")
endif()
file(WRITE "${x}/design.json" "${keep}")

# Without design.json the lock has none of the new keys.
mg_sc_op(n new-experiment plain)
mg_sc_fill(plain)
mg_sc_op(f freeze plain)
mg_op_expect(f 0 - "op freeze plain")
file(READ "${R}/docs/lab/experiments/plain/prereg.lock.json" plock)
foreach(k design_sha256 methods arms)
    string(JSON t ERROR_VARIABLE jerr TYPE "${plock}" ${k})
    if(NOT jerr)
        mg_op_fail("experiment without design.json: lock has ${k}")
    endif()
endforeach()
mg_op_report(r6_experiment_design_guards "${refused} of 8 planted designs refused; good design sealed with verdicts and arm hashes; post-seal design edit refused; no-design lock unchanged")
