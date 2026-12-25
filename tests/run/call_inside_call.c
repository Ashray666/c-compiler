// expect: 21
int twice(int x) { return x * 2; } int main() { return 1 + twice(twice(2) + twice(3)); }
