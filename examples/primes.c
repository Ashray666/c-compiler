/* Prints the prime numbers below 50. putchar is the only function it doesn't define itself. */
int putchar(int c);

int print(int n) {
    if (n > 9) print(n / 10);
    return putchar(48 + n % 10);
}

int main() {
    int n = 2;
    while (n < 50) {
        int d = 2;
        while (n % d != 0) d = d + 1;
        if (d == n) { print(n); putchar(32); }
        n = n + 1;
    }
    putchar(10);
    return 0;
}
