/**
 * @file filez.h
 * @author you
 * @brief File stream and line reading exercise.
 *
 * C file I/O is kinda OK I guess? But some helpers would
 * be nice, especially regarding dynamically allocated line
 * reading.
 *
 */

#pragma once

#include "stringz.h"

#include <stdbool.h>
#include <stddef.h>

#include <stdio.h> // IWYU pragma: keep

#define FILE_READ_BUF_SIZE 1024

typedef enum {
    FILE_ERR_OK,
    FILE_ERR_ALLOC,
    FILE_ERR_CLOSED,
    FILE_ERR_OPEN,
    FILE_ERR_READ,
} filez_err_e;

/**
 * @brief File stream with owned metadata and an optional collection of lines.
 * @req
 * - `filez_err_e err`: Status of the last call, including `FILE_ERR_OK`.
 * - `FILE *fp`: Open stream or NULL.
 * - `string_t *path`: Owned copy of the path.
 * - `string_t *mode`: Owned copy of the open mode.
 * - `string_t *lines`: Contiguous array of file-owned strings after filez_rls, initially NULL.
 * - `size_t len`: Number of stored lines, initially zero.
 */
typedef struct filez_s {
    filez_err_e err;
    FILE *fp;
    string_t *path;
    string_t *mode;
    string_t *lines;
    size_t len;
} filez_t;

/**
 * @brief Copy the path and mode and open the stream in caller-provided storage.
 * @param[out] file Uninitialized or destroyed file.
 * @param[in] path Null-terminated file path.
 * @param[in] mode Null-terminated fopen mode.
 * @post On failure, clear all pointers and set err to FILE_ERR_OPEN for an open
 * failure or FILE_ERR_ALLOC for an allocation failure.
 */
static inline void filez_pinit(filez_t *const file, const char *const path,
                               const char *const mode) {
    file->err = FILE_ERR_OK;
    file->fp = NULL;
    file->mode = NULL;
    file->path = NULL;
    file->len = 0;
    file->lines = NULL;

    file->path = string_from_mem((const uint8_t *)path, str_len(path));
    if (file->path == NULL || file->path->err != STRING_ERR_OK) {
        string_destroy(file->path, true);
        file->err = FILE_ERR_ALLOC;
        file->path = NULL;
        return;
    }
    file->mode = string_from_mem((const uint8_t *)mode, str_len(mode));
    if (file->mode == NULL || file->mode->err != STRING_ERR_OK) {
        string_destroy(file->mode, true);
        file->err = FILE_ERR_ALLOC;
        file->path = NULL;
        file->mode = NULL;
        return;
    }

    file->fp = fopen(file->path->buf, file->mode->buf);
    if (file->fp == NULL) {
        string_destroy(file->mode, true);
        string_destroy(file->path, true);
        file->path = NULL;
        file->mode = NULL;
        file->err = FILE_ERR_OPEN;
        return;
    }
}

/**
 * @brief Allocate a file object and open its stream.
 * @param[in] path Null-terminated file path.
 * @param[in] mode Null-terminated fopen mode.
 * @return File with status from filez_pinit, or NULL if the object cannot be allocated.
 */
static inline filez_t *filez_init(const char *const path,
                                  const char *const mode) {
    filez_t *file = malloc(sizeof(filez_t));
    if (file == NULL) {
        return NULL;
    }
    filez_pinit(file, path, mode);
    return file;
}


/**
 * @brief Close the stream if open and clear fp. Retain metadata and stored lines.
 * @param[in,out] file Initialized file.
 */
static inline void filez_close(filez_t *const file) {
    int result;

    file->err = FILE_ERR_OK;
    if (file->fp == NULL) {
        return;
    }
    result = fclose(file->fp) != 0;
    file->fp = NULL;
    if (result != 0) {
        file->err = FILE_ERR_CLOSED;
    };
}


/**
 * @brief Close the stream and release metadata and stored lines.
 * @param[in,out] file File to destroy, possibly already closed, reset or NULL.
 * @param[in] free_self Free the file object if true. Otherwise, clear pointers,
 * zero len and restore FILE_ERR_OK so repeated destruction is safe.
 */
static inline void filez_destroy(filez_t *const file, const bool free_self) {
    if (file == NULL)
        return;
    file->err = FILE_ERR_OK;
    filez_close(file);
    string_destroy(file->path, true);
    string_destroy(file->mode, true);
    string_fields_destroy(file->lines, file->len, true);
    file->len = 0;
    if (free_self) {
        free(file);
    } else {
        file->err = FILE_ERR_OK;
        file->fp = NULL;
        file->len = 0;
        file->lines = NULL;
        file->path = NULL;
        file->mode = NULL;
    }
}

/**
 * @brief Read a complete text line through the next newline or EOF.
 * @param[in,out] file Open input stream.
 * @param[out] str Uninitialized or destroyed string in caller-provided storage.
 * @return str, including on failure.
 * @post Grow as needed, keep any newline and append a null terminator. EOF before any bytes yields
 * an empty string. A final line without a newline retains all its bytes.
 * @post On a stream read error, discard the partial line and set file->err to FILE_ERR_READ.
 * @post On allocation failure, set file->err to FILE_ERR_ALLOC and str->err to STRING_ERR_ALLOC.
 */
