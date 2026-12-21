#ifndef JUCONF_JUNOS_VALIDATORS_FILTER_REFERENCE_H
#define JUCONF_JUNOS_VALIDATORS_FILTER_REFERENCE_H

#include <juconf/junos/validators/helpers.h>

JUCONF_PUBLIC extern const juconf_validator_desc
    juconf_junos_interface_filter_reference_validator;

#if defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

static juconf_result *
juconf_junos_validator_validate_interface_filter_reference(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    static const char filter_path_text[] =
        "/firewall/family/inet/filter";
    const juconf_value *value;
    const char *reference;
    size_t reference_length = 0;
    juconf_path *filter_path = NULL;
    size_t filter_count = 0;
    bool found = false;
    juconf_result *failure = NULL;

    (void)context;
    value = juconf_tree_get(tree, path, NULL);
    reference = value == NULL
                    ? NULL
                    : juconf_value_as_string(value, &reference_length);
    if (reference == NULL) {
        failure = juconf_validation_failure(
            "interface filter reference is not valid",
            path);
        goto done;
    }
    filter_path = juconf_path_create(
        filter_path_text,
        sizeof(filter_path_text) - 1,
        NULL);
    if (filter_path == NULL) {
        failure = juconf_junos_validator_internal_failure(
            "interface filter reference could not allocate a path",
            path);
        goto done;
    }
    if (juconf_tree_contains(tree, filter_path)) {
        filter_count =
            juconf_tree_child_count(tree, filter_path, NULL);
        for (size_t i = 0; i < filter_count; ++i) {
            const char *filter =
                juconf_tree_child_name_at(tree, filter_path, i);

            if (filter != NULL &&
                strlen(filter) == reference_length &&
                memcmp(filter, reference, reference_length) == 0) {
                found = true;
                break;
            }
        }
    }
    if (!found) {
        failure = juconf_validation_failure(
            "interface filter attachment references an unknown firewall filter",
            path);
    }

done:
    juconf_path_destroy(filter_path);
    return failure;
}

JUCONF_PUBLIC const juconf_validator_desc
    juconf_junos_interface_filter_reference_validator = {
        JUCONF_ABI_VERSION,
        juconf_junos_validator_validate_interface_filter_reference,
        NULL
    };
#endif

#endif
