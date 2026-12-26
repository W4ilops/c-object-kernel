#include "object.h"

#undef NDEBUG /* the checks below call the code under test */
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int increment(int value) {
    return value + 1;
}

int main(void) {
    int value = 0;
    Runtime *runtime = NULL;
    MemoryObject *read_only = memory_object_create(1, CAP_READ);
    MemoryObject *mem = NULL;
    MemoryObject *clone = NULL;
    Object *clone_runtime = NULL;

    assert(read_only != NULL);
    assert(memory_object_write(read_only, 0, 7) == -1);
    assert(strcmp(object_error_kind(), ERROR_KIND_CAP_VIOLATION) == 0);
    read_only->base.capabilities |= CAP_WRITE;
    assert(object_release((Object *)read_only) == 0);

    mem = memory_object_create(3, CAP_READ | CAP_WRITE | CAP_CLONE | CAP_EXEC);
    assert(mem != NULL);
    assert(mem->base.ref_count == 1);
    assert(memory_object_write(mem, 0, 42) == 0);
    assert(memory_object_read(mem, 0, &value) == 0);
    assert(value == 42);

    clone = (MemoryObject *)object_clone((Object *)mem);
    assert(clone != NULL);
    assert(clone->base.ref_count == 1);
    assert(memory_object_write(clone, 0, 9) == 0);
    assert(memory_object_exec(clone, increment) == 0);
    assert(memory_object_read(clone, 0, &value) == 0);
    assert(value == 10);
    assert(memory_object_read(mem, 0, &value) == 0);
    assert(value == 42);

    runtime = runtime_create(1);
    assert(runtime != NULL);
    assert(runtime_print_object(runtime, (Object *)mem) == -1);
    assert(strcmp(object_error_kind(), ERROR_KIND_DANGLING) == 0);

    assert(runtime_register_object(runtime, (Object *)mem) == 0);
    assert(runtime_register_object(runtime, (Object *)clone) == 0);
    assert(runtime_print_object(runtime, (Object *)mem) == 0);

    clone_runtime = runtime_clone_object(runtime, (Object *)mem);
    assert(clone_runtime != NULL);
    assert(runtime_destroy_object(runtime, clone_runtime) == 0);

    assert(runtime_destroy_object(runtime, (Object *)clone) == 0);
    assert(runtime_destroy_object(runtime, (Object *)mem) == 0);
    assert(runtime_print_object(runtime, (Object *)mem) == -1);
    runtime_destroy(runtime);

    puts("test result: ok. 100% passed; 0 failed");
    return 0;
}
