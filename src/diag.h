#ifndef DIAG_H
#define DIAG_H

/* One mistake in the source, at the place where it was noticed. */
typedef struct {
    int line;
    int col;
    char message[192];
} Diagnostic;

typedef struct {
    Diagnostic *data;
    int count;
    int capacity;
} Diagnostics;

void report(Diagnostics *diags, int line, int col, const char *format, ...);
void free_diagnostics(Diagnostics *diags);

/* realloc that stops the program when there's no memory left. */
void *grow(void *data, int *capacity, int count, unsigned long item_size);

#endif
