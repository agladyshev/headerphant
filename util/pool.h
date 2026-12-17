/**
 * @file pool.h
 * @author you
 * @brief Fixed-size pool allocator exercise.
 *
 * If you've tackled arenas, this one should
 * come naturally to you also. With an arena
 * we handed out variable sized chunks. Well,
 * a memory pool is conceptually similar, except
 * we hand out fixed-size chunks. We can also free
 * chunks and re-use them later!
 *
 * You can't do this in an arena because there is
 * no bookkeeping; no way to know the individual
 * object allocation size, and the pointer just
 * increments. But with memory pools we add an
 * extra bit of bookkeeping called a 'free list'
 * to keep track of the chunks which have been
 * freed. Because everything is fixed-size,
 * this is rather easy and avoids
 * memory fragmentation.
 *
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

typedef enum {
    POOL_ERR_OK,
    POOL_ERR_ALLOC,
    POOL_ERR_IVARG,
    POOL_ERR_INTERNAL,
    POOL_ERR_NOTFOUND
} pool_error_type;

/**
 * @brief Fixed number of slots that can be returned and reused individually.
 * @req
 * - `pool_err_e err`: Status of the last call, including `POOL_ERR_OK`.
 */
typedef struct pool_node pool_node;

struct pool_node {
    pool_node *next;
};

typedef struct pool_s {
    unsigned char *buf;
    pool_error_type err;
    size_t buf_len;
    size_t chunk_size;
    pool_node *head;
} pool_t;

static inline bool does_product_overflow_size(size_t a, size_t b) {
    return b != 0 && a > SIZE_MAX / b;
}

static inline void pool_free_all(pool_t *const pool) {
    size_t count;
    size_t i;

    pool->err = POOL_ERR_OK;
    pool->head = NULL;
    count = pool->buf_len / pool->chunk_size;
    for (i = 0; i < count; i++) {
        pool_node *node = (pool_node *)(pool->buf + (i * pool->chunk_size));
        node->next = pool->head;
        pool->head = node;
    }

}

/**
 * @brief Initialize a pool in caller-provided storage.
 * @param[out] pool Uninitialized or destroyed pool.
 * @param[in] n Positive number of slots.
 * @param[in] chunk Positive slot size in bytes.
 * @post Reject zero sizes or overflow of n slots or n slot pointers with POOL_ERR_IVARG.
 * @post On allocation failure, release partial storage and set err to POOL_ERR_ALLOC.
 */
static inline void pool_pinit(pool_t *const pool, const size_t n,
                              const size_t chunk) {
    size_t header_size;
    size_t buf_len;
    size_t stride;
    size_t align;
    // Validation
    if (chunk == 0 || n == 0 || does_product_overflow_size(n, chunk)) {
        pool->err = POOL_ERR_IVARG;
        pool->buf_len = 0;
        pool->chunk_size = 0;
        return;
    }
    // Alignment
    header_size = sizeof(pool_node);
    align = _Alignof(max_align_t); // 8 or 16
    stride = chunk > header_size ? chunk : header_size;
    if (stride > SIZE_MAX - (align - 1)) { // we have enough space to round up to next multiple
        pool->err = POOL_ERR_IVARG;
        pool->buf_len = 0;
        pool->chunk_size = 0;
        return;
    }
    stride = (stride + (align - 1)) & ~(align - 1); // round up to the multiple of align
    // More validation
    if (
        does_product_overflow_size(n, stride)) {
        pool->err = POOL_ERR_IVARG;
        pool->buf_len = 0;
        pool->chunk_size = 0;
        return;
    }

    // Allocation
    buf_len = n * stride;
    pool->buf = malloc(buf_len);
    if (pool->buf == NULL) {
        pool->err = POOL_ERR_ALLOC;
        pool->buf_len = 0;
        pool->chunk_size = 0;
        pool->head = NULL;
        return;
    }
    pool->err = POOL_ERR_OK;
    pool->buf_len = buf_len;
    pool->chunk_size = stride;
    pool->head = NULL;
    pool_free_all(pool);
}

/**
 * @brief Allocate and initialize a pool with all slots available.
 * @param[in] n Positive number of slots.
 * @param[in] chunk Positive slot size in bytes.
 * @return Pool with status from pool_pinit, or NULL if the object cannot be allocated.
 */
static inline pool_t *pool_init(const size_t n, const size_t chunk) {
    pool_t *pool = malloc(sizeof(pool_t));
    if (pool == NULL)
        return NULL;
    pool->err = POOL_ERR_OK;
    pool->buf_len = 0;
    pool->chunk_size = 0;
    pool->head = NULL;
    pool->buf = NULL;
    pool_pinit(pool, n, chunk);
    return pool;
}

/**
 * @brief Release all pool storage, including slots still in use.
 * @param[in,out] pool Initialized pool or NULL.
 * @param[in] free_self Free the pool object if true or reset it if false.
 */
static inline void pool_destroy(pool_t *const pool, const bool free_self) {
    if (pool == NULL) {
        return;
    }
    free(pool->buf);
    pool->buf = NULL;
    pool->buf_len = 0;
    pool->head = NULL;
    pool->err = POOL_ERR_OK;
    if (free_self) {
        free(pool);
    }
}

/**
 * @brief Reserve one distinct writable slot without moving other slots.
 * @param[in,out] pool Initialized pool.
 * @return A slot of chunk bytes, or NULL with POOL_ERR_INTERNAL if exhausted.
 * @post For chunk equal to sizeof(T), each slot must meet the alignment of T
 * for types up to and including max_align_t.
 */
static inline void *pool_alloc(pool_t *const pool) {
    pool->err = POOL_ERR_OK;
    pool_node *head = pool->head;
    if (head == NULL) {
        pool->err = POOL_ERR_INTERNAL;
        return NULL;
    }
    pool->head = head->next;
    return memset(head, 0, pool->chunk_size);
}

/**
 * @brief Validate a slot in constant time and release it without disturbing other live slots.
 * @param[in,out] pool Initialized pool.
 * @param[in] ptr Start of a live slot returned by pool_alloc.
 * @post Foreign and interior pointers set POOL_ERR_NOTFOUND without making a slot available.
 */
static inline void pool_free(pool_t *const pool, void *const ptr) {
    pool_node *node;
    pool->err = POOL_ERR_OK;

    void *start = pool->buf;
    void *end = pool->buf + pool->buf_len;
    if (ptr == NULL) {
        return;
    }
    if (start > ptr || ptr >= end) {
        pool->err = POOL_ERR_NOTFOUND;
        return;
    };
    // Reject a ptr inside a slot
    if ((((unsigned char *) ptr - pool->buf) % pool->chunk_size) != 0) {
        pool->err = POOL_ERR_NOTFOUND;
        return;
    }
    node = (pool_node *)ptr;
    node->next = pool->head;
    pool->head = node;
}