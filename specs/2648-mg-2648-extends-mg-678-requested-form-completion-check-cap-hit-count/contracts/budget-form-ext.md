# Contract: MG-2648 (core API, mg::ai and mg::analysis; Qt-free, no network, no CLI)

```cpp
inline constexpr const char* kPlanOverStepsCode = "budget.plan_over_steps";
inline constexpr const char* kPlanWaitOverBoundCode = "budget.plan_wait_over_bound";
struct PlanBounds { std::optional<int> stepAllowance; std::optional<std::int64_t> maxWaitMs; };
Result<PlanPrecheck> precheckPlanBudget(const std::vector<StructuredRequest>& plan, int rolesSharing, const BudgetLimits&,
                                        const BudgetTotals& used, const PriceTable&, const std::string& model, const PlanBounds&);
Result<PlanPrecheck> BudgetedProvider::precheckPlan(const std::vector<StructuredRequest>& plan, int rolesSharing, const PlanBounds&) const;
std::vector<std::string> PlanPrecheck::failedChecks() const;  // codes in order share, steps, wait
void BudgetLedger::recordStop(const std::string& callClass, StopReason r);
const std::map<std::string, StopCount>& BudgetLedger::stopCounts() const;
Json BudgetLedger::countersJson() const;
```

- Errors: `budget.plan_invalid` (roles < 1 as MG-678, negative allowance, wait bound outside 1..86,400,000).
- Message example: `plan over the role's share: requests (share 5, plan 6); plan over the step allowance (allowance 4,
  plan 5); plan waits longer than allowed (bound 30000 ms, pace wait 40000 ms); nothing was sent`.
- `checkRequestedForm` signature unchanged; the result carries `sectionOrder`; `toJson()` gains `section_order` and
  `scope` (contracts of MG-678 otherwise unchanged).
- Nothing in this contract sends, retries, waits or switches provider.
