// expect: 12
int main() { int x = 1; { int x = 10; x = x + 1; { int y = x; x = y; } } int z = 11; return x + z; }
