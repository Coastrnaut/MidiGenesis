# MG-4437 T013, FR-010, SC-006: the privacy guide says that a changed text of the question asks again, in the part about the tab
# AI verbs with the Claude API; MG-4337 FR-010: that it names the account that pays and comes again after a change. The behaviour itself is tested by test_api_verb_route.
#   cmake -DROOT=<repository> -P ai_verbs_consent.cmake
cmake_minimum_required(VERSION 3.25)
file(READ "${ROOT}/docs/guides/privacy-security.md" text)
string(REPLACE ";" "," text "${text}")
string(REGEX REPLACE "[ \r\n]+" " " text "${text}")
string(FIND "${text}" "### The tab AI verbs with the Claude API" from)
if(from EQUAL -1)
    message(FATAL_ERROR "privacy-security.md: the part about the tab AI verbs with the Claude API is missing")
endif()
string(SUBSTRING "${text}" ${from} -1 part)
string(FIND "${part}" "- **Cost limit.**" to)  # the end of the point "Consent"
if(to EQUAL -1)
    message(FATAL_ERROR "privacy-security.md: the point about the cost limit does not follow the consent")
endif()
string(SUBSTRING "${part}" 0 ${to} part)
foreach(sentence "You are asked once for each song." "when an update of the studio changes the text of the question."
        "names the model, the account that pays," "when you change the model, the limit, the account or the key,")
    string(FIND "${part}" "${sentence}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "privacy-security.md, AI verbs with the Claude API: '${sentence}' is missing")
    endif()
endforeach()
message("ai_verbs_consent: OK")
