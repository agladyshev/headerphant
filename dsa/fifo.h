/**
 * @file fifo.h
 * @author you
 * @brief FIFO exercise.
 *
 * FIFO stands for First In, First Out
 * which is exactly how this 'queue-esque'
 * data structure behaves. There are 2
 * main operations, push and pop. To push
 * means to put something on the queue, to
 * pop means to remove it.
 *
 * It follows then that the order in which
 * elements are pushed, is the order in which
 * they are popped :)
 *
 * As a hint, consider using a circular array
 * technique with this where your marker(s) can
 * wrap around with modulo.
 *
 */

#pragma once

#include <stddef.h>
#include <stdbool.h>
#include "helpers.h"

typedef enum {
    FIFO_ERR_OK,
    FIFO_ERR_ALLOC,
    FIFO_ERR_IVARG,
    FIFO_ERR_EMPTY
} fifo_err_e;

/**
 * @brief Queue of fixed-size elements.
 * @req
 * - `fifo_err_e err`: Status of the last call, including `FIFO_ERR_OK`.
 * - `size_t n`: Capacity in elements.
 * - `size_t len`: Number of unread elements.
 */
typedef struct fifo_s {
    unsigned char *buf;
    fifo_err_e err;
    size_t n;
    size_t len;
    size_t stride;
    size_t elem_s;
    size_t head; // head index
    size_t tail; // tail index
} fifo_t;

/**
 * @brief Initialize an empty queue in caller-provided storage.
 * @param[out] fifo Uninitialized or destroyed queue.
 * @param[in] elem_s Positive element size in bytes.
 * @param[in] n Positive initial capacity.
 * @post err is FIFO_ERR_IVARG for zero sizes or size overflow.
 * @post err is FIFO_ERR_ALLOC on allocation failure.
 */

static inline void fifo_pinit(fifo_t *const fifo, const size_t elem_s,
                              const size_t n) {
    fifo->err = FIFO_ERR_OK;
    fifo->n = 0;
    fifo->len = 0;
    fifo->stride = 0;
    fifo->head = 0;
    fifo->tail = 0;
    fifo->elem_s = 0;
    fifo->buf = NULL;
    if (elem_s == 0 || n == 0 || does_product_overflow_size(elem_s, n)) {
        fifo->err = FIFO_ERR_IVARG;
        return;
    }
    size_t stride = align_right(elem_s, _Alignof(max_align_t));
    if (stride == 0) {
        fifo->err = FIFO_ERR_IVARG;
        return;
    }
    if (does_product_overflow_size(stride, n)) {
        fifo->err = FIFO_ERR_IVARG;
        return;
    }
    fifo->stride = stride;
    fifo->elem_s = elem_s;
    fifo->n = n;
    fifo->buf = malloc(fifo->stride * fifo->n);
    if (fifo->buf == NULL) {
        fifo->err = FIFO_ERR_ALLOC;
    }
}

/**
 * @brief Allocate and initialize an empty queue.
 * @param[in] elem_s Positive element size in bytes.
 * @param[in] n Positive initial capacity.
 * @return Queue with status from fifo_pinit, or NULL if the queue object cannot be allocated.
 */
static inline fifo_t *fifo_init(const size_t elem_s, const size_t n) {
    fifo_t *fifo = malloc(sizeof(fifo_t));
    if (fifo == NULL)
        return NULL;
    fifo_pinit(fifo, elem_s, n);
    return fifo;
}

/**
 * @brief Free queue storage. Stored pointers remain caller-owned.
 * @param[in,out] fifo Initialized queue or NULL.
 * @param[in] free_self Free the queue object if true or reset it if false.
 */
static inline void fifo_destroy(fifo_t *const fifo, const bool free_self) {
    if (fifo == NULL) {
        return;
    }
    if (fifo->buf != NULL) {
        free(fifo->buf);
    }
    if (free_self) {
        free(fifo);
    } else {
        fifo->err = FIFO_ERR_OK;
        fifo->buf = NULL;
        fifo->n = 0;
        fifo->len = 0;
        fifo->stride = 0;
        fifo->elem_s = 0;
        fifo->head = 0;
        fifo->tail = 0;
    }
}

