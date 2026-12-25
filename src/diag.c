#include "diag.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

void *grow(void *data, int *capacity, int count, unsigned long item_size) {
    if (count < *capacity) return data;
    *capacity = *capacity == 0 ? 16 : *capacity * 2;
    void *bigger = realloc(data, (size_t)*capacity * item_size);
    if (!bigger) {
        fprintf(stderr, "Out of memory\n");
        exit(1);
    }
    return bigger;
}

void report(Diagnostics *diags, int line, int col, const char *format, ...) {
    diags->data = grow(diags->data, &diags->capacity, diags->count, sizeof(Diagnostic));
    Diagnostic *d = &diags->data[diags->count++];
    d->line = line;
    d->col = col;
    va_list args;
    va_start(args, format);
    vsnprintf(d->message, sizeof(d->message), format, args);
    va_end(args);
}

void free_diagnostics(Diagnostics *diags) {
    free(diags->data);
    diags->data = NULL;
    diags->count = diags->capacity = 0;
}
