#ifndef JUCONF_JUNOS_VALIDATORS_HELPERS_H
#define JUCONF_JUNOS_VALIDATORS_HELPERS_H

#include <juconf/validate.h>

#if defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

static bool
juconf_junos_validator_parse_decimal(
    const char *text,
    size_t length,
    unsigned int maximum)
{
    unsigned int parsed = 0;

    if (length == 0 || (length > 1 && text[0] == '0')) {
        return false;
    }
    for (size_t i = 0; i < length; ++i) {
        unsigned int digit;

        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
        digit = (unsigned int)(text[i] - '0');
        if (parsed > maximum / 10 ||
            (parsed == maximum / 10 &&
             digit > maximum % 10)) {
            return false;
        }
        parsed = parsed * 10 + digit;
    }
    return true;
}

static juconf_path *
juconf_junos_validator_child_path(
    const juconf_path *parent,
    const char *name)
{
    const char *parent_text = juconf_path_text(parent);
    size_t parent_length;
    size_t name_length;
    size_t separator_length;
    size_t total_length;
    char *text;
    juconf_path *path;

    if (parent_text == NULL || name == NULL) {
        return NULL;
    }
    parent_length = strlen(parent_text);
    name_length = strlen(name);
    if (parent_length == 0) {
        return NULL;
    }
    separator_length =
        parent_length == 1 && parent_text[0] == '/' ? 0 : 1;
    if (parent_length > (size_t)-1 - name_length -
                             separator_length) {
        return NULL;
    }
    total_length =
        parent_length + separator_length + name_length;
    text = malloc(total_length + 1);
    if (text == NULL) {
        return NULL;
    }
    memcpy(text, parent_text, parent_length);
    if (separator_length != 0) {
        text[parent_length] = '/';
    }
    memcpy(
        text + parent_length + separator_length,
        name,
        name_length);
    text[total_length] = '\0';
    path = juconf_path_create(text, total_length, NULL);
    free(text);
    return path;
}

static juconf_result *
juconf_junos_validator_internal_failure(
    const char *message,
    const juconf_path *path)
{
    return juconf_result_internal_new(
        JUCONF_STATUS_INTERNAL_ERROR,
        message,
        path == NULL ? NULL : juconf_path_text(path));
}
#endif

#endif