/**
 * @brief Double capacity while preserving len and FIFO order across wraparound.
 * @param[in,out] fifo Initialized queue.
 * @post On size overflow or allocation failure, set FIFO_ERR_ALLOC and keep the original queue usable.
 */
static inline void fifo_realloc(fifo_t *const fifo) {
    if (
        does_product_overflow_size(fifo->n, 2) ||
        does_product_overflow_size(fifo->stride, fifo->n * 2)) {
        fifo->err = FIFO_ERR_ALLOC;
        return;
    }
    unsigned char *new_buf = malloc(fifo->stride * fifo->n * 2);
    if (new_buf == NULL) {
        fifo->err = FIFO_ERR_ALLOC;
        return;
    }
    fifo->err = FIFO_ERR_OK;
    size_t new_size = fifo->n * 2;
    if (fifo->len == 0) {
        // if tail caught head, there are no elements
        fifo->head = 0;
        fifo->tail = 0;
        fifo->n = new_size;
        free(fifo->buf);
        fifo->buf = new_buf;
    } else if (fifo->head > fifo->tail) {
        size_t start = fifo->tail * fifo->stride;
        memcpy(new_buf + start, fifo->buf + start,
               (fifo->head - fifo->tail) * fifo->stride);
        fifo->n = new_size;
        free(fifo->buf);
        fifo->buf = new_buf;
    } else {
        // if head caught tail, fifo is full
        // put extra memory between tail and head
        memcpy(new_buf, fifo->buf, fifo->head * fifo->stride);
        size_t tail_size = fifo->n - fifo->tail;
        size_t new_tail_offset = new_size - tail_size;
        memcpy(new_buf + fifo->stride * new_tail_offset,
               fifo->buf + fifo->stride * fifo->tail,
               tail_size * fifo->stride);
        fifo->tail = new_tail_offset;
        fifo->n = new_size;
        free(fifo->buf);
        fifo->buf = new_buf;
    }
}

/**
 * @brief Append a copy and increment len. Reuse freed slots or grow when full.
 * @param[in,out] fifo Initialized queue.
 * @param[in] elem Source of elem_s bytes.
 * @pre If the queue is full, elem must point outside its storage.
 * @post If growth fails, set FIFO_ERR_ALLOC and preserve the unread elements and len.
 *
 * HINT: in a FIFO queue, the head can lead the tail, or the tail can lead the head
 * due to the wrap-around behaviour. You gotta consider both of these when
 * reallocating :)
 */
static inline void fifo_push(fifo_t *const fifo, const void *const elem) {
    if (fifo->buf == NULL) {
        if (fifo->err == FIFO_ERR_OK)
            fifo->err = FIFO_ERR_ALLOC;
        return;
    }
    fifo->err = FIFO_ERR_OK;
    if (fifo->len == fifo->n) {
        fifo_realloc(fifo);
        if (fifo->err == FIFO_ERR_ALLOC) {
            return;
        }
    } else if (fifo->head == fifo->n && fifo->tail != 0) {
        fifo->head = 0;
    }
    memcpy(fifo->buf + (fifo->head * fifo->stride), elem, fifo->elem_s);
    fifo->head += 1;
    fifo->len += 1;
}

/**
 * @brief Copy out the oldest element and decrement len.
 * @param[in,out] fifo Initialized queue.
 * @param[out] container Destination for elem_s bytes.
 * @post If empty, set err to FIFO_ERR_EMPTY and leave the destination untouched.
 * @post Popping the last element retains capacity for subsequent pushes.
 */
static inline void fifo_pop(fifo_t *const fifo, void *const container) {
    if (fifo->buf == NULL) {
        if (fifo->err == FIFO_ERR_OK) fifo->err = FIFO_ERR_IVARG;
        return;
    }
    if (fifo->len == 0) {
        fifo->err = FIFO_ERR_EMPTY;
        return;
    }
    memcpy(container, fifo->buf + (fifo->tail * fifo->stride), fifo->elem_s);
    fifo->len -= 1;
    if (fifo->len == 0) {
        fifo->tail = 0;
        fifo->head = 0;
    } else if (fifo->tail == fifo->n - 1) {
        fifo->tail = 0;
    } else {
        fifo->tail += 1;
    }
}