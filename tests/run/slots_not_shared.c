// expect: 9
int main() { int a = 1; { int b = 2; a = a + b; } { int c = 6; a = a + c; } return a; }
