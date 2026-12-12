// clean oracle (MG-1004): standard library only
#include <vector>
int main() { std::vector<int> v{1}; return v.empty() ? 1 : 0; }
