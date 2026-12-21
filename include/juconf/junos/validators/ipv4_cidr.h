#ifndef JUCONF_JUNOS_VALIDATORS_IPV4_CIDR_H
#define JUCONF_JUNOS_VALIDATORS_IPV4_CIDR_H

#include <juconf/junos/validators/helpers.h>

JUCONF_PUBLIC extern const juconf_validator_desc
    juconf_junos_ipv4_cidr_validator;

#if defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

static bool
juconf_junos_validator_ipv4_cidr_syntax_valid(
    const char *text,
    size_t length)
{
    size_t position = 0;

    for (size_t octet = 0; octet < 4; ++octet) {
        size_t start = position;

        while (position < length &&
               text[position] >= '0' && text[position] <= '9') {
            ++position;
        }
        if (!juconf_junos_validator_parse_decimal(
                text + start, position - start, 255)) {
            return false;
        }
        if (octet != 3) {
            if (position >= length || text[position] != '.') {
                return false;
            }
            ++position;
        }
    }
    if (position == length) {
        return true;
    }
    if (text[position] != '/' || position + 1 >= length) {
        return false;
    }
    ++position;
    return juconf_junos_validator_parse_decimal(
        text + position,
        length - position,
        32);
}

static juconf_result *
juconf_junos_validator_validate_ipv4_cidr(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    const juconf_value *value;
    const char *text;
    size_t length = 0;

    (void)context;
    value = juconf_tree_get(tree, path, NULL);
    text = value == NULL
               ? NULL
               : juconf_value_as_string(value, &length);
    if (text == NULL ||
        !juconf_junos_validator_ipv4_cidr_syntax_valid(text, length)) {
        return juconf_validation_failure(
            "value is not a valid IPv4 CIDR address",
            path);
    }
    return NULL;
}

JUCONF_PUBLIC const juconf_validator_desc
    juconf_junos_ipv4_cidr_validator = {
        JUCONF_ABI_VERSION,
        juconf_junos_validator_validate_ipv4_cidr,
        NULL
    };
#endif

#endif
