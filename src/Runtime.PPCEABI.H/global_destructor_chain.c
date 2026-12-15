#include "global_destructor_chain.h"

#define DESTROY_COMPLETE_OBJECT (-1)

struct __global_destructor_node {
    struct __global_destructor_node* next;
    void (*destroy)(void* object, short destructionMode);
    void* object;
};

struct __global_destructor_node* __global_destructor_chain;

void __destroy_global_chain(void)
{
    struct __global_destructor_node* node;

    while (__global_destructor_chain != 0) {
        node = __global_destructor_chain;
        __global_destructor_chain = node->next;
        (*node->destroy)(node->object, DESTROY_COMPLETE_OBJECT);
    }
}
