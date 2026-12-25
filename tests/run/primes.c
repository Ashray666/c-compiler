// expect: 0
// prints: "2 3 5 7 11 13 17 19 23 29\n"
int putchar(int c);
int print(int n) {
    if (n > 9) print(n / 10);
    putchar(48 + n % 10);
    return 0;
}
int prime(int n) {
    int d = 2;
    while (d * d <= n) {
        if (n % d == 0) return 0;
        d = d + 1;
    }
    return 1;
}
int main() {
    int n = 2;
    while (n < 30) {
        if (prime(n)) {
            if (n > 2) putchar(32);
            print(n);
        }
        n = n + 1;
    }
    putchar(10);
    return 0;
}
