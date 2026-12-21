#ifndef JUCONF_RESULT_H
#define JUCONF_RESULT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(__GNUC__) || defined(__clang__)
#define JUCONF_PUBLIC __attribute__((visibility("default")))
#define JUCONF_INTERNAL __attribute__((visibility("hidden")))
#else
#define JUCONF_PUBLIC
#define JUCONF_INTERNAL
#endif

#define JUCONF_ABI_VERSION 1u

typedef struct juconf_path juconf_path;
typedef struct juconf_value juconf_value;
typedef struct juconf_tree juconf_tree;
typedef struct juconf_result juconf_result;

typedef enum juconf_status {
    JUCONF_STATUS_OK = 1,
    JUCONF_STATUS_INVALID_ARGUMENT = 2,
    JUCONF_STATUS_INVALID_SCHEMA = 3,
    JUCONF_STATUS_INVALID_JSON = 4,
    JUCONF_STATUS_INVALID_PATH = 5,
    JUCONF_STATUS_INVALID_VALUE = 6,
    JUCONF_STATUS_UNKNOWN_FIELD = 7,
    JUCONF_STATUS_MISSING_REQUIRED = 8,
    JUCONF_STATUS_DUPLICATE_IDENTITY = 9,
    JUCONF_STATUS_VALIDATION_FAILED = 10,
    JUCONF_STATUS_INTERNAL_ERROR = 11
} juconf_status;

JUCONF_PUBLIC juconf_status
juconf_result_status(const juconf_result *result);

JUCONF_PUBLIC const char *
juconf_result_message(const juconf_result *result);

JUCONF_PUBLIC const char *
juconf_result_path(const juconf_result *result);

JUCONF_PUBLIC void
juconf_result_destroy(juconf_result *result);

/*
 * Result-owned implementation interface used by the other modules.
 * It is hidden from declaration-only consumers and is not part of the public
 * ABI.
 */
#if defined(JUCONF_RESULT_IMPLEMENTATION) || \
    defined(JUCONF_SCHEMA_IMPLEMENTATION) || \
    defined(JUCONF_TREE_IMPLEMENTATION) || \
    defined(JUCONF_VALIDATE_IMPLEMENTATION) || \
    defined(JUCONF_EDIT_IMPLEMENTATION) || \
    defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_JUNOS_EXTENDED_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

JUCONF_INTERNAL juconf_result *
juconf_result_internal_new(
    juconf_status status,
    const char *message,
    const char *path);

JUCONF_INTERNAL bool
juconf_result_internal_utf8_valid(
    const char *text,
    size_t length);

#endif

#if defined(JUCONF_RESULT_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)
#include <stdlib.h>
#include <string.h>

struct juconf_result {
    juconf_status status;
    char *message;
    char *path;
};

static char *
juconf_string_copy(const char *text, size_t length)
{
    char *copy = malloc(length + 1);
    if (copy == NULL) {
        return NULL;
    }
    if (length != 0) {
        memcpy(copy, text, length);
    }
    copy[length] = '\0';
    return copy;
}

static juconf_result *
juconf_result_new(
    juconf_status status,
    const char *message,
    const char *path)
{
    juconf_result *result = calloc(1, sizeof(*result));
    if (result == NULL) {
        return NULL;
    }
    result->status = status;
    if (message != NULL) {
        result->message = juconf_string_copy(message, strlen(message));
        if (result->message == NULL) {
            free(result);
            return NULL;
        }
    }
    if (path != NULL) {
        result->path = juconf_string_copy(path, strlen(path));
        if (result->path == NULL) {
            free(result->message);
            free(result);
            return NULL;
        }
    }
    return result;
}

juconf_result *
juconf_result_internal_new(
    juconf_status status,
    const char *message,
    const char *path)
{
    return juconf_result_new(status, message, path);
}

bool
juconf_result_internal_utf8_valid(
    const char *text,
    size_t length)
{
    size_t i = 0;

    if (text == NULL) {
        return length == 0;
    }
    while (i < length) {
        unsigned char first = (unsigned char)text[i];
        size_t remaining = length - i;

        if (first <= 0x7f) {
            ++i;
            continue;
        }
        if (first >= 0xc2 && first <= 0xdf) {
            if (remaining < 2 ||
                ((unsigned char)text[i + 1] & 0xc0) != 0x80) {
                return false;
            }
            i += 2;
            continue;
        }
        if (first >= 0xe0 && first <= 0xef) {
            unsigned char second;

            if (remaining < 3) {
                return false;
            }
            second = (unsigned char)text[i + 1];
            if ((second & 0xc0) != 0x80 ||
                ((unsigned char)text[i + 2] & 0xc0) != 0x80 ||
                (first == 0xe0 && second < 0xa0) ||
                (first == 0xed && second >= 0xa0)) {
                return false;
            }
            i += 3;
            continue;
        }
        if (first >= 0xf0 && first <= 0xf4) {
            unsigned char second;

            if (remaining < 4) {
                return false;
            }
            second = (unsigned char)text[i + 1];
            if ((second & 0xc0) != 0x80 ||
                ((unsigned char)text[i + 2] & 0xc0) != 0x80 ||
                ((unsigned char)text[i + 3] & 0xc0) != 0x80 ||
                (first == 0xf0 && second < 0x90) ||
                (first == 0xf4 && second >= 0x90)) {
                return false;
            }
            i += 4;
            continue;
        }
        return false;
    }
    return true;
}

juconf_status
juconf_result_status(const juconf_result *result)
{
    return result == NULL ? JUCONF_STATUS_INTERNAL_ERROR : result->status;
}

const char *
juconf_result_message(const juconf_result *result)
{
    return result == NULL ? NULL : result->message;
}

const char *
juconf_result_path(const juconf_result *result)
{
    return result == NULL ? NULL : result->path;
}

void
juconf_result_destroy(juconf_result *result)
{
    if (result == NULL) {
        return;
    }
    free(result->message);
    free(result->path);
    free(result);
}
#endif

#endif