static inline string_t *filez_prl(filez_t *const file, string_t *const str) {
    char buf[FILE_READ_BUF_SIZE];
    size_t read_len;

    if (str == NULL)
        return NULL;

    file->err = FILE_ERR_OK;

    while (fgets(buf, FILE_READ_BUF_SIZE, file->fp) != NULL) {
        read_len = str_len(buf);
        if (str->buf == NULL)
            string_from_cstr(str, buf);
        else
            string_append_mem(str, (uint8_t *const)buf, read_len);
        if (str->err != STRING_ERR_OK) {
            string_destroy(str, false);
            str->err = STRING_ERR_ALLOC;
            file->err = FILE_ERR_ALLOC;
            return str;
        }
        if (read_len > 0 && buf[read_len - 1] == '\n')
            return str;
    }
    if (ferror(file->fp)) {
        file->err = FILE_ERR_READ;
        string_destroy(str, false);
        return str;
    }
    if (str->buf == NULL)
        string_from_cstr(str, ""); // EOF before any bytes read
    if (str->err == STRING_ERR_ALLOC)
        file->err = FILE_ERR_ALLOC;
    return str;
}

/**
 * @brief Read one line with filez_prl into a newly allocated string.
 * @param[in,out] file Open input stream.
 * @return Caller-owned string, or NULL if the string object cannot be allocated.
 * @post err is FILE_ERR_ALLOC on allocation failure or FILE_ERR_READ on a stream read error.
 */
static inline string_t *filez_rl(filez_t *const file) {
    string_t *new_str = string_init("");
    if (new_str == NULL) {
        file->err = FILE_ERR_ALLOC;
        return NULL;
    }
    filez_prl(file, new_str);
    return new_str;
}

/**
 * @brief Store the remaining lines in a contiguous array and rewind the stream.
 * @param[in,out] file Open input stream.
 * @post Preserve line order and newlines. Each line owns its buffer until filez_destroy.
 * @post Count blank lines but do not add a line for EOF. An empty file has zero lines.
 * @post If lines are already stored, set FILE_ERR_OPEN and preserve the previous results.
 * @post Discard partial results on failure and set FILE_ERR_ALLOC or FILE_ERR_READ.
 */
static inline void filez_rls(filez_t *const file) {
    string_t *next;
    string_t *fields;
    string_t *fields_realloc;
    size_t len;

    fields = NULL;
    len = 0;

    file->err = FILE_ERR_OK;

    if (file->lines != NULL) {
        file->err = FILE_ERR_OPEN;
        return;
    }

    while (true) {
        next = filez_rl(file);
        if (next == NULL || next->err != STRING_ERR_OK || file->err !=
            FILE_ERR_OK) {
            string_fields_destroy(fields, len, true);
            string_destroy(next, true);
            return;
        }
        if (next->length == 0) {
            string_destroy(next, true);
            break;
        }
        if (fields == NULL) {
            fields_realloc = malloc(sizeof(string_t));
        } else {
            if (does_sum_overflow_size(len, 1)) {
                file->err = FILE_ERR_ALLOC;
                string_fields_destroy(fields, len, true);
                string_destroy(next, true);
                return;
            }
            fields_realloc = realloc(fields, (sizeof(string_t)) * (len + 1));
        }
        if (fields_realloc == NULL) {
            file->err = FILE_ERR_ALLOC;
            string_fields_destroy(fields, len, true);
            string_destroy(next, true);
            return;
        }
        fields = fields_realloc;
        fields[len].err = next->err;
        fields[len].length = next->length;
        fields[len].capacity = next->capacity;
        fields[len].buf = next->buf;
        free(next);
        len += 1;
    }
    file->lines = fields;
    file->len = len;
    file->err = FILE_ERR_OK;
    rewind(file->fp);
}

/**
 * @brief Write text without adding a newline.
 * @param[in,out] file Output stream.
 * @param[in] str Caller-owned text.
 * @param[in] flush Flush the stream after writing if true.
 * @post err is FILE_ERR_CLOSED if the stream is closed.
 */
static inline void filez_write(filez_t *const file, string_t *const str,
                               const bool flush) {
    if (str == NULL || str->buf == NULL || file == NULL)
        return;

    if (file->fp == NULL) {
        file->err = FILE_ERR_CLOSED;
        return;
    }

    file->err = FILE_ERR_OK;

    if (fputs(str->buf, file->fp) == EOF) {
        file->err = FILE_ERR_CLOSED;
    }
    if (flush)
        fflush(file->fp);
}

/**
 * @brief Write text followed by a newline.
 * @param[in,out] file Output stream.
 * @param[in] str Caller-owned text.
 * @param[in] flush Flush the stream after the newline if true.
 */
static inline void filez_writeln(filez_t *const file, string_t *const str,
                                 const bool flush) {
    if (str == NULL || str->buf == NULL || file == NULL)
        return;
    if (file->fp == NULL) {
        file->err = FILE_ERR_CLOSED;
        return;
    }

    file->err = FILE_ERR_OK;

    if (fputs(str->buf, file->fp) == EOF) {
        file->err = FILE_ERR_CLOSED;
    } else {
        //if (str->length > 0 && str->buf[str->length - 1] != '\n')
        fputs("\n", file->fp);
    }
    if (flush)
        fflush(file->fp);
}