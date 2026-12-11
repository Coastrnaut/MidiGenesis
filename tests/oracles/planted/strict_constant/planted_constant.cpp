// Planted negative case of governance.oracle_independence (MG-1047, rule (b)): holds an 8+ digit literal that also
// occurs in a product statistics header (found with a literal-only grep) and is not on constants.txt. Never built.
int main() {
    const double planted = 1.5707963267948966;
    return planted > 0.0 ? 0 : 1;
}
