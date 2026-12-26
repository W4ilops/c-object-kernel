# C Object Kernel (Capability-Based Runtime in C)

## Purpose
C has no native classes, inheritance, or virtual methods. This project provides a manual abstraction layer built from C primitives to model object-oriented runtime behavior. It is designed for systems programming education and for understanding kernel-style object design and control flow.

## Core Concept
An object is defined as `struct data + vtable pointer + capability mask`.
Dynamic dispatch is implemented with function pointers stored in a vtable.
Inheritance is simulated with struct embedding, where derived structs place the base object as the first member.

## Architecture
The runtime centers on a base `Object` type and an `ObjectVTable`
(declared in `src/object.h`). Polymorphic operations (`destroy`, `print`,
`clone`) are dispatched through vtable entries.

```c
typedef struct {
    void (*destroy)(Object *);
    void (*print)(Object *);
    Object *(*clone)(Object *);
} ObjectVTable;

struct Object {
    ObjectVTable *vtable;
    uint32_t capabilities;
    uint64_t type_id;      /* e.g. TYPE_ID_MEMORY_OBJECT */
    uint32_t ref_count;
};

struct MemoryObject {
    Object base;   /* embedded base for inheritance simulation */
    int *data;
    size_t size;
};
```

`object_print`, `object_clone` and the final `object_release` dispatch through the
vtable. Element access (`memory_object_read`, `memory_object_write`,
`memory_object_exec`) is type-specific and called directly, with the same
capability checks.

## Capability System
The runtime defines capability bits:

```c
enum {
    CAP_READ  = 1u << 0,
    CAP_WRITE = 1u << 1,
    CAP_CLONE = 1u << 2,
    CAP_EXEC  = 1u << 3
};
```

Every operation validates required capabilities before execution
(read/print need `CAP_READ`, write needs `CAP_WRITE`, clone needs `CAP_CLONE`,
exec needs `CAP_EXEC`). Releasing the last reference currently also requires
`CAP_WRITE`.
On capability failure, the runtime returns an error code or `NULL`; it does not proceed with undefined behavior.

## Memory Object
`MemoryObject` represents a heap-backed array of `int` (`size` elements).
`clone` performs a deep copy of metadata and buffer content.
`destroy` frees owned memory exactly once and clears internal state to prevent reuse.
`ref_count` tracks shared ownership (`object_retain` / `object_release`); the
vtable `destroy` runs when it reaches zero.

## Runtime Layer
`Runtime` keeps a registry of objects for lookup, diagnostics and controlled teardown
(`runtime_register_object`, `runtime_print_object`, `runtime_clone_object`,
`runtime_destroy_object`, `runtime_destroy`). Registering an object retains it.
With `strict_mode` set, the runtime additionally rejects objects that have a NULL
vtable or a zero reference count.
Building with `-DDEBUG_KERNEL=1` logs create, clone, destroy and capability-check
failures to stderr.

## Build and test
`make` (the default target is `test`) builds `tests/object_kernel_test` and runs it:

```sh
make
```

```text
test result: ok. 100% passed; 0 failed
```

## Example Usage
Compiles against `src/` (`cc -std=c11 -Isrc example.c src/*.c`):

```c
#include <stdio.h>

#include "object.h"

int main(void) {
    MemoryObject *m = memory_object_create(4, CAP_READ | CAP_WRITE | CAP_CLONE);
    if (m == NULL) return 1;

    if (memory_object_write(m, 0, 42) != 0) {        /* needs CAP_WRITE */
        object_release((Object *)m);
        return 1;
    }

    Object *copy = object_clone((Object *)m);        /* vtable clone, needs CAP_CLONE */
    if (copy == NULL) {
        object_release((Object *)m);
        return 1;
    }

    int value = 0;
    memory_object_read((MemoryObject *)copy, 0, &value);  /* deep copy: value == 42 */
    printf("copy[0] = %d\n", value);
    object_print(copy);                              /* vtable print, needs CAP_READ */

    object_release(copy);                            /* last reference -> vtable destroy */
    object_release((Object *)m);
    return 0;
}
```

## Constraints
- pure C only
- no C++
- no external dependencies
- no undefined behavior in core runtime
- polymorphic operations go through vtables

## Limitations
- no full GC
- no thread safety
- no kernel integration
- minimal security model only

## License
MIT License

Copyright (c) 2026

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
