#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    printf("Hello from libc!\n");
    printf("printf test: %s, %d + %d = %d, hex %x, ptr %p\n",
           "SimpleOS", 2, 3, 2 + 3, 0xcafe, (void *) main);

    char *buf = malloc(128);
    if (!buf) {
        printf("malloc failed\n");
        return 1;
    }

    snprintf(buf, 128, "malloc returned %p (%zu bytes)\n", buf, (size_t) 128);
    printf("%s", buf);

    strcpy(buf, "round-trip through buf and free\n");
    printf("%s", buf);
    free(buf);

    return 0;
}
