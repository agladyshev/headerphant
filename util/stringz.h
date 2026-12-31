/**
 * @file stringz.h
 * @author you
 * @brief Dynamic string exercise.
 *
 * I'm gonna level with you my friend,
 * this one here is a doozy. Prepare to
 * write some of the most unsafe and buggy
 * code you've ever written. The off-by-ones,
 * SEGFAULTs, memory corruption is going to be
 * nuts. But the idea is, if you harden this
 * and guarantee its safety over time through
 * testing and improvement, it's a great battle-
 * tested building block for future projects.
 *
 * Good luck, and don't forget them NULL terminators!
 *
 */

#pragma once

#include "helpers.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <arm/limits.h>

typedef enum {
    STRING_ERR_OK,
    STRING_ERR_ALLOC,
    STRING_ERR_IVARG,
    STRING_ERR_NOTFOUND,
} string_err_e;

/**
 * @brief Resizable string. Capacity includes space for the terminator, length excludes it.
 * @req
 * - `string_err_e err`: Status of the last call, including `STRING_ERR_OK`.
 */
typedef struct string_s {
    string_err_e err;
    size_t capacity;
    size_t length;
    char *buf;
} string_t;

/**
 * @brief Borrow the null-terminated buffer until it is resized or freed.
 * @param[in,out] str String.
 * @return Pointer to the buffer.
 */
static inline char *string_cstr(string_t *const str) {
    return str->buf;
}

/**
 * @brief Get the length in bytes, excluding the appended terminator.
 * @param[in,out] str String.
 * @return Byte count.
 */
static inline size_t string_len(string_t *const str) {
    return str->length;
}

static inline size_t str_len(const char *str) {
    size_t len;

    if (str == NULL) {
        return 0;
    }
    len = 0;
    while (str[len] != '\0') {
        len++;
    }
    return len;
}

/**
 * @brief Read one byte.
 * @param[in,out] str String.
 * @param[in] i Zero-based index.
 * @return Byte at i, including the terminator at length.
 * @post If i exceeds the length, return '\0' and set err to STRING_ERR_IVARG.
 */
static inline char string_get(string_t *const str, const size_t i) {
    if (str == NULL)
        return '\0';
    if (i > str->length || str->buf == NULL) {
        str->err = STRING_ERR_IVARG;
        return '\0';
    }
    str->err = STRING_ERR_OK;
    return str->buf[i];
}

/**
 * @brief Replace one byte. Ignore indices at or past the length.
 * @param[in,out] str String.
 * @param[in] c Replacement byte.
 * @param[in] i Zero-based index.
 * @post err is STRING_ERR_IVARG if i is at or past the length.
 */
static inline void
string_set(string_t *const str, const char c, const size_t i) {
    if (str == NULL)
        return;
    if (i >= str->length) {
        str->err = STRING_ERR_IVARG;
        return;
    }
    str->err = STRING_ERR_OK;
    str->buf[i] = c;
}

/**
 * @brief Find the first matching byte at or after from, excluding the appended terminator.
 * @param[in,out] str String to search.
 * @param[in] c Byte to match.
 * @param[in] from Start index.
 * @return Zero-based index on success or zero on failure. Check err before using the index.
 * @post err is STRING_ERR_OK on a match or STRING_ERR_NOTFOUND if no byte matches.
 * @post err is STRING_ERR_IVARG if from exceeds the length.
 */
static inline size_t string_chr(string_t *const str, const char c,
                                const size_t from) {
    size_t i;
    if (str == NULL)
        return 0;
    if (from > str->length) {
        str->err = STRING_ERR_IVARG;
        return 0;
    }
    for (i = from; i < str->length; i++) {
        if (str->buf[i] == c) {
            str->err = STRING_ERR_OK;
            return i;
        }
    }
    str->err = STRING_ERR_NOTFOUND;
    return 0;
}

/**
 * @brief Find the last matching byte at or after from, excluding the appended terminator.
 * @param[in,out] str String to search.
 * @param[in] c Byte to match.
 * @param[in] from Start index.
 * @return Zero-based index on success or zero on failure. Check err before using the index.
 * @post err is STRING_ERR_OK on a match or STRING_ERR_NOTFOUND if no byte matches.
 * @post err is STRING_ERR_IVARG if from exceeds the length.
 */
