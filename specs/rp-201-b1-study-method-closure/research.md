# Research: RP-201 decisions

## R1 Exact d* under b103's model
- Decision: per arm a, Q_a = 1 iff Z_a < z(p_a) and W_a <= w_a, where W_a = rho_a Z_a + sqrt(1 - rho_a^2) e_a is standard
  normal with corr(Z_a, W_a) = rho_a and w_a = -ln(m_a)/s (X_a > 1 iff W_a > w_a). So P(Q_a = 1) = Phi2(z_a, w_a; rho_a),
  c_a = 1 - Phi(w_a), d* = Phi2(z_T, w_T; rho_T) - Phi2(z_P, w_P; rho_P). d* does not depend on r (the cross-arm latent
  correlation); r only changes the sampling variance.
- Rationale: removes the ST side's Monte Carlo error; derivation independent of b103's code (from its docstring model).
- Alternatives: own Monte Carlo at larger n (still noisy; rejected as primary, not needed).

## R2 Bivariate normal CDF
- Decision: Phi2(h, k; rho) = integral_{-inf}^{h} phi(x) Phi((k - rho x)/sqrt(1 - rho^2)) dx by composite Simpson on
  [-10, h], 4,000 intervals; rho = 0 uses Phi(h) Phi(k). Self-check: rho = 0 path vs integral within 1e-9; Owen's
  identity Phi2(0, 0; rho) = 1/4 + asin(rho)/(2 pi) within 1e-9.

## R3 b103 Monte Carlo standard error
- Decision: b103's d* estimate is the mean over n = 60,000 pairs of D = Q_T - Q_P; Var(D) = q_T + q_P - 2 q_TP - d*^2,
  where q_TP = P(Q_T = 1, Q_P = 1) needs the joint law of (Z_T, Z_P) (corr r) with independent cost noises:
  q_TP = double integral over a < z_T, b < z_P of phi2(a, b; r) Phi((w_T - rho_T a)/s_T) Phi((w_P - rho_P b)/s_P),
  s_a = sqrt(1 - rho_a^2). Computed by a product Simpson rule (b = r a + sqrt(1 - r^2) u, integrate over a and u).
  SE = sqrt(Var(D)/60,000). The report gives |d*_ST - d*_b103| / SE per row.
- Rationale: tells whether a difference over 0.005 is sampling error or a model mismatch.

## R4 Parameter source
- Decision: parse the 120 data rows of `dstar_r12_output.txt` (columns pT pP r rhoT rhoP mT mP, then d, d*, d*-d, capT,
  capP, f, g, G1ok, G3flag, ident); s = 0.55, C = 1 from b103's header line.
- Alternatives: re-typing the loops (risk of mismatch; the output rows are the scenarios as run).

## R5 Verdict on the literal
- Decision: PASS iff 120/120 rows within 0.005 (as written). If not, item 2 stays OPEN and RP-190 gets a proposal: the
  literal compares with b103's estimate within max(0.005, 3 SE_row), or b103 is re-run at n >= 600,000.
