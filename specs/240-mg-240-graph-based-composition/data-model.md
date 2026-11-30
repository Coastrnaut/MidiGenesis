# Data model: MG-240

- **Graph**: n vertices; `directed` flag; edges (u, v, w) with w >= 1; adjacency in insertion order.
- **Errors (library)**: `graph.bad_vertex` (vertex or edge endpoint outside 0..n-1, weight < 1), `graph.disconnected`, `graph.not_eulerian` (odd degree or directed).
- **Grid**: h = beat / 2; N per bar; S = N x bars <= 8192; sp = register scale pitches, P = |sp| >= 7.
- **Scale-step graph**: vertices 0..P-1; edges i ~ i+1, i ~ i+2 (weight 1).
- **Chord graph**: vertices 0..6 = I..vii; arcs per spec Clarifications Q3; triad voicing from j0 = min(P / 3, P - 7).
- **Path motif**: shapes {0,1,2}, {0,2,1}, {0,-1,1}, {0,2,3}, {0,1,-1}; transposition t with t + shape inside 0..P-1.
- **Eulerian phrase**: base in 0..P-5; K5 on base..base+4; seeded edge order; 10-note period.
- **Spanning-tree form**: shapes {0,1,2,1}, {0,2,1,2}, {0,1,0,2}, {0,2,1,0}; 8 variants; weights L1; Prim from 0.
- **Errors (strategies)**: `graph.infeasible`, `graph.budget`, `graph.unknown_strategy` (plus `graph.disconnected` defensively).