static inline size_t string_rchr(string_t *const str, const char c,
                                 const size_t from) {
    size_t i;
    if (str == NULL)
        return 0;
    if (from > str->length) {
        str->err = STRING_ERR_IVARG;
        return 0;
    }
    if (str->length < 1) {
        str->err = STRING_ERR_NOTFOUND;
        return 0;
    }
    for (i = 0; i < str->length - from; i++) {
        if (str->buf[str->length - 1 - i] == c) {
            str->err = STRING_ERR_OK;
            return str->length - 1 - i;
        }
    }
    str->err = STRING_ERR_NOTFOUND;
    return 0;
}

/**
 * @brief Find the first substring match at or after from.
 * @param[in,out] str String to search.
 * @param[in] sstr Substring to match.
 * @param[in] from Start index.
 * @return Zero-based index on success or zero on failure. Check err before using the index.
 * @post err is STRING_ERR_OK on a match or STRING_ERR_NOTFOUND if no substring matches.
 * @post err is STRING_ERR_IVARG if from exceeds the length or sstr is empty.
 */
static inline size_t string_string(string_t *const str,
                                   const string_t *const sstr,
                                   const size_t from) {
    size_t i;
    size_t j;

    if (str == NULL)
        return 0;
    if (sstr == NULL || sstr->length == 0 || from > str->length || sstr->length
        > str->length || sstr->buf == NULL || str->buf == NULL) {
        str->err = STRING_ERR_IVARG;
        return 0;
    }
    for (i = from; i < 1 + str->length - sstr->length; i++) {
        j = 0;
        while (j < sstr->length && str->buf[i + j] == sstr->buf[j]) {
            j++;
        }
        if (j == sstr->length) {
            str->err = STRING_ERR_OK;
            return i;
        }
    }
    str->err = STRING_ERR_NOTFOUND;
    return 0;
}

/**
 * @brief Count leading bytes that do not occur in reject.
 * @param[in,out] str String to scan, including any embedded nulls.
 * @param[in] reject Set of bytes that end the span, possibly empty.
 * @return Prefix length, or the full string length if no byte matches.
 * @post str->err is STRING_ERR_OK.
 */
static inline size_t string_cspn(string_t *const str,
                                 const string_t *const reject) {
    bool reject_set[UCHAR_MAX + 1]; // can be improved to use bit-based storage
    size_t i;

    if (str == NULL)
        return 0;
    if (str->buf == NULL || reject == NULL) {
        str->err = STRING_ERR_IVARG;
        return 0;
    }

    memset(reject_set, 0, sizeof reject_set);
    for (i = 0; i < reject->length; i++) {
        reject_set[(unsigned char)(reject->buf[i])] = true;
    }

    for (i = 0; i < str->length && !reject_set[(unsigned char)str->buf[i]]; i
         ++);
    str->err = STRING_ERR_OK;
    return i;
}

/**
 * @brief Initialize a string in caller-provided storage by copying a null-terminated source.
 * @param[out] str Uninitialized or destroyed string.
 * @param[in] cstr Source string.
 * @post err is STRING_ERR_ALLOC if the buffer cannot be allocated.
 */
static inline void string_pinit(string_t *const str, const char *const cstr) {
    size_t i;
    if (str == NULL)
        return;
    if (cstr == NULL) {
        str->err = STRING_ERR_IVARG;
        return;
    };
    str->length = str_len(cstr);
    str->capacity = str->length + 1;
    str->err = STRING_ERR_OK;
    str->buf = malloc(str->capacity);
    if (str->buf == NULL) {
        str->err = STRING_ERR_ALLOC;
        return;
    }
    for (i = 0; i < str->capacity; i++) {
        str->buf[i] = cstr[i];
    }
}

/**
 * @brief Create a string by copying a null-terminated source.
 * @param[in] cstr Source string.
 * @return String with status from string_pinit, or NULL if the object cannot be allocated.
 */
static inline string_t *string_init(const char *const cstr) {
    string_t *str = malloc(sizeof(string_t));
    if (str == NULL)
        return NULL;
    string_pinit(str, cstr);
    return str;
}

