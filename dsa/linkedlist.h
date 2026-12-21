/**
 * @file linkedlist.h
 * @author you
 * @brief Linked-list exercise.
 *
 * One of hip-hop's most classic and iconic
 * beats, the linked list is the foundation
 * of any data structures and algorithms class.
 *
 * There are many linked list examples online,
 * but it is rare to find one capable of taking
 * in generic data, so this is what you're going
 * to solve today. You have to remember - all data
 * is just bytes, and we can treat it as such.
 *
 */

#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "helpers.h"

typedef enum {
    LL_ERR_OK,
    LL_ERR_ALLOC,
    LL_ERR_IVARG,
    LL_ERR_NOSPC,
    LL_ERR_EMPTY,
    LL_ERR_ITRNL,
    // not sure where to use, duplicate keys are allowed by exercise
    LL_ERR_NOFND,
} linkedlist_err_e;

// exercise expect error to be overwritten by lates op result

typedef struct node_t node_t;

struct node_t {
    node_t *next;
    void *data;
    void *key;
    size_t data_size;
    size_t key_size;
};

/**
 * @brief Linked list of key/value entries.
 * @req
 * - `linkedlist_err_e err`: Status of the last call, including `LL_ERR_OK`.
 * - `size_t n`: Capacity in entries.
 * - `size_t len`: Number of stored entries.
 */
typedef struct linkedlist_s {
    unsigned char *buf;
    linkedlist_err_e err;
    size_t n;
    size_t len;
    node_t *head;
    node_t *tail;
    node_t *free;
} linkedlist_t;

/**
 * @brief Initialize an empty list in caller-provided storage.
 * @param[out] ll Uninitialized or destroyed list.
 * @param[in] n Positive initial capacity in entries.
 * @post err is LL_ERR_IVARG for zero capacity or LL_ERR_ALLOC on allocation failure.
 */
static inline void linkedlist_pinit(linkedlist_t *const ll, const size_t n) {
    if (ll == NULL) {
        return;
    }
    size_t i;
    ll->err = LL_ERR_OK;
    ll->n = 0;
    ll->head = NULL;
    ll->tail = NULL;
    ll->free = NULL;
    ll->len = 0;
    ll->buf = NULL;
    if (n == 0) {
        ll->err = LL_ERR_IVARG;
        return;
    }
    if (does_product_overflow_size(sizeof(node_t), n)) {
        ll->err = LL_ERR_NOSPC;
        return;
    };
    ll->buf = malloc(sizeof(node_t) * n);
    if (ll->buf == NULL) {
        ll->err = LL_ERR_ALLOC;
        return;
    }
    ll->n = n;
    for (i = 0; i < n; i++) {
        node_t *node = (node_t *)ll->buf + i;
        node_t *prev = ll->free;
        ll->free = node;
        ll->free->next = prev;
    }
}

/**
 * @brief Allocate and initialize an empty list.
 * @param[in] n Positive initial capacity in entries.
 * @return List with status from linkedlist_pinit, or NULL if the list object cannot be allocated.
 */
static inline linkedlist_t *linkedlist_init(const size_t n) {
    linkedlist_t *list = malloc(sizeof(linkedlist_t));
    if (list == NULL) {
        return NULL;
    }
    linkedlist_pinit(list, n);
    return list;
}

/**
 * @brief Free list storage. Keys and values remain caller-owned.
 * @param[in,out] ll Initialized list or NULL.
 * @param[in] free_self Free the list object if true or reset it if false.
 */
static inline void linkedlist_destroy(linkedlist_t *const ll,
                                      const bool free_self) {
    if (ll == NULL) {
        return;
    }
    free(ll->buf);
    if (free_self) {
        free(ll);
    } else {
        ll->buf = NULL;
        ll->free = NULL;
        ll->head = NULL;
        ll->tail = NULL;
        ll->n = 0;
        ll->len = 0;
        ll->err = LL_ERR_OK; // destroy resets err
    }
}

/**
 * @brief Find the first entry matching both key size and bytes.
 * @param[in,out] ll Initialized list.
 * @param[in] key Search key.
 * @param[in] key_s Key size in bytes.
 * @return Matching value pointer, or NULL if absent.
 * @post err is LL_ERR_NOFND if the key is absent, including on an empty list.
 */
static inline void *linkedlist_search(linkedlist_t *const ll,
                                      const void *const key,
                                      const size_t key_s) {
    if (ll == NULL) {
        return NULL;
    }
    if (key == NULL || key_s == 0) {
        ll->err = LL_ERR_IVARG;
        return NULL;
    }
    node_t *node = ll->head;
    while (node != NULL) {
        if (node->key_size == key_s && memcmp(key, node->key, key_s) == 0) {
            ll->err = LL_ERR_OK;
            return node->data;
        }
        node = node->next;
    }
    ll->err = LL_ERR_NOFND;
    return NULL;
}

