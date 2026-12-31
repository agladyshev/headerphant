/**
 * @file csv.h
 * @author you
 * @brief Delimited text reader and writer exercise.
 *
 * A CSV parser in concept is actually pretty simple, it's
 * nothing more than string splitting/tokenisation with
 * some file operations and newlines. If you've completed
 * filez.h and stringz.h you will find this exercise much
 * much easier than attempting it raw; you've been warned :)
 *
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include "stringz.h"
#include "filez.h"

typedef enum {
    CSV_ERR_OK,
    CSV_ERR_ALLOC,
    CSV_ERR_INTERNAL,
    CSV_ERR_ILLEGAL
} csv_err_e;


typedef enum {
    CSV_FIELD_START,
    CSV_UNQUOTED,
    CSV_QUOTED,
    CSV_AFTER_CLOSE,
} csv_read_state;

/**
 * @brief Delimited rows with optional quoting and variable field counts.
 * @req
 * - `csv_err_e err`: Status of the last call, including `CSV_ERR_OK`.
 * - `filez_t csv_file`: File whose err and fp report the stream status and handle.
 */
typedef struct csv_s {
    csv_err_e err;
    filez_t csv_file;
    string_t delim;
    string_t *escape;
    size_t line;
    size_t column;
} csv_t;

/**
 * @brief Open a CSV file in caller-provided storage and preload input lines.
 * @param[out] csv Uninitialized or destroyed CSV object.
 * @param[in] path File path.
 * @param[in] delim Nonempty field separator to copy.
 * @param[in] escape Quote marker to copy or NULL to disable quoting.
 * @param[in] mode Null-terminated fopen mode.
 * @post Report file setup failure as CSV_ERR_INTERNAL and release partial resources.
 */
static inline void csv_pinit(csv_t *const csv, string_t *const path,
                             string_t *const delim,
                             string_t *const escape, char *const mode) {
    if (csv == NULL)
        return;
    if (path == NULL || delim == NULL || mode == NULL) {
        csv->err = CSV_ERR_INTERNAL;
        return;
    }
    if (path->buf == NULL || delim->buf == NULL) {
        csv->err = CSV_ERR_INTERNAL;
        return;
    }
    if (escape != NULL && escape->buf == NULL) {
        csv->err = CSV_ERR_INTERNAL;
        return;
    }
    csv->err = CSV_ERR_OK;
    csv->column = 0;
    csv->line = 0;
    filez_pinit(&csv->csv_file, path->buf, mode);
    if (csv->csv_file.err != FILE_ERR_OK) {
        csv->err = CSV_ERR_INTERNAL;
        return;
    }
    csv->delim.buf = NULL; // delim is statically allocated struct
    string_cpy(&csv->delim, delim);
    if (csv->delim.err != STRING_ERR_OK) {
        csv->err = CSV_ERR_INTERNAL;
        return;
    }
    if (escape == NULL) {
        csv->escape = NULL;
    } else {
        csv->escape = string_dup(escape);
        if (csv->escape == NULL) {
            csv->err = CSV_ERR_INTERNAL;
            string_destroy(&csv->delim, false);
            return;
        }
    }
    filez_rls(&csv->csv_file);
    if (csv->csv_file.err != FILE_ERR_OK) {
        csv->err = CSV_ERR_INTERNAL;
        string_destroy(&csv->delim, false);
        string_destroy(csv->escape, true);
        return;
    }
}

/**
 * @brief Allocate and initialize a CSV utility object (reader/writer i guess lol).
 * @param[in] path File path.
 * @param[in] delim Nonempty field separator.
 * @param[in] escape Quote marker or NULL.
 * @param[in] mode Null-terminated fopen mode.
 * @return CSV object with status from csv_pinit, or NULL if the object cannot be allocated.
 */
static inline csv_t *csv_init(string_t *const path, string_t *const delim,
                              string_t *const escape, char *const mode) {
    if (path == NULL || delim == NULL || mode == NULL)
        return NULL;
    if (path->buf == NULL || delim->buf == NULL)
        return NULL;
    if (escape != NULL && escape->buf == NULL)
        return NULL;
    csv_t *csv = malloc(sizeof(csv_t));
    if (csv == NULL)
        return NULL;
    csv_pinit(csv, path, delim, escape, mode);
    return csv;
}

/**
 * @brief Close the file and release owned strings. Returned rows remain caller-owned.
 * @param[in,out] csv CSV object (possibly zero-initialized or partially initialized) or NULL.
 * @param[in] free_self Free the CSV object if true or reset it for repeated destruction if false.
 */
static inline void csv_destroy(csv_t *const csv, const bool free_self) {
    if (csv == NULL)
        return;
    filez_destroy(&csv->csv_file, false);
    string_destroy(&csv->delim, false);
    string_destroy(csv->escape, true);
    if (free_self) {
        free(csv);
    } else {
        csv->err = CSV_ERR_OK;
        csv->escape = NULL;
    }
}