/**
 * @brief Make an independent copy of the text up to its first null.
 * @param[in,out] str Source string.
 * @return Caller-owned copy with status from string_init, or NULL if the object cannot be allocated.
 */
static inline string_t *string_dup(string_t *const str) {
    size_t i;
    size_t s_len;
    string_t *new_str;

    if (str == NULL) {
        return NULL;
    }
    new_str = malloc(sizeof(string_t));
    if (new_str == NULL) {
        str->err = STRING_ERR_ALLOC;
        return NULL;
    }
    s_len = str_len(str->buf);
    new_str->buf = malloc(s_len + 1);
    if (new_str->buf == NULL) {
        str->err = STRING_ERR_ALLOC;
        free(new_str);
        return NULL;
    }
    str->err = STRING_ERR_OK;
    new_str->err = STRING_ERR_OK;
    new_str->length = s_len;
    new_str->capacity = s_len + 1;
    for (i = 0; i < s_len; i++) {
        new_str->buf[i] = str->buf[i];
    }
    new_str->buf[i] = '\0';
    return new_str;
}

/**
 * @brief Copy len bytes, including embedded nulls, then append a terminator.
 * @param[in] mem Source bytes.
 * @param[in] len Byte count.
 * @return String with err set, or NULL if the object cannot be allocated.
 */
static inline string_t *string_from_mem(const uint8_t *const mem,
                                        const size_t len) {
    size_t i;
    string_t *new_str;

    if (mem == NULL) {
        return NULL;
    }
    new_str = malloc(sizeof(string_t));
    if (new_str == NULL) {
        return NULL;
    }
    new_str->buf = malloc(len + 1);
    if (new_str->buf == NULL) {
        free(new_str);
        return NULL;
    }
    new_str->err = STRING_ERR_OK;
    new_str->length = len;
    new_str->capacity = len + 1;
    for (i = 0; i < len; i++) {
        new_str->buf[i] = (char)mem[i];
    }
    new_str->buf[i] = '\0';
    return new_str;
}

/**
 * @brief Free the string buffer.
 * @param[in,out] str String (including a zero-initialized or reset string) or NULL.
 * @param[in] free_self Free the object if true. Otherwise reset it for reuse or repeated destruction.
 */
static inline void string_destroy(string_t *const str, const bool free_self) {
    if (str == NULL) {
        return;
    }
    if (str->buf != NULL) {
        free(str->buf);
    }
    if (free_self) {
        free(str);
    } else {
        str->err = STRING_ERR_OK;
        str->buf = NULL;
        str->length = 0;
        str->capacity = 0;
    }
}

/**
 * @brief Release the buffers in a contiguous array of strings.
 * @param[in,out] fields Field array or NULL. Entries may be zero-initialized or already reset.
 * @param[in] len Number of fields.
 * @param[in] free_self True for split results and CSV rows, false for caller-provided storage.
 * @post If free_self is false, reset every field so the whole array can be destroyed again.
 */
static inline void string_fields_destroy(string_t *const fields,
                                         const size_t len,
                                         const bool free_self) {
    size_t i;

    if (fields == NULL)
        return;

    for (i = 0; i < len; i++) {
        string_t *str = (string_t *)fields + i;
        string_destroy(str, false);
    }
    if (free_self) {
        free(fields);
    }
}

/**
 * @brief Destroy strings stored through an array of pointers.
 * @param[in,out] arr Array of string pointers or NULL.
 * @param[in] len Number of strings.
 * @param[in] free_members Free each string object and clear its slot if true.
 * @param[in] free_self Free the pointer array itself if true.
 */
static inline void string_array_destroy(string_t **const arr, const size_t len,
                                        const bool free_members,
                                        const bool free_self) {
    size_t i;

    if (arr == NULL)
        return;

    for (i = 0; i < len; i++) {
        string_t *str = arr[i];
        string_destroy(str, free_members);
    }
    if (free_self) {
        free(arr);
    }
}

