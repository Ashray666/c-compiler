// Sample C subset program for front-end validation
int main(int argc) {
    int sum = 0;
    int i = 1;

    while (i <= argc) {
        if (i != 3) {
            sum = sum + i * 2;
        } else {
            sum = sum - 1;
        }
        i = i + 1;
    }

    return sum;
}
