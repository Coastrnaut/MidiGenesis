# Feature Specification: The last request a role can pay for asks for its answer

**Feature Branch**: `feat/mg-4950-last-request-answers`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4950 (MONEY, value 3; split from MG-4554): with exactly one allowance left, a paid round still gives an answer.

## Words

- **Role**: one of the studio's AI specialists, for example the bass specialist.
- **Allowance**: the output tokens that one request of the role may use.
- **Tokens left**: the output tokens that the role may still use, over all its requests.
- **Tool round**: a request that offers the role's tools. The model may answer with tool calls instead of the role's answer. Then another request is needed.

**The gap today** (read in the code, and shown by a row of MG-4554's own test): since MG-4554 a tool round needs one allowance. With 400 tokens left and an allowance of 400, the tools are offered. The model uses all 400 for a tool call. Nothing is left to ask for the answer. The person has paid for one request and the role works offline.

## Clarifications

### Session 2026-12-25

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: How much must be left for a tool round? → A: Two allowances: one for the round, one for the answer.
- Q: Does a reply without a token count matter? → A: Yes. The role's own budget counts it as a whole allowance, so this rule does the same. Otherwise the last allowance could still go to a tool round.
- Q: Could the last request be smaller instead, so that a tool round still fits? → A: No. A round cut shorter than one allowance is what MG-4554 removed.
- Q: What happens to a stored tool call that was made under the old rule? → A: It is used, and its tool runs. The rule only decides about requests that are still to be sent.

### Session 2026-12-31

- Q: MG-4765 on main uses a saved reply whatever the budget says. Is FR-005 still needed? → A: The rule stays; MG-4765's `holdsAnswer` carries it out. Added here: a saved tool call leaves no note "tools withheld", because its request offered the tools.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The last affordable request gives the answer (Priority: P1)

A person lets the AI roles work on a song. A role has tokens for one full request, but not for two. The studio asks for the answer at once and offers no tools.

**Why this priority**: today this request is paid for and can end without any answer.

**Independent Test**: give a role 400 tokens and an allowance of 400; one request is sent, without tools, and its answer is used.

**Acceptance Scenarios**:

1. **Given** a role with exactly one allowance left, **When** it asks the model, **Then** one request is sent, it offers no tools, it may use the whole allowance, and its answer is the role's answer.
2. **Given** a role with one token less than two allowances left, **When** it asks, **Then** the request offers no tools.
3. **Given** a role with exactly two allowances left, **When** it asks, **Then** the request offers the tools; when the model uses a whole allowance for a tool round, the next request offers no tools and may still use a whole allowance.
4. **Given** a model that gives no token counts and a role with two allowances left, **When** the first tool round is over, **Then** it counts as one whole allowance and the next request offers no tools.

---

### User Story 2 - Work saved by an earlier version goes on (Priority: P1)

A person closed the studio while a role was working, installs this version and resumes. Replies that were already paid for are used.

**Why this priority**: a paid reply must not be thrown away because the rule has changed.

**Independent Test**: resume a stored run whose saved reply is a tool call made with one allowance left.

**Acceptance Scenarios**:

1. **Given** a stored run with a saved tool call that this version would no longer have allowed, **When** the person resumes, **Then** the saved reply is used, its tool runs as before and nothing is sent again for it.

---

### Edge Cases

- Less than one allowance is left: one request without tools, cut to the tokens left (MG-4554, unchanged).
- Nothing is left: nothing is sent, and the role says that its token budget is spent (MG-4554, unchanged).
- A model uses more tokens than it was allowed: the real count is used. The next request can then have less than an allowance, or nothing can be sent.
- A role has only two requests in all: the first may offer tools, the second asks for the answer as soon as the first has used any token.
- The number of requests, not the tokens, runs out: unchanged, not part of this feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A role's request MUST offer tools only when at least two allowances are left. Otherwise it MUST go without tools.
- **FR-002**: A request without tools MUST ask for the role's answer in the same form as before and MAY use one allowance, or the tokens left when they are fewer.
- **FR-003**: A reply without a token count MUST count as the whole allowance of its request when the tokens left are worked out. The missing count alone MUST NOT take the tools away.
- **FR-004**: With at least two allowances left, every request MUST be byte for byte as before.
- **FR-005**: A saved reply of a stored run MUST be used as it is, whatever this rule says now. Nothing MUST be sent again for it.
- **FR-006**: This feature MUST NOT send any request that was not sent before, repeat one, change a limit or switch the provider.
- **FR-007**: The run log and the AI guide MUST say that tools are left out when less than two full requests can be paid for. The role's record MUST go on noting it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With one allowance left, 1 out of 1 paid requests gives an answer (today 0).
- **SC-002**: In every tested case where the model keeps to its allowance, the last request of a role that runs out of tokens has a full allowance and offers no tools.
- **SC-003**: 0 saved replies are lost or asked for again when a stored run is resumed.
- **SC-004**: With at least two allowances left, 0 bytes of any request change.

## Assumptions

- MG-4554 is in the product: the role knows its tokens left, and the record notes left-out tools.
- MG-4554 said that a tool round needs one allowance, and that a model without token counts keeps its tools. This feature replaces the first sentence. The second stays true as long as two allowances are left.
- The command line's own role run has its own limit, which the person sets, and always ends with a request for the answer. It isn't changed.
- No provider is asked in the tests; they use a stand-in.