/**
 * @brief Replace the contents with a copy of a null-terminated source.
 * @param[in,out] str Destination string.
 * @param[in] cstr Source string, possibly a suffix of the destination.
 * @post On allocation failure, preserve the contents and set err to STRING_ERR_ALLOC.
 */
static inline void
string_from_cstr(string_t *const str, const char *const cstr) {
    size_t i;
    size_t len;
    char *new_buf;
    char *old_buf;

    if (str == NULL) {
        return;
    }
    if (cstr == NULL) {
        str->err = STRING_ERR_IVARG;
        return;
    }
    len = str_len(cstr);
    new_buf = malloc(len + 1);
    if (new_buf == NULL) {
        str->err = STRING_ERR_ALLOC;
        return;
    }
    old_buf = str->buf;
    str->err = STRING_ERR_OK;
    str->length = len;
    str->capacity = str->length + 1;
    str->buf = new_buf;
    for (i = 0; i < str->capacity; i++) {
        str->buf[i] = cstr[i];
    }
    free(old_buf);
}

/**
 * @brief Copy the source up to its first null, replacing the destination.
 * @param[in,out] dest Destination string.
 * @param[in] src Source string, possibly the destination itself.
 * @post dest->err is STRING_ERR_ALLOC on allocation failure.
 */
static inline void string_cpy(string_t *const dest, const string_t *const src) {
    size_t i;
    size_t len;
    char *new_buf;
    char *old_buf;
    char *cstr;

    if (dest == NULL) {
        return;
    }
    if (src == NULL || src->err != STRING_ERR_OK) {
        dest->err = STRING_ERR_IVARG;
        return;
    }
    cstr = src->buf;
    if (cstr == NULL) {
        dest->err = STRING_ERR_IVARG;
        return;
    }
    len = str_len(cstr);
    new_buf = malloc(len + 1);
    if (new_buf == NULL) {
        dest->err = STRING_ERR_ALLOC;
        return;
    }
    old_buf = dest->buf;
    dest->err = STRING_ERR_OK;
    dest->length = len;
    dest->capacity = dest->length + 1;
    dest->buf = new_buf;
    for (i = 0; i < dest->capacity; i++) {
        dest->buf[i] = cstr[i];
    }
    if (old_buf != NULL)
        free(old_buf);
}

/**
 * @brief Compare all content bytes in unsigned order. A proper prefix sorts first.
 * @param[in,out] str1 Left string.
 * @param[in] str2 Right string.
 * @return Negative, zero or positive if str1 is less than, equal to or greater than str2.
 */
static inline int string_cmp(string_t *const str1, const string_t *const str2) {
    size_t i;
    size_t len1 = str1->length;
    size_t len2 = str2->length;
    unsigned char c1;
    unsigned char c2;

    for (i = 0; i < len1 && i < len2; i++) {
        c1 = (unsigned char)str1->buf[i];
        c2 = (unsigned char)str2->buf[i];
        if (c1 != c2) {
            return c1 > c2 ? 1 : -1;
        }
    }

    if (len1 == len2) {
        return 0;
    }
    return len1 > len2 ? 1 : -1;
}

/**
 * @brief Initialize a concatenation in caller-provided storage.
 * @param[out] dest Uninitialized or destroyed string distinct from both inputs.
 * @param[in] str1 First string.
 * @param[in] str2 Second string.
 * @post Copy all bytes including embedded nulls. On failure set dest->err to STRING_ERR_ALLOC.
 */
static inline void string_pcat(string_t *const dest, const string_t *const str1,
                               const string_t *const str2) {
    size_t i;
    if (dest == NULL)
        return;
    if (str1 == NULL || str2 == NULL || str1->buf == NULL || str2->buf ==
        NULL) {
        dest->err = STRING_ERR_IVARG;
        return;
    }
    dest->length = str1->length + str2->length;
    dest->capacity = dest->length + 1;
    dest->err = STRING_ERR_OK;
    dest->buf = malloc(str1->length + str2->capacity);
    if (dest->buf == NULL) {
        dest->err = STRING_ERR_IVARG;
        return;
    }
    for (i = 0; i < str1->length; i++) {
        dest->buf[i] = str1->buf[i];
    }
    for (i = 0; i < str2->capacity; i++) {
        dest->buf[i + str1->length] = str2->buf[i];
    }
}

