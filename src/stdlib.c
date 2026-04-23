#include <stdlib.h>
#include <unistd.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

void exit(int status) {
    _exit(status);
}

void abort(void) {
    _exit(134);   /* 128 + SIGABRT(6) — matches POSIX convention              */
}

/* ---------------- userland heap ----------------
 *
 * Static 64 KiB arena in .bss — no sbrk/mmap syscall exists yet, so we pay
 * for the upper bound up front. Free-list with first-fit, split on
 * allocation, coalesce with forward neighbour on free. Good enough for
 * the scale of programs SimpleOS runs today. */

#define ARENA_SIZE (64 * 1024)

struct block {
    size_t        size;       /* total bytes including header                */
    int           is_free;
    struct block *next;
};

static uint8_t      arena[ARENA_SIZE] __attribute__((aligned(16)));
static struct block *head = NULL;

static void heap_init(void) {
    if (head) return;
    head = (struct block *) arena;
    head->size    = ARENA_SIZE;
    head->is_free = 1;
    head->next    = NULL;
}

static void split(struct block *b, size_t need) {
    if (b->size >= need + sizeof(struct block) + 16) {
        struct block *n = (struct block *) ((uint8_t *) b + need);
        n->size    = b->size - need;
        n->is_free = 1;
        n->next    = b->next;
        b->size    = need;
        b->next    = n;
    }
}

void *malloc(size_t size) {
    if (!size) return NULL;
    heap_init();
    size = (size + 15) & ~(size_t) 15;
    size_t need = size + sizeof(struct block);

    for (struct block *b = head; b; b = b->next) {
        if (b->is_free && b->size >= need) {
            split(b, need);
            b->is_free = 0;
            return (void *) ((uint8_t *) b + sizeof(struct block));
        }
    }
    return NULL;
}

void free(void *ptr) {
    if (!ptr) return;
    struct block *b = (struct block *) ((uint8_t *) ptr - sizeof(struct block));
    b->is_free = 1;

    if (b->next && b->next->is_free
        && (uint8_t *) b + b->size == (uint8_t *) b->next) {
        b->size += b->next->size;
        b->next  = b->next->next;
    }

    /* Backward coalesce — small heap, linear walk. */
    for (struct block *p = head; p && p->next; p = p->next) {
        if (p->next == b && p->is_free
            && (uint8_t *) p + p->size == (uint8_t *) b) {
            p->size += b->size;
            p->next  = b->next;
            break;
        }
    }
}

void *calloc(size_t nmemb, size_t size) {
    size_t total = nmemb * size;
    void *p = malloc(total);
    if (p) memset(p, 0, total);
    return p;
}

void *realloc(void *ptr, size_t size) {
    if (!ptr) return malloc(size);
    if (!size) { free(ptr); return NULL; }

    struct block *b = (struct block *) ((uint8_t *) ptr - sizeof(struct block));
    size_t old_payload = b->size - sizeof(struct block);
    if (old_payload >= size) return ptr;

    void *np = malloc(size);
    if (!np) return NULL;
    memcpy(np, ptr, old_payload);
    free(ptr);
    return np;
}
