// expect: 3
int main() { int r = 3; if (0) if (1) r = 1; else r = 2; return r; }