static inline char *buf_add_char_grow(char **buf, char c, size_t *capacity,
                                      size_t *size) {
    char *temp;

    if (*size >= *capacity) {
        if (does_product_overflow_size(*capacity, 2)) {
            return NULL;
        }
        temp = realloc(*buf, *capacity * 2);
        if (temp == NULL) {
            return NULL;
        }
        *buf = temp;
        *capacity *= 2;
    }
    (*buf)[*size] = c;
    *size += 1;
    return *buf;
}

static inline char *buf_add_str_grow(char **buf, char *str, size_t str_len,
                                     size_t *capacity,
                                     size_t *size) {
    char *temp;

    if (*size > *capacity - str_len) {
        if (does_sum_overflow_size(*capacity, str_len)) {
            return NULL;
        }
        temp = realloc(*buf, *capacity + str_len);
        if (temp == NULL) {
            return NULL;
        }
        *buf = temp;
        *capacity += str_len;
    }
    memcpy(*buf + *size, str, str_len);
    *size += str_len;
    return *buf;
}

/**
 * @brief Read one logical row, stripping the line ending and preserving empty fields.
 * @param[in,out] csv Open reader.
 * @param[out] len Number of fields, or zero at EOF or on error.
 * @return Contiguous fields for string_fields_destroy(row, len, true), or NULL at EOF or on error.
 * @note Split only on complete delimiters outside quotes. Remove surrounding quotes,
 * decode doubled quotes and preserve delimiters and newlines inside quoted fields.
 * @post Repeated reads at EOF return NULL with CSV_ERR_OK and zero fields.
 * @post err is CSV_ERR_ILLEGAL for an invalid delimiter or CSV_ERR_ALLOC on allocation failure.
 */
static inline string_t *csv_read_row(csv_t *const csv, size_t *const len) {
    string_t *fields;
    string_t line;
    csv_read_state state;

    char *buf;
    size_t buf_cap;
    size_t buf_size;
    char c;
    size_t i;
    fields = NULL;
    size_t n;

    size_t line_before;
    size_t column_before;

    csv->err = CSV_ERR_OK;
    *len = 0;
    line_before = csv->line;
    column_before = csv->column;

    if (csv->line >= csv->csv_file.len) {
        return NULL;
    }

    buf_cap = 1024;
    buf = calloc(1, buf_cap);
    if (buf == NULL) {
        csv->err = CSV_ERR_ALLOC;
        goto clean;
    }
    state = CSV_FIELD_START;
    buf_size = 0;

    fields = malloc(1 * sizeof(string_t));
    if (fields == NULL) {
        csv->err = CSV_ERR_ALLOC;
        goto clean;
    }
    memset(fields, 0, 1 * sizeof(string_t));

    while (csv->line < csv->csv_file.len) {
        line = csv->csv_file.lines[csv->line];
        while (csv->column < line.length) {
            c = line.buf[csv->column];
            if (c == '\n') {
                csv->column += 1;
                continue;
            }
            switch (state) {
            case CSV_FIELD_START: {
                if ((i = string_string(&line, &csv->delim, csv->column)) == csv
                    ->column &&
                    line.err == STRING_ERR_OK) {
                    if (buf_add_char_grow(&buf, '\0', &buf_cap, &buf_size) ==
                        NULL) {
                        csv->err = CSV_ERR_ALLOC;
                        goto clean;
                    }
                    if ((n = string_fields_add(&fields, *len, buf)) == 0) {
                        csv->err = CSV_ERR_ALLOC;
                        goto clean;
                    }
                    *len = n;
                    buf_size = 0;
                    csv->column += csv->delim.length;
                    state = CSV_FIELD_START;
                } else if (csv->escape != NULL && (i = string_string(
                                                           &line, csv->escape,
                                                           csv->column))
                           == csv->column &&
                           line.err == STRING_ERR_OK) {
                    state = CSV_QUOTED;
                    csv->column += csv->escape->length;
                } else {
                    if (buf_add_char_grow(&buf, c, &buf_cap, &buf_size) ==
                        NULL) {
                        csv->err = CSV_ERR_ALLOC;
                        goto clean;
                    }
                    csv->column += 1;
                    state = CSV_UNQUOTED;
                }
                break;
            }
            case CSV_UNQUOTED: {
                if ((i = string_string(&line, &csv->delim, csv->column)) == csv
                    ->column &&
                    line.err == STRING_ERR_OK) {
                    if (buf_add_char_grow(&buf, '\0', &buf_cap, &buf_size) ==
                        NULL) {
                        csv->err = CSV_ERR_ALLOC;
                        goto clean;
                    }
                    if ((n = string_fields_add(&fields, *len, buf)) == 0) {
                        csv->err = CSV_ERR_ALLOC;
                        goto clean;
                    }
                    *len = n;
                    buf_size = 0;
                    csv->column += csv->delim.length;
                    state = CSV_FIELD_START;
                } else {
                    if (buf_add_char_grow(&buf, c, &buf_cap, &buf_size) ==
                        NULL) {
                        csv->err = CSV_ERR_ALLOC;
                        goto clean;
                    }
                    csv->column += 1;
                }
                break;
            }
            case CSV_QUOTED: {
                if (csv->escape != NULL && (i = string_string(
                                                    &line, csv->escape,
                                                    csv->column))
                    == csv->column &&
                    line.err == STRING_ERR_OK) {
                    if ((i = string_string(&line, csv->escape,
                                           csv->column + csv->escape->length))
                        == csv->column + csv->escape->length &&
                        line.err == STRING_ERR_OK) {
                        // second quote found
                        // grow buf by escape
                        if (buf_add_str_grow(&buf, csv->escape->buf,
                                             csv->escape->length, &buf_cap,
                                             &buf_size) == NULL) {
                            csv->err = CSV_ERR_ALLOC;
                            goto clean;
                        }
                        csv->column += csv->escape->length;
                        csv->column += csv->escape->length;
                    } else {
                        state = CSV_AFTER_CLOSE;
                        csv->column += csv->escape->length;
                    }
                } else {
                    if (buf_add_char_grow(&buf, c, &buf_cap, &buf_size) ==
                        NULL) {
                        csv->err = CSV_ERR_ALLOC;
                        goto clean;
                    }
                    csv->column += 1;
                }
                break;
            }
            case CSV_AFTER_CLOSE: {
                if ((i = string_string(&line, &csv->delim, csv->column)) == csv
                    ->column &&
                    line.err == STRING_ERR_OK) {
                    if (buf_add_char_grow(&buf, '\0', &buf_cap, &buf_size) ==
                        NULL) {
                        csv->err = CSV_ERR_ALLOC;
                        goto clean;
                    }
                    if ((n = string_fields_add(&fields, *len, buf)) == 0) {
                        csv->err = CSV_ERR_ALLOC;
                        goto clean;
                    }
                    *len = n;
                    buf_size = 0;
                    csv->column += csv->delim.length;
                    state = CSV_FIELD_START;
                } else {
                    csv->err = CSV_ERR_ILLEGAL;
                    goto clean;
                }
                break;
            }
            }
        }
        csv->column = 0;
        csv->line += 1;
        if (state != CSV_QUOTED) {
            goto eol;
        } else {
            if (buf_add_char_grow(&buf, '\n', &buf_cap, &buf_size) == NULL) {
                csv->err = CSV_ERR_ALLOC;
                goto clean;
            }
        }
    }
    if (state == CSV_QUOTED) {
        csv->err = CSV_ERR_ILLEGAL;
        goto clean;
    }
    goto eol;
eol:
    if (buf_add_char_grow(&buf, '\0', &buf_cap, &buf_size) == NULL) {
        csv->err = CSV_ERR_ALLOC;
        goto clean;
    }
    if ((n = string_fields_add(&fields, *len, buf)) == 0) {
        csv->err = CSV_ERR_ALLOC;
        goto clean;
    }
    *len = n;
    buf_size = 0;
    free(buf);
    return fields;
clean:
    if (csv->err != CSV_ERR_ILLEGAL) {
        csv->line = line_before;
        csv->column = column_before;
    }
    free(buf);
    string_fields_destroy(fields, *len, true);
    *len = 0;
    return NULL;
}

