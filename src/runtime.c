#include "object.h"

#include <stdlib.h>

static int runtime_require_registered(Runtime *runtime, Object *obj) {
    if (runtime == NULL || obj == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return -1;
    }
    if (!runtime_is_registered(runtime, obj)) {
        object_set_error(ERROR_KIND_DANGLING);
        return -1;
    }
    if (runtime->strict_mode == 1 && (obj->vtable == NULL || obj->ref_count == 0)) {
        object_set_error(ERROR_KIND_DANGLING);
        return -1;
    }
    return 0;
}

Runtime *runtime_create(uint8_t strict_mode) {
    Runtime *runtime = (Runtime *)calloc(1, sizeof(Runtime));

    if (runtime == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return NULL;
    }

    runtime->objects = NULL;
    runtime->count = 0;
    runtime->strict_mode = strict_mode;
    object_clear_error();
    return runtime;
}

void runtime_destroy(Runtime *runtime) {
    if (runtime == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return;
    }

    while (runtime->count > 0) {
        Object *obj = runtime->objects[runtime->count - 1];
        uint32_t refs = obj != NULL ? obj->ref_count : 0;

        if (runtime_unregister_object(runtime, obj) != 0) {
            runtime->count--;
            continue;
        }

        if (obj != NULL && refs > 1) {
            (void)object_release(obj);
        }
    }

    free(runtime->objects);
    runtime->objects = NULL;
    free(runtime);
    object_clear_error();
}

int runtime_is_registered(const Runtime *runtime, const Object *obj) {
    size_t index;

    if (runtime == NULL || obj == NULL) {
        return 0;
    }

    for (index = 0; index < runtime->count; index++) {
        if (runtime->objects[index] == obj) {
            return 1;
        }
    }

    return 0;
}

int runtime_register_object(Runtime *runtime, Object *obj) {
    Object **expanded = NULL;

    if (runtime == NULL || obj == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return -1;
    }
    if (runtime_is_registered(runtime, obj)) {
        object_clear_error();
        return 0;
    }

    expanded = (Object **)realloc(runtime->objects, (runtime->count + 1) * sizeof(Object *));
    if (expanded == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return -1;
    }

    runtime->objects = expanded;
    runtime->objects[runtime->count] = obj;
    runtime->count++;
    object_retain(obj);
    object_clear_error();
    return 0;
}

int runtime_unregister_object(Runtime *runtime, Object *obj) {
    size_t index;
    int release_status;

    if (runtime == NULL || obj == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return -1;
    }
    if (!runtime_is_registered(runtime, obj)) {
        object_set_error(ERROR_KIND_UNREGISTERED);
        return -1;
    }

    for (index = 0; index < runtime->count; index++) {
        if (runtime->objects[index] == obj) {
            /* Release only after the slot is found: the release may free
             * obj, and reading a pointer to freed memory is undefined. */
            release_status = object_release(obj);
            if (release_status != 0) {
                return -1;
            }
            runtime->objects[index] = runtime->objects[runtime->count - 1];
            runtime->count--;
            if (runtime->count == 0) {
                free(runtime->objects);
                runtime->objects = NULL;
            }
            object_clear_error();
            return 0;
        }
    }

    object_set_error(ERROR_KIND_RUNTIME);
    return -1;
}

int runtime_print_object(Runtime *runtime, Object *obj) {
    if (runtime_require_registered(runtime, obj) != 0) {
        return -1;
    }
    return object_print(obj);
}

Object *runtime_clone_object(Runtime *runtime, Object *obj) {
    Object *cloned;

    if (runtime_require_registered(runtime, obj) != 0) {
        return NULL;
    }

    cloned = object_clone(obj);
    if (cloned == NULL) {
        return NULL;
    }

    if (runtime_register_object(runtime, cloned) != 0) {
        (void)object_release(cloned);
        return NULL;
    }

    return cloned;
}

int runtime_destroy_object(Runtime *runtime, Object *obj) {
    uint32_t refs;

    if (runtime_require_registered(runtime, obj) != 0) {
        return -1;
    }

    refs = obj->ref_count;
    if (runtime_unregister_object(runtime, obj) != 0) {
        return -1;
    }

    if (refs > 1) {
        return object_release(obj);
    }

    object_clear_error();
    return 0;
}
