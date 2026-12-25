// expect: 1
int boom(int x) { return 1 / x; }
int main() { int zero = 0; return (zero && boom(zero)) == 0; }
