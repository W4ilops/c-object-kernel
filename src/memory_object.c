#include "object.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static ObjectVTable MEMORY_OBJECT_VTABLE = {
    .destroy = mem_destroy,
    .print = mem_print,
    .clone = mem_clone
};

static MemoryObject *memory_object_from_base(Object *obj) {
    if (obj == NULL || obj->type_id != TYPE_ID_MEMORY_OBJECT) {
        object_set_error(ERROR_KIND_RUNTIME);
        return NULL;
    }
    return (MemoryObject *)obj;
}

MemoryObject *memory_object_create(size_t size, uint32_t capabilities) {
    MemoryObject *mem = (MemoryObject *)calloc(1, sizeof(MemoryObject));
    if (mem == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return NULL;
    }

    if (size > 0) {
        mem->data = (int *)calloc(size, sizeof(int));
        if (mem->data == NULL) {
            free(mem);
            object_set_error(ERROR_KIND_RUNTIME);
            return NULL;
        }
    }

    object_init(&mem->base, &MEMORY_OBJECT_VTABLE, capabilities, TYPE_ID_MEMORY_OBJECT);
    mem->size = size;
    object_retain(&mem->base);
    object_clear_error();
    KERNEL_LOG(LOG_CREATE, &mem->base);
    return mem;
}

int memory_object_read(const MemoryObject *mem, size_t index, int *out_value) {
    if (mem == NULL || out_value == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return -1;
    }
    if (index >= mem->size) {
        object_set_error(ERROR_KIND_RUNTIME);
        return -1;
    }
    if (object_require_capability(&mem->base, CAP_READ) != 0) {
        return -1;
    }

    *out_value = mem->data[index];
    object_clear_error();
    return 0;
}

int memory_object_write(MemoryObject *mem, size_t index, int value) {
    if (mem == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return -1;
    }
    if (index >= mem->size) {
        object_set_error(ERROR_KIND_RUNTIME);
        return -1;
    }
    if (object_require_capability(&mem->base, CAP_WRITE) != 0) {
        return -1;
    }

    mem->data[index] = value;
    object_clear_error();
    return 0;
}

int memory_object_exec(MemoryObject *mem, int (*operation)(int)) {
    size_t index;

    if (mem == NULL || operation == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return -1;
    }
    if (object_exec_guard(&mem->base) != 0) {
        return -1;
    }
    if (object_require_capability(&mem->base, CAP_WRITE) != 0) {
        return -1;
    }

    for (index = 0; index < mem->size; index++) {
        mem->data[index] = operation(mem->data[index]);
    }

    object_clear_error();
    return 0;
}

void mem_print(Object *obj) {
    size_t index;
    MemoryObject *mem = memory_object_from_base(obj);

    if (mem == NULL) {
        return;
    }
    if (object_require_capability(obj, CAP_READ) != 0) {
        return;
    }

    printf("MemoryObject(type=%" PRIu64 ", size=%zu, ref_count=%" PRIu32 ", data=[",
           mem->base.type_id,
           mem->size,
           mem->base.ref_count);

    for (index = 0; index < mem->size; index++) {
        printf("%d", mem->data[index]);
        if (index + 1 < mem->size) {
            printf(", ");
        }
    }
    printf("])\n");
    object_clear_error();
}

Object *mem_clone(Object *obj) {
    MemoryObject *source = memory_object_from_base(obj);
    MemoryObject *cloned;

    if (source == NULL) {
        return NULL;
    }
    if (object_require_capability(obj, CAP_CLONE) != 0) {
        return NULL;
    }

    cloned = memory_object_create(source->size, source->base.capabilities);
    if (cloned == NULL) {
        return NULL;
    }

    if (source->size > 0) {
        memcpy(cloned->data, source->data, source->size * sizeof(int));
    }

    object_clear_error();
    return (Object *)cloned;
}

void mem_destroy(Object *obj) {
    MemoryObject *mem = memory_object_from_base(obj);

    if (mem == NULL) {
        return;
    }
    if (object_require_capability(obj, CAP_WRITE) != 0) {
        return;
    }

    free(mem->data);
    mem->data = NULL;
    mem->size = 0;
    mem->base.vtable = NULL;
    mem->base.capabilities = 0;
    mem->base.type_id = 0;
    free(mem);
    object_clear_error();
}
