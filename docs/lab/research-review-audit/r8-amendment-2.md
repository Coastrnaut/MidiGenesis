# R8 amendment 2 (2026-12-17, owner's condition; before any new draw or score)

Owner, research session: "the only way ill do r8 is if it picks songs that need v3 to 90 v3 so it doesnt duplicate any
work of getting the whole batch to 90". This replaces amendment 1's draw (r8-draw.txt is void; no title from it was
scored) and changes the design so R8's work counts toward the batch.

1. Population: titles below 90 with no V3 step yet and not assigned to any Music agent, from a list Music provides at a
   stated time, minus RQ6 titles and titles the owner has heard (amendment 1 lists). Up to 30 drawn with
   random.Random(20261218).sample(sorted(list), min(30, len)); all drawn titles stay in the denominator.
2. Routes: MECH only (amendment 1 item 4, budget item 3, guards item 6). The matched MUSIC arm is dropped so no work is
   duplicated; Music's own results on other titles are reported for description only, never as a matched comparison.
3. A MECH candidate passing every guard above 90 is handed to Music as that title's candidate for strict proof and
   registration; it counts toward the batch. Titles without a pass return to Music's queue with R8's best draft.
4. The owner is told every crossing as usual. The owner is not played R8 renders before any blind session.
5. M1 (MECH attainment) keeps its decision rule, now in this population: titles Music had not reached, starting from O.
   M2 (blind rejection) runs only if the owner later agrees to a blind session; otherwise it is reported as not run.
6. HD1 check: the checker is named here before scoring once confirmed with engineering (candidate: f19/hd153/hd153.py);
   until then HD1 is guard_unknown and no candidate counts as a pass.
7. MECH starts only after R7 finishes (research's 4-process cap).
