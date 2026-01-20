#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define MAX(x, y) ((x) >= (y) ? (x) : (y))

typedef struct BufHdr {
    size_t len;
    size_t cap;
    char buf[];
} BufHdr;

/* Grab the offset in bytes of member in struct 'type'.
 * Works by casting null to a pointer of type, accessing member,
 * then grabbing the address, and casting to size_t. 
 *
 * There is also an implementation in stddef.h, but this is cool to have! */
#define offsetof(type, member) ((size_t)&(((type *)0)->member))

/* buf is pointing to the actual char buf[] part of the struct.
 * We are moving backwards in memory to get the start of the header. 
 *
 * Follows naming convention of dunder for private/helper macros,
 * single under for actual api macros. */
#define buf__hdr(b) ((BufHdr *)((char *)b - offsetof(BufHdr, buf)))
#define buf__fits(b, n) (buf_len(b)+(n) <= buf_cap(b))
#define buf__fit(b, n) (buf__fits(b, n) ? 0 : ((b) = (buf__grow((b), buf_len(b)+(n), sizeof(*(b))))))

/* ======================= Stretchy Buf API ========================== */
#define buf_len(b) ((b) ? buf__hdr(b)->len : 0)
#define buf_cap(b) ((b) ? buf__hdr(b)->cap : 0)

/* Comma operator is a lightweight way to execute
 * multiple semi-colon expressions. 
 *
 * Originally, tried to do buf_len(b)++, but can't do since buf_len is an expression,
 * not l-value. */
#define buf_push(b, x) (buf__fit(b, 1), (b)[buf_len(b)] = (x), (b) ? (buf__hdr(b)->len++) : 0)
#define buf_free(b) ((b) ? free(buf__hdr(b)) : 0)

/* buf__grow is defined as a function instead of a macro, since it shouldn't execute often. 
 * If we have it as a macro, since we will use buf_push a lot, instruction cache will be
 * polluted with grow, even though it's rarely used. */
void *buf__grow(const void *buf, size_t new_len, size_t elem_size) {
    size_t new_cap = MAX(2*buf_cap(buf), new_len);
    assert(new_len <= new_cap);

    // Need to fit the header as well as the new buf
    size_t new_size = offsetof(BufHdr, buf) + new_cap*elem_size;

    BufHdr *new_hdr;
    if (buf) {
        new_hdr = realloc(buf__hdr(buf), new_size);
    } else {
        new_hdr = malloc(new_size);
        new_hdr->len = 0;
    }
    new_hdr->cap = new_cap;

    return new_hdr->buf;
}

int main(void) {
    // Strings!
    char **sbuf = NULL;

    /* strdup allocates memory for these strings
     * these pointers are then stored in our char **buf. */
    buf_push(sbuf, strdup("Hello world"));
    buf_push(sbuf, strdup("This is really cool"));
    for (int i = 0; i < buf_len(sbuf); i++) {
        printf("%s\n", sbuf[i]);
    }
    buf_free(sbuf);

    // Integers
    int *ibuf = NULL;

    /* Apparently this is an idiomatic alternative
     * for a defined constant for integers. */
    enum { N = 1024 };
    for (int i = 0; i < N; i++) {
        buf_push(ibuf, i);
    }
    assert(buf_len(ibuf) == N);

    for (int i = 0; i < buf_len(ibuf); i++) {
        assert(ibuf[i] == i);
    }
    buf_free(ibuf);

    return 0;
}
