#include "object.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static const char *g_error_kind = ERROR_KIND_NONE;

const char *object_error_kind(void) {
    return g_error_kind;
}

void object_set_error(const char *error_kind) {
    if (error_kind == NULL) {
        g_error_kind = ERROR_KIND_RUNTIME;
        return;
    }
    g_error_kind = error_kind;
}

void object_clear_error(void) {
    g_error_kind = ERROR_KIND_NONE;
}

void object_kernel_log(const char *event, const Object *obj) {
    uint64_t type_id = 0;
    uint32_t capabilities = 0;

    if (obj != NULL) {
        type_id = obj->type_id;
        capabilities = obj->capabilities;
    }

    fprintf(stderr, "[OBJ_KERNEL] %s type=%" PRIu64 " cap=%" PRIu32 "\n", event, type_id, capabilities);
}

void object_init(Object *obj, ObjectVTable *vtable, uint32_t capabilities, uint64_t type_id) {
    if (obj == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return;
    }

    obj->vtable = vtable;
    obj->capabilities = capabilities;
    obj->type_id = type_id;
    obj->ref_count = 0;
}

int object_has_capability(const Object *obj, uint32_t capability) {
    if (obj == NULL) {
        return 0;
    }
    return (obj->capabilities & capability) == capability;
}

int object_require_capability(const Object *obj, uint32_t capability) {
    if (obj == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return -1;
    }

    if (!object_has_capability(obj, capability)) {
        object_set_error(ERROR_KIND_CAP_VIOLATION);
        KERNEL_LOG(LOG_CAP_CHECK_FAIL, obj);
        return -1;
    }

    return 0;
}

void object_retain(Object *obj) {
    if (obj == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return;
    }
    if (obj->ref_count == UINT32_MAX) {
        object_set_error(ERROR_KIND_RUNTIME);
        return;
    }
    obj->ref_count++;
}

int object_release(Object *obj) {
    if (obj == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return -1;
    }
    if (obj->ref_count == 0) {
        object_set_error(ERROR_KIND_DANGLING);
        return -1;
    }

    if (obj->ref_count == 1 && object_require_capability(obj, CAP_WRITE) != 0) {
        return -1;
    }

    obj->ref_count--;
    if (obj->ref_count > 0) {
        return 0;
    }

    if (obj->vtable == NULL || obj->vtable->destroy == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return -1;
    }

    KERNEL_LOG(LOG_DESTROY, obj);
    object_clear_error();
    obj->vtable->destroy(obj);
    if (strcmp(object_error_kind(), ERROR_KIND_NONE) != 0) {
        return -1;
    }

    return 0;
}

int object_print(Object *obj) {
    if (obj == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return -1;
    }
    if (obj->vtable == NULL || obj->vtable->print == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return -1;
    }
    if (object_require_capability(obj, CAP_READ) != 0) {
        return -1;
    }

    object_clear_error();
    obj->vtable->print(obj);
    return strcmp(object_error_kind(), ERROR_KIND_NONE) == 0 ? 0 : -1;
}

Object *object_clone(Object *obj) {
    Object *cloned = NULL;

    if (obj == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return NULL;
    }
    if (obj->vtable == NULL || obj->vtable->clone == NULL) {
        object_set_error(ERROR_KIND_RUNTIME);
        return NULL;
    }
    if (object_require_capability(obj, CAP_CLONE) != 0) {
        return NULL;
    }

    object_clear_error();
    cloned = obj->vtable->clone(obj);
    if (cloned == NULL) {
        if (strcmp(object_error_kind(), ERROR_KIND_NONE) == 0) {
            object_set_error(ERROR_KIND_RUNTIME);
        }
        return NULL;
    }

    KERNEL_LOG(LOG_CLONE, cloned);
    return cloned;
}

int object_exec_guard(const Object *obj) {
    return object_require_capability(obj, CAP_EXEC);
}