/**
 * @brief Concatenate two strings without changing their contents.
 * @param[in,out] str1 First string.
 * @param[in] str2 Second string.
 * @return String with err set, or NULL if the object cannot be allocated.
 * @post str1->err is STRING_ERR_ALLOC on allocation failure.
 */
static inline string_t *string_cat(string_t *const str1,
                                   const string_t *const str2) {
    string_t *dest = malloc(sizeof(string_t));
    if (dest == NULL) {
        str1->err = STRING_ERR_ALLOC;
        return NULL;
    }
    dest->buf = NULL;
    dest->err = STRING_ERR_OK;
    dest->length = 0;
    dest->capacity = 0;
    string_pcat(dest, str1, str2);
    if (dest->err != STRING_ERR_OK) {
        str1->err = dest->err;
        string_destroy(dest, true);
        return NULL;
    }
    return dest;
}

/**
 * @brief Initialize a joined string in caller-provided storage.
 * @param[out] dest Uninitialized or destroyed string distinct from the inputs and separator.
 * @param[in] strs Contiguous array of strings, including any empty fields.
 * @param[in] n Number of strings. Zero produces an empty string.
 * @param[in] by Separator inserted between adjacent strings.
 * @post Copy all bytes including embedded nulls. On failure set dest->err to STRING_ERR_ALLOC.
 */
static inline void string_pjoin(string_t *const dest,
                                const string_t *const strs, const size_t n,
                                const string_t *const by) {
    size_t i;
    size_t j;
    size_t k;
    size_t bys_len;
    size_t strs_len;

    if (dest == NULL)
        return;
    if (by == NULL) {
        dest->err = STRING_ERR_IVARG;
        return;
    }

    strs_len = 0;
    bys_len = 0;
    for (i = 0; i < n; i++) {
        if (does_sum_overflow_size(strs_len, strs[i].length) ||
            does_sum_overflow_size(bys_len, by->length)) {
            dest->err = STRING_ERR_ALLOC;
            return;
        }
        strs_len += strs[i].length;
        if (i + 1 < n)
            bys_len += by->length;
    }
    if (does_sum_overflow_size(strs_len, bys_len + 1)) {
        dest->err = STRING_ERR_ALLOC;
        return;
    }
    dest->buf = malloc(strs_len + bys_len + 1);
    if (dest->buf == NULL) {
        dest->err = STRING_ERR_ALLOC;
        return;
    }
    k = 0;
    for (i = 0; i < n; i++) {
        // check each str buf for NULL?
        string_t str = strs[i];
        for (j = 0; j < str.length; j++) {
            dest->buf[k] = str.buf[j];
            k++;
        }
        if (i + 1 < n) {
            for (j = 0; j < by->length; j++) {
                dest->buf[k] = by->buf[j]; //invalid write
                k++;
            }
        }
    }
    dest->length = strs_len + bys_len;
    dest->capacity = strs_len + bys_len + 1;
    dest->err = STRING_ERR_OK;
    dest->buf[k] = '\0'; // bad write
}

/**
 * @brief Join strings in order with a separator between adjacent entries only.
 * @param[in] strs Contiguous array of caller-owned strings, including any empty fields.
 * @param[in] n Number of strings. Zero produces an empty string.
 * @param[in] by Separator string, possibly empty or several bytes long.
 * @return Caller-owned string, or NULL if the object cannot be allocated.
 * @post Copy all content bytes, including embedded nulls. On buffer allocation
 * failure the returned string has err set to STRING_ERR_ALLOC.
 */
static inline string_t *string_join(const string_t *const strs, const size_t n,
                                    const string_t *const by) {
    string_t *dest = malloc(sizeof(string_t));
    if (dest == NULL) {
        return NULL;
    }
    dest->buf = NULL;
    dest->err = STRING_ERR_OK;
    dest->length = 0;
    dest->capacity = 0;
    string_pjoin(dest, strs, n, by);
    if (dest->err != STRING_ERR_OK) {
        dest->err = dest->err;
    }
    return dest;
}

