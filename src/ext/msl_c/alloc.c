#include <libc/stddef.h>
#include <libc/stdlib.h>
#include <libc/string.h>

#include "../../Runtime.PPCEABI.H/GCN_mem_alloc.h"
#include "critical_regions.h"

typedef unsigned long mem_size;

static const mem_size max_fix_pool_size = 68;
static const mem_size fix_pool_sizes[] = {4, 12, 20, 36, 52, max_fix_pool_size};
static const mem_size num_fix_pools = sizeof(fix_pool_sizes) / sizeof(mem_size);

typedef struct Block {
    struct Block *prev_;
    struct Block *next_;
    mem_size max_size_;
    mem_size size_;
} Block;

typedef struct SubBlock {
    mem_size size_;
    mem_size tagged_block_;
    struct SubBlock *prev_;
    struct SubBlock *next_;
} SubBlock;

struct FixSubBlock;

typedef struct FixBlock {
    struct FixBlock *prev_;
    struct FixBlock *next_;
    mem_size client_size_;
    struct FixSubBlock *start_;
    mem_size n_allocated_;
} FixBlock;

typedef struct FixSubBlock {
    FixBlock *block_;
    struct FixSubBlock *next_;
} FixSubBlock;

typedef struct FixStart {
    FixBlock *tail_;
    FixBlock *head_;
} FixStart;

typedef struct __mem_pool {
    Block *start_;
    FixStart fix_start[num_fix_pools];
} __mem_pool;

static const mem_size Block_overhead = sizeof(Block) + sizeof(mem_size) + sizeof(SubBlock *);
static const mem_size SubBlock_header_size = offsetof(SubBlock, prev_);
static const mem_size SubBlock_overhead = SubBlock_header_size;
static const mem_size FixSubBlock_header_size = offsetof(FixSubBlock, next_);

enum SubBlockAllocationFlags {
    SUBBLOCK_ALLOCATED = 0x02,
    SUBBLOCK_PREV_ALLOCATED = 0x04
};

static const mem_size size_mask = 0xFFFFFFF8;
static const mem_size variable_pool_flag = 0x01;

#define has_variable_pool_tag(ptr) (*(mem_size *)((char *)(ptr) - FixSubBlock_header_size) & variable_pool_flag)
#define SubBlock_size(ths) ((ths)->size_ & size_mask)
#define SubBlock_block(ths) ((Block *)((ths)->tagged_block_ & ~variable_pool_flag))
#define SubBlock_is_free(ths) (!((ths)->size_ & SUBBLOCK_ALLOCATED))
#define SubBlock_footer(ths, sz) (((mem_size *)((char *)(ths) + (sz)))[-1])
#define SubBlock_prev_footer(ths) (((const mem_size *)(ths))[-1])

#define SubBlock_attach_prev(ths, predecessor) \
    do { \
        (ths)->prev_ = (predecessor); \
        (ths)->prev_->next_ = (ths); \
    } while (0)

static inline void SubBlock_set_free(SubBlock *sb)
{
    mem_size size = SubBlock_size(sb);

    sb->size_ &= ~SUBBLOCK_ALLOCATED;
    ((SubBlock *)((char *)sb + size))->size_ &= ~SUBBLOCK_PREV_ALLOCATED;
    SubBlock_footer(sb, size) = size;
}

#define SubBlock_set_size(ths, sz) \
    do { \
        (ths)->size_ &= ~size_mask; \
        (ths)->size_ |= (sz) & size_mask; \
        if (SubBlock_is_free(ths)) \
            SubBlock_footer(ths, sz) = (sz); \
    } while (0)

#define SubBlock_from_pointer(ptr) ((SubBlock *)((char *)(ptr) - SubBlock_header_size))
#define Block_size(ths) ((ths)->size_ & size_mask)
#define Block_free_list_slot(ths) ((SubBlock **)((char *)(ths) + Block_size(ths) - sizeof(SubBlock *)))

static inline int Block_empty(const Block *bp)
{
    const SubBlock *first = (const SubBlock *)(bp + 1);

    return SubBlock_is_free(first) && SubBlock_size(first) == Block_size(bp) - Block_overhead;
}

#define FixSubBlock_from_pointer(ptr) ((FixSubBlock *)((char *)(ptr) - FixSubBlock_header_size))
#define FixBlock_client_size(ths) ((ths)->client_size_)
#define FixSubBlock_client_size(ths) (FixBlock_client_size((ths)->block_))

static inline mem_size allocation_client_size(void *ptr)
{
    return !has_variable_pool_tag(ptr) ? FixSubBlock_client_size(FixSubBlock_from_pointer(ptr))
                                       : SubBlock_size(SubBlock_from_pointer(ptr)) - SubBlock_overhead;
}

void __pool_free(__mem_pool *pool, void *ptr);
void deallocate_from_fixed_pools(__mem_pool *pool, void *ptr, mem_size size);
static void deallocate_from_var_pools(__mem_pool *pool, void *ptr);

