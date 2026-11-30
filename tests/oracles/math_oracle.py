"""Independent oracles for MG-054/MG-055 (cellular automata, attractors, discrete maps). Standard library only."""
def lorenz(s, r, b):
    return lambda x, y, z: (s * (y - x), x * (r - z) - y, x * y - b * z)
def rossler(a, b, c):
    return lambda x, y, z: (-y - z, x + a * y, b + z * (x - c))
def rk4(f, p, dt, steps):
    x, y, z = p
    for _ in range(steps):
        k1 = f(x, y, z)
        k2 = f(x + dt / 2 * k1[0], y + dt / 2 * k1[1], z + dt / 2 * k1[2])
        k3 = f(x + dt / 2 * k2[0], y + dt / 2 * k2[1], z + dt / 2 * k2[2])
        k4 = f(x + dt * k3[0], y + dt * k3[1], z + dt * k3[2])
        x += dt / 6 * (k1[0] + 2 * k2[0] + 2 * k3[0] + k4[0])
        y += dt / 6 * (k1[1] + 2 * k2[1] + 2 * k3[1] + k4[1])
        z += dt / 6 * (k1[2] + 2 * k2[2] + 2 * k3[2] + k4[2])
    return x, y, z
def logistic(r, x, n):
    for _ in range(n): x = r * x * (1 - x)
    return x
def henon(a, b, x, y, n):
    for _ in range(n): x, y = 1 - a * x * x + y, b * x
    return x
def eca(rule, width, gens):
    row = [0] * width; row[width // 2] = 1; out = [row]
    for _ in range(gens):
        row = [(rule >> (row[(i - 1) % width] << 2 | row[i] << 1 | row[(i + 1) % width])) & 1 for i in range(width)]
        out.append(row)
    return ["".join("x" if c else "." for c in r) for r in out]
def life(grid, steps):
    h, w = len(grid), len(grid[0])
    for _ in range(steps):
        grid = [[1 if (n := sum(grid[(r + dr) % h][(c + dc) % w] for dr in (-1, 0, 1) for dc in (-1, 0, 1) if dr or dc)) == 3 or (grid[r][c] and n == 2) else 0
                 for c in range(w)] for r in range(h)]
    return grid
if __name__ == "__main__":
    print("lorenz1000", "%.12f %.12f %.12f" % rk4(lorenz(10, 28, 8 / 3), (1, 1, 1), 0.01, 1000))
    print("rossler2000", "%.12f %.12f %.12f" % rk4(rossler(0.2, 0.2, 5.7), (1, 1, 1), 0.01, 2000))
    print("logistic3.7_100", "%.15f" % logistic(3.7, 0.4, 100))
    print("henon50", "%.15f" % henon(1.4, 0.3, 0.1, 0.1, 50))
    for rule in (30, 90, 110):
        print("rule", rule, " ".join(eca(rule, 11, 5)))
    g = [[0] * 6 for _ in range(6)]; g[1][2] = g[2][3] = g[3][1] = g[3][2] = g[3][3] = 1  # glider
    print("glider4", ["".join(map(str, r)) for r in life(g, 4)])
