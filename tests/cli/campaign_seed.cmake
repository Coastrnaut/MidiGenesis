# MG-4138 cli.campaign_seed: a campaign job's `seed` has no effect (evolutionSeed sets the songs), so version 1 says so and
# version 2 refuses it. Runs the real `midigenesis campaign` offline on small synthetic campaign files. FATAL_ERROR on failure.
#   v1_note:    version 1, seed 5 beside evolutionSeed 11: exit 0, the note on standard error and in the report's `notes`.
#               Planted fault (today's silent field): the same run without the note on either channel must be rejected.
#   v2_refuse:  version 2, shorthand seed beside evolutionSeed and request.seed without evolutionSeed: exit 5,
#               [campaign.seed_ignored], names evolutionSeed, nothing in --dir.
#               Planted fault (today's silent field): exit 0, no message and a written campaign.json must be rejected.
#   same_bytes: one job without seed as version 1 and as version 2: equal best.mid; version 1 without seed has no note.
#   v2_resume:  version 2 with 2 jobs, --max-jobs 1 then --resume: both exit 0; the copy says version 2, holds no "seed",
#               and no result.json request holds a seed.
#   cmake -DEXE=<midigenesis> -DWORK=<scratch dir> -P campaign_seed.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v EXE WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "campaign_seed: pass -D${_v}=...")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

set(EVO [[{"population": 4, "generations": 1, "survivors": 2, "elites": 1, "diversityWeight": 0.3, "mutationRate": 0.8, "crossoverRate": 0.3, "stagnationLimit": 1}]])
# campaign_file(<name> <version> <jobs json>): writes WORK/<name>.json.
function(campaign_file name version jobs)
    file(WRITE "${WORK}/${name}.json"
        "{\"schema\": \"midigenesis.campaign\", \"version\": ${version}, \"name\": \"seed test\", \"timeBudgetSeconds\": 0,\n"
        " \"evolution\": ${EVO},\n \"jobs\": ${jobs}}\n")
