#ifndef JUCONF_JUNOS_VALIDATORS_PORT_PROTOCOL_H
#define JUCONF_JUNOS_VALIDATORS_PORT_PROTOCOL_H

#include <juconf/junos/validators/helpers.h>

JUCONF_PUBLIC extern const juconf_validator_desc
    juconf_junos_port_protocol_validator;

#if defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

static bool
juconf_junos_validator_protocol_supports_ports(
    const juconf_tree *tree,
    const juconf_path *protocol_path)
{
    const juconf_value *value;
    const char *protocol;
    size_t length = 0;

    if (!juconf_tree_contains(tree, protocol_path)) {
        return false;
    }
    value = juconf_tree_get(tree, protocol_path, NULL);
    protocol = value == NULL
                   ? NULL
                   : juconf_value_as_string(value, &length);
    return protocol != NULL &&
           ((length == 3 && memcmp(protocol, "tcp", 3) == 0) ||
            (length == 3 && memcmp(protocol, "udp", 3) == 0));
}

static juconf_result *
juconf_junos_validate_port_protocol(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    juconf_path *source_port = NULL;
    juconf_path *destination_port = NULL;
    juconf_path *protocol = NULL;
    bool has_ports;
    bool valid = true;
    juconf_result *failure = NULL;

    (void)context;
    source_port = juconf_junos_validator_child_path(path, "source-port");
    destination_port =
        juconf_junos_validator_child_path(path, "destination-port");
    protocol = juconf_junos_validator_child_path(path, "protocol");
    if (source_port == NULL ||
        destination_port == NULL ||
        protocol == NULL) {
        failure = juconf_junos_validator_internal_failure(
            "port protocol validation could not allocate a path",
            path);
        goto done;
    }
    has_ports =
        juconf_tree_contains(tree, source_port) ||
        juconf_tree_contains(tree, destination_port);
    if (has_ports &&
        !juconf_junos_validator_protocol_supports_ports(tree, protocol)) {
        valid = false;
    }
    if (!valid) {
        failure = juconf_validation_failure(
            "port matches require a tcp or udp protocol",
            protocol);
    }

done:
    juconf_path_destroy(source_port);
    juconf_path_destroy(destination_port);
    juconf_path_destroy(protocol);
    return failure;
}

JUCONF_PUBLIC const juconf_validator_desc
    juconf_junos_port_protocol_validator = {
        JUCONF_ABI_VERSION,
        juconf_junos_validate_port_protocol,
        NULL
    };
#endif

#endif