/**
 * @brief Split from the given byte offset, preserving empty fields.
 * @param[in,out] str Source string.
 * @param[in] token Delimiter byte, possibly null, excluded from the fields.
 * @param[in] from Start index.
 * @param[out] len Field count, or zero on failure.
 * @return Contiguous array of independent strings, or NULL on failure.
 * @note Release the result with string_fields_destroy(fields, len, true).
 * @post Starting at the end yields one empty field. Starting past it sets STRING_ERR_IVARG.
 * @post err is STRING_ERR_ALLOC on allocation failure.
 */
static inline string_t *string_ctoken(string_t *const str, const char token,
                                      const size_t from, size_t *const len) {
    size_t i;
    size_t field_i;
    size_t field_len;

    if (from > str->length) {
        str->err = STRING_ERR_IVARG;
        *len = 0;
        return NULL;
    }

    *len = 1; // for starting at the end
    for (i = from; i < str->length; i++) {
        if (str->buf[i] == token) {
            *len += 1;
        }
    }

    string_t *fields = malloc(*len * sizeof(string_t));
    if (fields == NULL) {
        str->err = STRING_ERR_ALLOC;
        *len = 0;
        return NULL;
    }
    memset(fields, 0, *len * sizeof(string_t));

    field_i = 0;
    field_len = 0;
    for (i = from; i < str->length; i++) {
        if (str->buf[i] == token) {
            // allocate
            fields[field_i].buf = malloc(field_len + 1);
            if (fields[field_i].buf == NULL && field_len != 0) {
                str->err = STRING_ERR_ALLOC;
                string_fields_destroy(fields, *len, true);
                // hopefully memset to 0 prevents possible initialized errors
                *len = 0;
                return NULL;
            }
            memmove(fields[field_i].buf, &str->buf[i - field_len], field_len);
            fields[field_i].buf[field_len] = '\0';
            fields[field_i].length = field_len;
            fields[field_i].capacity = field_len + 1;
            //
            field_i += 1;
            field_len = 0;
        } else {
            field_len += 1;
        }
    }
    // allocate last (even if empty)
    fields[field_i].buf = malloc(field_len + 1);
    if (fields[field_i].buf == NULL && field_len != 0) {
        str->err = STRING_ERR_ALLOC;
        string_fields_destroy(fields, *len, true);
        // hopefully memset to 0 prevents possible initialized errors
        *len = 0;
        return NULL;
    }
    memmove(fields[field_i].buf, &str->buf[i - field_len], field_len);
    fields[field_i].buf[field_len] = '\0';
    fields[field_i].length = field_len;
    fields[field_i].capacity = field_len + 1;
    //
    str->err = STRING_ERR_OK;
    return fields;
}

/**
 * @brief Split on complete, non-overlapping delimiters and preserve empty fields.
 * @param[in,out] str Source string.
 * @param[in] token Nonempty delimiter, excluded from the fields.
 * @param[in] from Start index.
 * @param[out] len Field count, or zero on failure.
 * @return Contiguous array of independent strings, or NULL on failure.
 * @note Release the result with string_fields_destroy(fields, len, true).
 * @post Starting at the end yields one empty field. An empty delimiter or a start
 * past the end sets STRING_ERR_IVARG.
 * @post err is STRING_ERR_ALLOC on allocation failure.
 */