endfunction()
# campaign(<args...>): runs midigenesis campaign; sets rc, out (stdout) and err (stderr) in the caller.
function(campaign)
    execute_process(COMMAND "${EXE}" campaign ${ARGN} OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    set(rc "${_rc}" PARENT_SCOPE)
    set(out "${_out}" PARENT_SCOPE)
    set(err "${_err}" PARENT_SCOPE)
endfunction()

set(NOTE "job 'one': seed 5 has no effect; evolutionSeed 11 sets this job's songs (campaign version 1)")

# check_v1(<verdict> <rc> <stderr> <report text>): empty verdict when the version 1 run names the silent seed.
function(check_v1 verdict code stderr report)
    set(_why "")
    string(JSON _n ERROR_VARIABLE _e LENGTH "${report}" notes)
    if(NOT code EQUAL 0)
        set(_why "exit ${code}")
    elseif(NOT stderr MATCHES "campaign note: job 'one': seed 5 has no effect; evolutionSeed 11 sets this job's songs [(]campaign version 1[)]")
        set(_why "standard error has no note: ${stderr}")
    elseif(_e OR NOT _n EQUAL 1)
        set(_why "the report has no single note")
    else()
        string(JSON _t GET "${report}" notes 0)
        if(NOT _t STREQUAL NOTE)
            set(_why "the report's note is '${_t}'")
        endif()
    endif()
    set(${verdict} "${_why}" PARENT_SCOPE)
endfunction()

# check_v2(<verdict> <rc> <stderr> <dir>): empty verdict when a version 2 seed is refused before anything is written.
function(check_v2 verdict code stderr dir)
    set(_why "")
    if(NOT code EQUAL 5)
        set(_why "exit ${code}")
    elseif(NOT stderr MATCHES "\\[campaign\\.seed_ignored\\] job '[a-z]+': campaign version 2 has no job seed; remove 'seed' [(]or request\\.seed[)]: evolutionSeed sets this job's songs")
        set(_why "no refusal naming evolutionSeed: ${stderr}")
    else()
        foreach(_f campaign.json checkpoint.json jobs campaign_report.json)
            if(EXISTS "${dir}/${_f}")
                set(_why "${_f} was written")
            endif()
        endforeach()
    endif()
    set(${verdict} "${_why}" PARENT_SCOPE)
endfunction()

# ---- v1_note ----
campaign_file(v1 1 [=[[{"id": "one", "preset": "synthwave", "seed": 5, "form": "a:4,b:4", "evolutionSeed": 11}]]=])
campaign("${WORK}/v1.json" --dir "${WORK}/v1")
set(v1_rc "${rc}")
set(v1_err "${err}")
file(READ "${WORK}/v1/campaign_report.json" v1_report)
check_v1(why "${v1_rc}" "${v1_err}" "${v1_report}")
if(why)
    message(FATAL_ERROR "v1_note: ${why}")
endif()
string(JSON planted_report REMOVE "${v1_report}" notes)
string(REGEX REPLACE "campaign note: [^\n]*\n?" "" planted_err "${v1_err}")
check_v1(why "${v1_rc}" "${planted_err}" "${planted_report}")
if(NOT why)
    message(FATAL_ERROR "v1_note: the planted silent field was accepted")
endif()

# ---- v2_refuse ----
campaign_file(v2a 2 [=[[{"id": "one", "preset": "synthwave", "seed": 5, "form": "a:4,b:4", "evolutionSeed": 11}]]=])
campaign_file(v2b 2 [=[[{"id": "two", "request": {"preset": "synthwave", "seed": 5, "form": "a:4,b:4", "title": "two"}}]]=])
foreach(_c v2a v2b)
    campaign("${WORK}/${_c}.json" --dir "${WORK}/${_c}")
    check_v2(why "${rc}" "${err}" "${WORK}/${_c}")
    if(why)
        message(FATAL_ERROR "v2_refuse ${_c}: ${why}")
    endif()
endforeach()
file(MAKE_DIRECTORY "${WORK}/planted_v2")
file(WRITE "${WORK}/planted_v2/campaign.json" "{}")
check_v2(why 0 "" "${WORK}/planted_v2")
if(NOT why)
    message(FATAL_ERROR "v2_refuse: the planted silent accept was accepted")
endif()

# ---- same_bytes ----
set(NOSEED [=[[{"id": "plain", "preset": "synthwave", "form": "a:4,b:4", "evolutionSeed": 11}]]=])
campaign_file(same1 1 "${NOSEED}")
campaign_file(same2 2 "${NOSEED}")
foreach(_c same1 same2)
    campaign("${WORK}/${_c}.json" --dir "${WORK}/${_c}")
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "same_bytes ${_c}: exit ${rc}: ${out}${err}")
    endif()
    if(err MATCHES "campaign note:")
        message(FATAL_ERROR "same_bytes ${_c}: a job without seed has a note: ${err}")
    endif()
    file(READ "${WORK}/${_c}/campaign_report.json" _r)
    string(JSON _n ERROR_VARIABLE _e LENGTH "${_r}" notes)
    if(NOT _e)
        message(FATAL_ERROR "same_bytes ${_c}: the report has notes")
    endif()
    file(SHA256 "${WORK}/${_c}/jobs/plain/best.mid" sha_${_c})
endforeach()
if(NOT sha_same1 STREQUAL sha_same2)
    message(FATAL_ERROR "same_bytes: version 1 and version 2 best.mid differ")
endif()

# ---- v2_resume ----
campaign_file(v2r 2 [=[[{"id": "a", "preset": "synthwave", "form": "a:4,b:4", "evolutionSeed": 3},
  {"id": "b", "preset": "techno", "form": "a:4,b:4", "evolutionSeed": 4}]]=])
campaign("${WORK}/v2r.json" --dir "${WORK}/v2r" --max-jobs 1)
if(NOT rc EQUAL 0 OR NOT out MATCHES "campaign status=interrupted stop=max_jobs completed=1/2")
    message(FATAL_ERROR "v2_resume first run: exit ${rc}: ${out}${err}")
endif()
campaign(--resume "${WORK}/v2r")
if(NOT rc EQUAL 0 OR NOT out MATCHES "campaign status=complete stop=complete completed=2/2 ran=1 resumed")
    message(FATAL_ERROR "v2_resume resume: exit ${rc}: ${out}${err}")
endif()
file(READ "${WORK}/v2r/campaign.json" copy)
string(JSON ver GET "${copy}" version)
if(NOT ver EQUAL 2 OR copy MATCHES "\"seed\"")
    message(FATAL_ERROR "v2_resume: the copy is version ${ver} or holds a seed")
endif()
foreach(_j a b)
    file(READ "${WORK}/v2r/jobs/${_j}/result.json" _rj)
    string(JSON _s ERROR_VARIABLE _e GET "${_rj}" request seed)
    if(NOT _e)
        message(FATAL_ERROR "v2_resume: jobs/${_j}/result.json request holds seed ${_s}")
    endif()
endforeach()
message("campaign_seed: OK")
