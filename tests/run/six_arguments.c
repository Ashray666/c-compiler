// expect: 123
int f(int a, int b, int c, int d, int e, int g) { return a * 100 + b * 10 + c + (d - e) * g; } int main() { return f(1, 2, 3, 5, 5, 9); }
