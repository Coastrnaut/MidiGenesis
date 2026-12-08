// Planted (MG-966): a tiny "new source" for the map lint; ids appear once each as string literals.
void planted(bool a, bool b) {
    check(a, "TINY-001", "value is good");
    check(b, "TINY-002", "input present");
}
