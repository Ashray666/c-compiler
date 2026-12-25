// expect: 12
int main() { int i = 0; int t = 0; while (i < 3) { int j = 0; while (j < 4) { t = t + 1; j = j + 1; } i = i + 1; } return t; }
