#ifndef JUCONF_JUNOS_VALIDATORS_PORT_RANGE_H
#define JUCONF_JUNOS_VALIDATORS_PORT_RANGE_H

#include <juconf/junos/validators/helpers.h>

JUCONF_PUBLIC extern const juconf_validator_desc
    juconf_junos_port_range_validator;

#if defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

static bool
juconf_junos_validator_port_range_syntax_valid(
    const char *text,
    size_t length)
{
    size_t separator = 0;

    while (separator < length && text[separator] != '-') {
        ++separator;
    }
    if (!juconf_junos_validator_parse_decimal(text, separator, 65535)) {
        return false;
    }
    if (separator == length) {
        return !(length == 1 && text[0] == '0');
    }
    if (!juconf_junos_validator_parse_decimal(
            text + separator + 1,
            length - separator - 1,
            65535)) {
        return false;
    }
    {
        unsigned int lower = 0;
        unsigned int upper = 0;

        for (size_t i = 0; i < separator; ++i) {
            lower = lower * 10 + (unsigned int)(text[i] - '0');
        }
        for (size_t i = separator + 1; i < length; ++i) {
            upper = upper * 10 + (unsigned int)(text[i] - '0');
        }
        return lower >= 1 && upper >= lower;
    }
}

static juconf_result *
juconf_junos_validator_validate_port_range(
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
        !juconf_junos_validator_port_range_syntax_valid(text, length)) {
        return juconf_validation_failure(
            "value is not a valid Junos port or ascending port range",
            path);
    }
    return NULL;
}

JUCONF_PUBLIC const juconf_validator_desc
    juconf_junos_port_range_validator = {
        JUCONF_ABI_VERSION,
        juconf_junos_validator_validate_port_range,
        NULL
    };
#endif

#endif