static inline SubBlock *SubBlock_merge_prev(SubBlock *sb, SubBlock **start)
{
    mem_size prev_size;
    SubBlock *prev;

    if (!(sb->size_ & SUBBLOCK_PREV_ALLOCATED)) {
        prev_size = SubBlock_prev_footer(sb);
        if (prev_size & SUBBLOCK_ALLOCATED)
            return sb;

        prev = (SubBlock *)((char *)sb - prev_size);
        SubBlock_set_size(prev, prev_size + SubBlock_size(sb));

        if (*start == sb)
            *start = (*start)->next_;
        SubBlock_attach_prev(sb->next_, sb->prev_);
        return prev;
    }
    return sb;
}

static inline void SubBlock_merge_next(SubBlock *sb, SubBlock **start)
{
    SubBlock *next;

    next = (SubBlock *)((char *)sb + SubBlock_size(sb));
    if (SubBlock_is_free(next)) {
        mem_size size = SubBlock_size(sb) + SubBlock_size(next);
        SubBlock *successor;

        SubBlock_set_size(sb, size);
        successor = (SubBlock *)((char *)sb + size);
        if (SubBlock_is_free(sb))
            successor->size_ &= ~SUBBLOCK_PREV_ALLOCATED;
        else
            successor->size_ |= SUBBLOCK_PREV_ALLOCATED;

        if (*start == next)
            *start = (*start)->next_;
        if (*start == next)
            *start = NULL;
        next->next_->prev_ = next->prev_;
        next->prev_->next_ = next->next_;
    }
}

static inline void Block_link(Block *bp, SubBlock *sb)
{
    SubBlock **start;

    SubBlock_set_free(sb);
    start = Block_free_list_slot(bp);
    if (*start != NULL) {
        SubBlock_attach_prev(sb, (*start)->prev_);
        sb->next_ = *start;
        (*start)->prev_ = sb;
        *start = sb;
        *start = SubBlock_merge_prev(*start, start);
        SubBlock_merge_next(*start, start);
    } else {
        *start = sb;
        sb->prev_ = sb;
        sb->next_ = sb;
    }
    if (bp->max_size_ < SubBlock_size(*start))
        bp->max_size_ = SubBlock_size(*start);
}

static inline void __unlink(__mem_pool *pool, Block *bp)
{
    Block *next = bp->next_;

    if (next == bp)
        next = NULL;
    if (pool->start_ == bp)
        pool->start_ = next;
    if (next != NULL) {
        next->prev_ = bp->prev_;
        next->prev_->next_ = next;
    }
    bp->next_ = NULL;
    bp->prev_ = NULL;
}

static inline void __init_pool_obj(__mem_pool *pool)
{
    memset(pool, 0, sizeof(*pool));
}

static inline __mem_pool *get_malloc_pool(void)
{
    static __mem_pool protopool;
    static unsigned char init;

    if (!init) {
        __init_pool_obj(&protopool);
        init = 1;
    }
    return &protopool;
}

void free(void *ptr)
{
    __begin_critical_region(malloc_pool_access);
    __pool_free(get_malloc_pool(), ptr);
    __end_critical_region(malloc_pool_access);
}

void __pool_free(__mem_pool *pool, void *ptr)
{
    mem_size size;

    if (ptr == NULL)
        return;
    size = allocation_client_size(ptr);

    if (size <= max_fix_pool_size)
        deallocate_from_fixed_pools(pool, ptr, size);
    else
        deallocate_from_var_pools(pool, ptr);
}

void deallocate_from_fixed_pools(__mem_pool *pool, void *ptr, mem_size size)
{
    mem_size i = 0;
    FixSubBlock *sb;
    FixBlock *bp;
    FixStart *fs;

    while (size > fix_pool_sizes[i])
        ++i;

    fs = &pool->fix_start[i];
    sb = FixSubBlock_from_pointer(ptr);
    bp = sb->block_;

    if (bp->start_ == NULL && fs->head_ != bp) {
        if (fs->tail_ == bp) {
            fs->head_ = fs->head_->prev_;
            fs->tail_ = fs->tail_->prev_;
        } else {
            bp->prev_->next_ = bp->next_;
            bp->next_->prev_ = bp->prev_;
            bp->next_ = fs->head_;
            bp->prev_ = bp->next_->prev_;
            bp->prev_->next_ = bp;
            bp->next_->prev_ = bp;
            fs->head_ = bp;
        }
    }

    sb->next_ = bp->start_;
    bp->start_ = sb;

    if (--bp->n_allocated_ == 0) {
        if (fs->head_ == bp)
            fs->head_ = bp->next_;
        if (fs->tail_ == bp)
            fs->tail_ = bp->prev_;

        bp->prev_->next_ = bp->next_;
        bp->next_->prev_ = bp->prev_;

        if (fs->head_ == bp)
            fs->head_ = NULL;
        if (fs->tail_ == bp)
            fs->tail_ = NULL;

        deallocate_from_var_pools(pool, bp);
    }
}

static void deallocate_from_var_pools(__mem_pool *pool, void *ptr)
{
    SubBlock *sb = SubBlock_from_pointer(ptr);
    Block *bp = SubBlock_block(sb);

    Block_link(bp, sb);
    if (Block_empty(bp)) {
        __unlink(pool, bp);
        __sys_free(bp);
    }
}
