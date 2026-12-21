#ifndef JUCONF_JUNOS_VALIDATORS_PRESENCE_TRUE_H
#define JUCONF_JUNOS_VALIDATORS_PRESENCE_TRUE_H

#include <juconf/junos/validators/helpers.h>

JUCONF_PUBLIC extern const juconf_validator_desc
    juconf_junos_presence_true_validator;

#if defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

static juconf_result *
juconf_junos_validator_validate_presence_true(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    const juconf_value *value;

    (void)context;
    value = juconf_tree_get(tree, path, NULL);
    if (value == NULL || !juconf_value_as_bool(value)) {
        return juconf_validation_failure(
            "presence-only Junos statement must be true",
            path);
    }
    return NULL;
}

JUCONF_PUBLIC const juconf_validator_desc
    juconf_junos_presence_true_validator = {
        JUCONF_ABI_VERSION,
        juconf_junos_validator_validate_presence_true,
        NULL
    };
#endif

#endif
