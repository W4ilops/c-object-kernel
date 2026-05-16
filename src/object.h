#ifndef OBJECT_KERNEL_OBJECT_H
#define OBJECT_KERNEL_OBJECT_H

#include <stddef.h>
#include <stdint.h>

typedef struct Object Object;
typedef struct Runtime Runtime;
typedef struct MemoryObject MemoryObject;

typedef struct {
    void (*destroy)(Object *);
    void (*print)(Object *);
    Object *(*clone)(Object *);
} ObjectVTable;

struct Object {
    ObjectVTable *vtable;
    uint32_t capabilities;
    uint64_t type_id;
    uint32_t ref_count;
};

struct MemoryObject {
    Object base;
    int *data;
    size_t size;
};

struct Runtime {
    Object **objects;
    size_t count;
    uint8_t strict_mode;
};

enum {
    CAP_READ = 1u << 0,
    CAP_WRITE = 1u << 1,
    CAP_CLONE = 1u << 2,
    CAP_EXEC = 1u << 3
};

#define TYPE_ID_MEMORY_OBJECT UINT64_C(0x4D454D4F424A4543)

#define ERROR_KIND_NONE "none"
#define ERROR_KIND_RUNTIME "runtime_error"
#define ERROR_KIND_CAP_VIOLATION "capability_violation"
#define ERROR_KIND_DANGLING "dangling_object"
#define ERROR_KIND_UNREGISTERED "object_not_registered"

#define LOG_CREATE "LOG_CREATE"
#define LOG_CLONE "LOG_CLONE"
#define LOG_DESTROY "LOG_DESTROY"
#define LOG_CAP_CHECK_FAIL "LOG_CAP_CHECK_FAIL"

const char *object_error_kind(void);
void object_set_error(const char *error_kind);
void object_clear_error(void);
void object_kernel_log(const char *event, const Object *obj);

#if defined(DEBUG_KERNEL) && DEBUG_KERNEL == 1
#define KERNEL_LOG(event, obj) object_kernel_log((event), (obj))
#else
#define KERNEL_LOG(event, obj) ((void)0)
#endif

void object_init(Object *obj, ObjectVTable *vtable, uint32_t capabilities, uint64_t type_id);
int object_has_capability(const Object *obj, uint32_t capability);
int object_require_capability(const Object *obj, uint32_t capability);
void object_retain(Object *obj);
int object_release(Object *obj);
int object_print(Object *obj);
Object *object_clone(Object *obj);
int object_exec_guard(const Object *obj);

MemoryObject *memory_object_create(size_t size, uint32_t capabilities);
int memory_object_read(const MemoryObject *mem, size_t index, int *out_value);
int memory_object_write(MemoryObject *mem, size_t index, int value);
int memory_object_exec(MemoryObject *mem, int (*operation)(int));
void mem_print(Object *obj);
Object *mem_clone(Object *obj);
void mem_destroy(Object *obj);

Runtime *runtime_create(uint8_t strict_mode);
void runtime_destroy(Runtime *runtime);
int runtime_register_object(Runtime *runtime, Object *obj);
int runtime_unregister_object(Runtime *runtime, Object *obj);
int runtime_is_registered(const Runtime *runtime, const Object *obj);
int runtime_print_object(Runtime *runtime, Object *obj);
Object *runtime_clone_object(Runtime *runtime, Object *obj);
int runtime_destroy_object(Runtime *runtime, Object *obj);

#endif