/**
 * @brief Write the fields with the full delimiter between them, append a newline and flush.
 * @param[in,out] csv Open writer.
 * @param[in] row Contiguous array of caller-owned fields in output order, including empty fields.
 * @param[in] n Positive field count.
 * @note When quoting is enabled, quote fields containing the delimiter, a quote or
 * a newline. Double each quote within a quoted field.
 * @post err is CSV_ERR_INTERNAL if writing the row fails.
 */
static inline void csv_write_row(csv_t *const csv,
                                 const string_t *const row,
                                 const size_t n) {
    size_t i;
    size_t j;
    FILE *file;
    bool quoted;

    file = csv->csv_file.fp;
    for (i = 0; i < n; i++) {
        string_t field = row[i];
        j = 0;
        quoted = false;
        if (csv->escape != NULL) {
            string_string(&field, &csv->delim, 0);
            if (field.err != STRING_ERR_NOTFOUND) {
                quoted = true;
            }
            string_string(&field, csv->escape, 0);
            if (field.err != STRING_ERR_NOTFOUND) {
                quoted = true;
            }
            string_chr(&field, '\n', 0);
            if (field.err != STRING_ERR_NOTFOUND) {
                quoted = true;
            }
        }
        if (quoted)
            fputs(csv->escape->buf, file);
        while (j < field.length) {
            if (quoted && csv->escape != NULL && string_string(
                        &field, csv->escape,
                        j)
                == j &&
                field.err == STRING_ERR_OK) {
                fputs(csv->escape->buf, file);
                fputs(csv->escape->buf, file);
                j += csv->escape->length;
            } else {
                putc(field.buf[j], file);
                j += 1;
            }
        }
        if (quoted)
            fputs(csv->escape->buf, file);
        if (i + 1 < n)
            fputs(csv->delim.buf, file);
    }
    putc('\n', file);
    fflush(file);
}