/**
 * @brief Remove the first match by key size and bytes. Decrement len without reducing capacity.
 * @param[in,out] ll Initialized list.
 * @param[in] key Search key.
 * @param[in] key_s Key size in bytes.
 * @post err is LL_ERR_EMPTY for an empty list or LL_ERR_NOFND for an absent key.
 * @post Removing the head, tail or last entry leaves the list ready for insertion.
 */
static inline void linkedlist_remove(linkedlist_t *const ll,
                                     const void *const key,
                                     const size_t key_s) {

    if (ll == NULL) {
        return;
    }
    if (key == NULL || key_s == 0) {
        ll->err = LL_ERR_IVARG;
        return;
    }
    if (ll->len == 0) {
        ll->err = LL_ERR_EMPTY;
        return;
    }
    node_t *prev = NULL;
    node_t *node = ll->head;
    while (node != NULL) {
        if (node->key_size == key_s &&
            memcmp(key, node->key, key_s) == 0) {
            if (prev != NULL) {
                prev->next = node->next;
            } else {
                ll->head = node->next;
            }
            if (ll->tail == node) {
                ll->tail = prev;
            }
            node->next = ll->free;
            ll->free = node;
            ll->len -= 1;
            ll->err = LL_ERR_OK;
            return;
        }
        prev = node;
        node = node->next;
    }
    ll->err = LL_ERR_NOFND;
}

/**
 * @brief Double capacity while preserving length, order and the original key and value pointers.
 * @param[in,out] ll Initialized list.
 * @post err is LL_ERR_NOSPC on size overflow or LL_ERR_ALLOC on allocation failure.
 */
static inline void linkedlist_realloc(linkedlist_t *const ll) {
    if (ll == NULL) {
        return;
    }
    if (ll->n == 0) {
        ll->err = LL_ERR_NOSPC;
        return;
    }
    size_t i;
    if (does_product_overflow_size(ll->n, 2)) {
        ll->err = LL_ERR_NOSPC;
        return;
    }
    size_t new_n = ll->n * 2;
    if (does_product_overflow_size(sizeof(node_t), new_n)) {
        ll->err = LL_ERR_NOSPC;
        return;
    };
    unsigned char *new_buf = malloc(sizeof(node_t) * new_n);
    if (new_buf == NULL) {
        ll->err = LL_ERR_ALLOC;
        return;
    }
    memcpy(new_buf, ll->buf, sizeof(node_t) * ll->n); // copy all nodes as is
    for (i = 0; i < ll->n; i++) {
        // in new buffer, update each next pointer to point to new_buf
        node_t *node = (node_t *)new_buf + i;
        if (node->next != NULL) {
            node->next = (node_t *)(
                (unsigned char *)node->next - ll->buf +
                new_buf);
        }
    }
    if (ll->head != NULL) {
        ll->head = (node_t *)((unsigned char *)ll->head - ll->buf +
                              new_buf);
    }
    if (ll->free != NULL) {
        ll->free = (node_t *)((unsigned char *)ll->free - ll->buf +
                              new_buf);
    }
    if (ll->tail != NULL) {
        ll->tail = (node_t *)((unsigned char *)ll->tail - ll->buf +
                              new_buf);
    }

    free(ll->buf);
    ll->buf = new_buf;
    for (i = ll->n; i < new_n; i++) {
        // loop extra space in new buf to add to free
        node_t *new_node = (node_t *)new_buf + i;
        new_node->next = ll->free;
        ll->free = new_node;
    }
    ll->n = new_n;
    ll->err = LL_ERR_OK;
}

/**
 * @brief Append an entry and increment len. Reuse freed slots or grow when full.
 * @param[in,out] ll Initialized list.
 * @param[in] key Caller-owned key.
 * @param[in] key_s Key size in bytes.
 * @param[in] data Caller-owned value.
 * @param[in] data_s Value size in bytes.
 * @pre Keep key and data valid while stored.
 * @post err records growth failure.
 */
static inline void linkedlist_insert(linkedlist_t *const ll, void *const key,
                                     const size_t key_s, void *const data,
                                     const size_t data_s) {
    if (ll == NULL)
        return;
    if (key == NULL || key_s == 0 || data == NULL || data_s ==
        0) {
        ll->err = LL_ERR_IVARG;
        return;
    }
    ll->err = LL_ERR_OK;
    if (ll->len == ll->n) {
        linkedlist_realloc(ll);
    }
    if (ll->err != LL_ERR_OK) {
        return;
    }
    if (ll->free == NULL) {
        ll->err = LL_ERR_NOSPC;
        return;
    }

    node_t *new_node = ll->free;
    ll->free = new_node->next;

    new_node->key = key;
    new_node->data = data;
    new_node->key_size = key_s;
    new_node->data_size = data_s;
    new_node->next = NULL;

    if (ll->head == NULL) {
        ll->head = new_node;
        ll->tail = ll->head;
    } else {
        ll->tail->next = new_node;
        ll->tail = new_node;
    }
    ll->len += 1;
}