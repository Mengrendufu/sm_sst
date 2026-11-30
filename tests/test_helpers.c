#include <assert.h>
#include <stddef.h>

#include "sst_helpers.h"

typedef struct {
    char head[3];
    int  value;
    char tail[3];
} Thing;

static int array5[5];

static void test_array_nelem(void) {
    assert(ARRAY_NELEM(array5) == 5U);
    assert(ARRAY_NELEM("abc") == 4U); // the terminating NUL is counted
}

static void test_container_of(void) {
    Thing t = {{'a', 'b', 'c'}, 42, {'x', 'y', 'z'}};

    // a pointer to the middle member finds the enclosing structure
    int * const pValue = &t.value;
    assert(container_of(pValue, Thing, value) == &t);
    assert(container_of(pValue, Thing, value)->value == 42);
    assert(container_of(pValue, Thing, value)->tail[2] == 'z');

    // ... and so does a pointer to a member at the very front/back
    assert(container_of(&t.head, Thing, head) == &t);
    assert(container_of(&t.tail, Thing, tail) == &t);

    // the offset used by the macro is the real member offset
    assert(offsetof(Thing, value) > offsetof(Thing, head));
    assert(offsetof(Thing, tail) > offsetof(Thing, value));
}

int main(void) {
    test_array_nelem();
    test_container_of();
    return 0;
}
