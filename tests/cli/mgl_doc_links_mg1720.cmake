cmake_minimum_required(VERSION 3.25)
# MG-1720 (CAP-0263 AC-1): every relative link and anchor of the public documentation resolves at the tested revision.
# Runs the links section of mg_repo_check docs-check on ROOT (0 defects), then on a planted root written under WORK
# whose README links to a moved file and to a missing anchor; both must be reported (exit 1). Offline; never writes ROOT.
# Inputs: CHECK (mg_repo_check), EXE (midigenesis, a required argument of docs-check), ROOT, WORK.
foreach(v CHECK EXE ROOT WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "backlog.cap_0263.ac01: ${v} is required")
    endif()
endforeach()

function(_links root out_rc out_text)
    execute_process(COMMAND "${CHECK}" docs-check --root "${root}" --midigenesis "${EXE}" --only links
        RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    set(${out_rc} "${rc}" PARENT_SCOPE)
    set(${out_text} "${o}${e}" PARENT_SCOPE)
endfunction()

# 1. The tree.
_links("${ROOT}" rc text)
if(NOT rc EQUAL 0 OR NOT text MATCHES "docs check: [0-9]+ blocks/[0-9]+ commands verified, [0-9]+ count markers, [0-9]+ generated pages, ([1-9][0-9]*) links; 0 defects")
    message(FATAL_ERROR "backlog.cap_0263.ac01: the documentation has broken links (exit ${rc}):\n${text}")
endif()
set(tree_links "${CMAKE_MATCH_1}")

# 2. Planted root: a file moved from docs/guides/old-place.md to docs/guides/new-place.md with the link left in place,
#    and a link to a heading that does not exist.
set(p "${WORK}/mg1720_planted")
file(REMOVE_RECURSE "${p}")
file(WRITE "${p}/docs/guides/new-place.md" "# New Place\n")
file(WRITE "${p}/docs/guides/target.md" "# Present Heading\n")
file(WRITE "${p}/README.md" "# Readme\n[moved](docs/guides/old-place.md)\n[anchor](docs/guides/target.md#missing-heading)\n[fine](docs/guides/target.md#present-heading)\n[web](https://example.org/page)\n")
_links("${p}" prc ptext)
set(caught 0)
if(ptext MATCHES "LINK README.md:2 missing link target: docs/guides/old-place.md")
    math(EXPR caught "${caught} + 1")
endif()
if(ptext MATCHES "ANCHOR README.md:3 no heading for anchor: docs/guides/target.md#missing-heading")
    math(EXPR caught "${caught} + 1")
endif()
if(NOT prc EQUAL 1 OR NOT caught EQUAL 2 OR NOT ptext MATCHES "; 2 defects" OR ptext MATCHES "README.md:[45] ")
    message(FATAL_ERROR "backlog.cap_0263.ac01: planted defects not reported (exit ${prc}, ${caught} of 2):\n${ptext}")
endif()
file(REMOVE_RECURSE "${p}")
message(STATUS "backlog.cap_0263.ac01: OK (${tree_links} links in the tree, 0 broken; 2 of 2 planted defects reported)")