static inline string_t *string_stoken(string_t *const str,
                                      const string_t *const token,
                                      const size_t from, size_t *const len) {
    size_t i;
    size_t field_i;
    size_t field_len;
    size_t field_start;

    if (from > str->length) {
        str->err = STRING_ERR_IVARG;
        *len = 0;
        return NULL;
    }

    i = string_string(str, token, from);
    if (str->err == STRING_ERR_IVARG) {
        str->err = STRING_ERR_IVARG;
        *len = 0;
        return NULL;
    }
    *len = 1;
    while (str->err != STRING_ERR_NOTFOUND) {
        *len += 1;
        i = string_string(str, token, i + token->length);
    }
    str->err = STRING_ERR_OK;
    string_t *fields = malloc(*len * sizeof(string_t));
    if (fields == NULL) {
        str->err = STRING_ERR_ALLOC;
        *len = 0;
        return NULL;
    }
    memset(fields, 0, *len * sizeof(string_t));

    field_i = 0;
    field_start = from;

    i = string_string(str, token, from);
    while (str->err != STRING_ERR_NOTFOUND) {
        // allocate
        field_len = i - field_start;
        fields[field_i].buf = malloc(field_len + 1);
        if (fields[field_i].buf == NULL && field_len != 0) {
            str->err = STRING_ERR_ALLOC;
            string_fields_destroy(fields, *len, true);
            // hopefully memset to 0 prevents possible initialized errors
            *len = 0;
            return NULL;
        }
        memmove(fields[field_i].buf, &str->buf[field_start], field_len);
        fields[field_i].buf[field_len] = '\0';
        fields[field_i].length = field_len;
        fields[field_i].capacity = field_len + 1;
        // increment loop:
        field_i += 1;
        field_start = i + token->length;
        i = string_string(str, token, i + token->length);
    }
    str->err = STRING_ERR_OK;
    // allocate last (even if empty)
    field_len = str->length - field_start;
    fields[field_i].buf = malloc(field_len + 1);
    if (fields[field_i].buf == NULL && field_len != 0) {
        str->err = STRING_ERR_ALLOC;
        string_fields_destroy(fields, *len, true);
        // hopefully memset to 0 prevents possible initialized errors
        *len = 0;
        return NULL;
    }
    memmove(fields[field_i].buf, &str->buf[field_start], field_len);
    fields[field_i].buf[field_len] = '\0';
    fields[field_i].length = field_len;
    fields[field_i].capacity = field_len + 1;
    //
    str->err = STRING_ERR_OK;
    return fields;
}

static inline string_t *string_zero_of_size(size_t len) {
    string_t *str = malloc(sizeof(string_t));
    if (str == NULL)
        return NULL;
    if (does_sum_overflow_size(len, 1)) {
        free(str);
        return NULL;
    }
    str->length = 0;
    str->capacity = len + 1;
    str->err = STRING_ERR_OK;
    str->buf = calloc(str->capacity, 1);
    if (str->buf == NULL) {
        free(str);
        return NULL;
    }
    return str;
}

// if str is uninitialized, initialize and populate with mem contents
// if str is initialized, realloc string size and append
// always null-terminate
static inline void string_append_mem(string_t *const str, uint8_t *const mem,
                                     size_t size) {
    size_t new_length, new_capacity;
    char *new_buf;

    if (str == NULL)
        return;
    if (mem == NULL) {
        str->err = STRING_ERR_IVARG;
        return;
    }
    if (size == 0) {
        return;
    }
    if (does_sum_overflow_size(str->length + 1, size)) {
        str->err = STRING_ERR_ALLOC;
        return;
    }
    new_length = str->length + size;
    new_capacity = new_length + 1;

    new_buf = realloc(str->buf, new_capacity);
    if (new_buf == NULL) {
        str->err = STRING_ERR_ALLOC;
        return;
    }
    if (size > 0) {
        memcpy(new_buf + str->length, mem, size);
    }
    new_buf[new_length] = '\0';
    str->buf = new_buf;
    str->length = new_length;
    str->capacity = new_capacity;
    str->err = STRING_ERR_OK;
}

static inline size_t
string_fields_add(string_t **fields, size_t len, char *cstr) {
    string_t *temp;
    string_t *str;

    if (
        does_product_overflow_size(sizeof(string_t), len) ||
        does_sum_overflow_size(sizeof(string_t) * len, sizeof(string_t))) {
        return 0;
    }
    if (*fields == NULL) {
        temp = malloc(sizeof(string_t));
    } else {
        temp = realloc(*fields, (sizeof(string_t)) * (len + 1));
    }
    if (temp == NULL) {
        return 0;
    }
    *fields = temp;
    str = string_init(cstr); // takes null-terminated str, that's fine
    if (str == NULL || str->err != STRING_ERR_OK) {
        string_destroy(str, true);
        return 0;
    }
    (*fields)[len].length = str->length;
    (*fields)[len].err = str->err;
    (*fields)[len].buf = str->buf;
    (*fields)[len].capacity = str->capacity;
    free(str);
    return len + 1;
}