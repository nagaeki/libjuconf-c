#ifndef JUCONF_JUNOS_H
#define JUCONF_JUNOS_H

#include <juconf/validate.h>

/*
 * The published Original Junos subset has this hierarchy:
 *
 *   /system/host-name
 *   /interfaces/interface[]/unit[]/family/inet/filter/{input,output}
 *   /firewall/family/inet/filter[]/term[]/from
 *   /firewall/family/inet/filter[]/term[]/then
 *
 * The items in brackets are Named Ordered Lists identified by "name".
 * A term's "from" may contain source-address, destination-address, protocol,
 * source-port, and destination-port leaves. Addresses are IPv4 addresses or
 * IPv4 prefix lengths from /0 through /32. Ports are decimal ports from 1
 * through 65535 or ascending low-high ranges. A port match requires tcp or udp
 * as the protocol.
 *
 * The "then" object is optional, matching Original Junos behavior. Its
 * presence-only accept, discard, and reject statements use JSON true, and at
 * most one terminating action may be present in a term.
 *
 * Validation sections are "interfaces" and "firewall" in that order. The
 * interfaces section may read firewall filters to check attachment
 * references without invoking firewall validation rules.
 *
 * This schema contains no Linux-specific options. A Consumer can add one
 * under /system by composing the exported fragments:
 *
 *   static const juconf_node_desc system_children[] = {
 *       JUCONF_JUNOS_SYSTEM_CHILDREN_FRAGMENT,
 *       extension_child
 *   };
 *   static const juconf_node_desc system =
 *       JUCONF_JUNOS_SYSTEM_WITH_CHILDREN(
 *           system_children,
 *           sizeof(system_children) / sizeof(system_children[0]));
 *   static const juconf_node_desc root_children[] = {
 *       system,
 *       JUCONF_JUNOS_INTERFACES_FRAGMENT,
 *       JUCONF_JUNOS_FIREWALL_FRAGMENT
 *   };
 *
 * The derived schema reuses juconf_junos_validation_sections so the shared
 * Original Junos rules retain their names and declaration order.
 */
JUCONF_PUBLIC extern const juconf_schema_desc juconf_junos_schema;
JUCONF_PUBLIC extern const juconf_validation_section_desc
    juconf_junos_validation_sections[2];
JUCONF_PUBLIC extern const juconf_node_desc
    juconf_junos_system_desc;
JUCONF_PUBLIC extern const juconf_node_desc
    juconf_junos_system_children[1];
JUCONF_PUBLIC extern const juconf_node_validation_desc
    juconf_junos_system_validation;
JUCONF_PUBLIC extern const juconf_node_desc
    juconf_junos_interfaces_desc;
JUCONF_PUBLIC extern const juconf_node_desc
    juconf_junos_firewall_desc;

#define JUCONF_JUNOS_VALIDATION_SECTION_COUNT                             \
    (sizeof(juconf_junos_validation_sections) /                           \
     sizeof(juconf_junos_validation_sections[0]))

#define JUCONF_JUNOS_SYSTEM_CHILDREN_FRAGMENT                             \
    JUCONF_CHILDREN_FRAGMENT(                                           \
        juconf_junos_system_children,                                     \
        sizeof(juconf_junos_system_children) /                            \
            sizeof(juconf_junos_system_children[0]))

#define JUCONF_JUNOS_SYSTEM_WITH_CHILDREN(children_, child_count_)        \
    {                                                                     \
        .abi_version = JUCONF_ABI_VERSION,                                \
        .name = "system",                                                 \
        .kind = JUCONF_NODE_OBJECT,                                       \
        .children = (children_),                                          \
        .child_count = (child_count_),                                    \
        .validation = &juconf_junos_system_validation                     \
    }

#define JUCONF_JUNOS_INTERFACES_FRAGMENT                                  \
    JUCONF_CHILDREN_FRAGMENT(&juconf_junos_interfaces_desc, 1u)

#define JUCONF_JUNOS_FIREWALL_FRAGMENT                                    \
    JUCONF_CHILDREN_FRAGMENT(&juconf_junos_firewall_desc, 1u)

/*
 * Reusable Original Junos Domain Validators. Consumers may attach these to
 * Consumer Extension nodes with the same value shape, or retain them through
 * a node fragment when deriving a composed Configuration Schema.
 */
JUCONF_PUBLIC extern const juconf_validator_desc
    juconf_junos_ipv4_cidr_validator;
JUCONF_PUBLIC extern const juconf_validator_desc
    juconf_junos_port_range_validator;
JUCONF_PUBLIC extern const juconf_validator_desc
    juconf_junos_port_protocol_validator;
JUCONF_PUBLIC extern const juconf_validator_desc
    juconf_junos_presence_true_validator;
JUCONF_PUBLIC extern const juconf_validator_desc
    juconf_junos_interface_filter_reference_validator;

#if defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

static bool
juconf_junos_parse_decimal(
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

static bool
juconf_junos_ipv4_cidr_syntax_valid(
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
        if (!juconf_junos_parse_decimal(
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
    return juconf_junos_parse_decimal(
        text + position,
        length - position,
        32);
}

static juconf_result *
juconf_junos_validate_ipv4_cidr(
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
        !juconf_junos_ipv4_cidr_syntax_valid(text, length)) {
        return juconf_validation_failure(
            "value is not a valid IPv4 CIDR address",
            path);
    }
    return NULL;
}

JUCONF_PUBLIC const juconf_validator_desc
    juconf_junos_ipv4_cidr_validator = {
        JUCONF_ABI_VERSION,
        juconf_junos_validate_ipv4_cidr,
        NULL
    };

static bool
juconf_junos_port_range_syntax_valid(
    const char *text,
    size_t length)
{
    size_t separator = 0;

    while (separator < length && text[separator] != '-') {
        ++separator;
    }
    if (!juconf_junos_parse_decimal(text, separator, 65535)) {
        return false;
    }
    if (separator == length) {
        return !(length == 1 && text[0] == '0');
    }
    if (!juconf_junos_parse_decimal(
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
juconf_junos_validate_port_range(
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
        !juconf_junos_port_range_syntax_valid(text, length)) {
        return juconf_validation_failure(
            "value is not a valid Junos port or ascending port range",
            path);
    }
    return NULL;
}

JUCONF_PUBLIC const juconf_validator_desc
    juconf_junos_port_range_validator = {
        JUCONF_ABI_VERSION,
        juconf_junos_validate_port_range,
        NULL
    };

static juconf_path *
juconf_junos_child_path(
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
juconf_junos_internal_failure(
    const char *message,
    const juconf_path *path)
{
    return juconf_result_internal_new(
        JUCONF_STATUS_INTERNAL_ERROR,
        message,
        path == NULL ? NULL : juconf_path_text(path));
}

static bool
juconf_junos_protocol_supports_ports(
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
    source_port = juconf_junos_child_path(path, "source-port");
    destination_port =
        juconf_junos_child_path(path, "destination-port");
    protocol = juconf_junos_child_path(path, "protocol");
    if (source_port == NULL ||
        destination_port == NULL ||
        protocol == NULL) {
        failure = juconf_junos_internal_failure(
            "port protocol validation could not allocate a path",
            path);
        goto done;
    }
    has_ports =
        juconf_tree_contains(tree, source_port) ||
        juconf_tree_contains(tree, destination_port);
    if (has_ports &&
        !juconf_junos_protocol_supports_ports(tree, protocol)) {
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

static juconf_result *
juconf_junos_validate_presence_true(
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
        juconf_junos_validate_presence_true,
        NULL
    };

static juconf_result *
juconf_junos_validate_term_actions(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    static const char *const action_names[] = {
        "accept",
        "discard",
        "reject"
    };
    bool found_action = false;

    (void)context;
    for (size_t i = 0;
         i < sizeof(action_names) / sizeof(action_names[0]);
         ++i) {
        juconf_path *action_path =
            juconf_junos_child_path(path, action_names[i]);
        bool present;

        if (action_path == NULL) {
            return juconf_junos_internal_failure(
                "term action validation could not allocate a path",
                path);
        }
        present = juconf_tree_contains(tree, action_path);

        if (present && found_action) {
            juconf_result *failure = juconf_validation_failure(
                "Junos term has multiple terminating actions",
                action_path);

            juconf_path_destroy(action_path);
            return failure;
        }
        juconf_path_destroy(action_path);
        found_action = found_action || present;
    }
    return NULL;
}

static const juconf_validator_desc
    juconf_junos_term_actions_validator = {
        JUCONF_ABI_VERSION,
        juconf_junos_validate_term_actions,
        NULL
    };

static juconf_result *
juconf_junos_validate_interface_filter_reference(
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
        failure = juconf_junos_internal_failure(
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
        juconf_junos_validate_interface_filter_reference,
        NULL
    };

JUCONF_PUBLIC const juconf_validation_section_desc
    juconf_junos_validation_sections[2] = {
        JUCONF_VALIDATION_SECTION("interfaces"),
        JUCONF_VALIDATION_SECTION("firewall")
    };

static const juconf_node_desc juconf_junos_host_name_desc = {
    JUCONF_ABI_VERSION,
    "host-name",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    NULL
};

JUCONF_PUBLIC const juconf_node_validation_desc
    juconf_junos_system_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        NULL,
        0,
        NULL
    };

JUCONF_PUBLIC const juconf_node_desc juconf_junos_system_children[] = {
    juconf_junos_host_name_desc
};

JUCONF_PUBLIC const juconf_node_desc juconf_junos_system_desc = {
    JUCONF_ABI_VERSION,
    "system",
    JUCONF_NODE_OBJECT,
    juconf_junos_system_children,
    sizeof(juconf_junos_system_children) /
        sizeof(juconf_junos_system_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    &juconf_junos_system_validation
};

static const juconf_node_validation_desc
    juconf_junos_interface_filter_reference_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &juconf_junos_interface_filter_reference_validator,
        1,
        &juconf_junos_validation_sections[0]
    };

static const juconf_node_desc juconf_junos_in_filter_input_desc = {
    JUCONF_ABI_VERSION,
    "input",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    &juconf_junos_interface_filter_reference_validation
};

static const juconf_node_desc juconf_junos_in_filter_output_desc = {
    JUCONF_ABI_VERSION,
    "output",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    &juconf_junos_interface_filter_reference_validation
};

static const juconf_node_desc juconf_junos_inet_filter_attachment_children[] = {
    juconf_junos_in_filter_input_desc,
    juconf_junos_in_filter_output_desc
};

static const juconf_node_desc juconf_junos_inet_filter_attachment_desc = {
    JUCONF_ABI_VERSION,
    "filter",
    JUCONF_NODE_OBJECT,
    juconf_junos_inet_filter_attachment_children,
    sizeof(juconf_junos_inet_filter_attachment_children) /
        sizeof(juconf_junos_inet_filter_attachment_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_interface_inet_children[] = {
    juconf_junos_inet_filter_attachment_desc
};

static const juconf_node_desc juconf_junos_interface_inet_desc = {
    JUCONF_ABI_VERSION,
    "inet",
    JUCONF_NODE_OBJECT,
    juconf_junos_interface_inet_children,
    sizeof(juconf_junos_interface_inet_children) /
        sizeof(juconf_junos_interface_inet_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_interface_family_children[] = {
    juconf_junos_interface_inet_desc
};

static const juconf_node_desc juconf_junos_interface_family_desc = {
    JUCONF_ABI_VERSION,
    "family",
    JUCONF_NODE_OBJECT,
    juconf_junos_interface_family_children,
    sizeof(juconf_junos_interface_family_children) /
        sizeof(juconf_junos_interface_family_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_unit_name_desc = {
    JUCONF_ABI_VERSION,
    "name",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    NULL
};

static const juconf_node_desc juconf_junos_unit_children[] = {
    juconf_junos_unit_name_desc,
    juconf_junos_interface_family_desc
};

static const juconf_node_desc juconf_junos_unit_item_desc = {
    JUCONF_ABI_VERSION,
    "unit",
    JUCONF_NODE_OBJECT,
    juconf_junos_unit_children,
    sizeof(juconf_junos_unit_children) / sizeof(juconf_junos_unit_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_unit_list_desc = {
    JUCONF_ABI_VERSION,
    "unit",
    JUCONF_NODE_LIST,
    NULL,
    0,
    NULL,
    &juconf_junos_unit_item_desc,
    "name",
    0,
    NULL
};

static const juconf_node_desc juconf_junos_interface_name_desc = {
    JUCONF_ABI_VERSION,
    "name",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    NULL
};

static const juconf_node_desc juconf_junos_interface_children[] = {
    juconf_junos_interface_name_desc,
    juconf_junos_unit_list_desc
};

static const juconf_node_desc juconf_junos_interface_item_desc = {
    JUCONF_ABI_VERSION,
    "interface",
    JUCONF_NODE_OBJECT,
    juconf_junos_interface_children,
    sizeof(juconf_junos_interface_children) /
        sizeof(juconf_junos_interface_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_interface_list_desc = {
    JUCONF_ABI_VERSION,
    "interface",
    JUCONF_NODE_LIST,
    NULL,
    0,
    NULL,
    &juconf_junos_interface_item_desc,
    "name",
    0,
    NULL
};

static const juconf_node_desc juconf_junos_interfaces_children[] = {
    juconf_junos_interface_list_desc
};

JUCONF_PUBLIC const juconf_node_desc juconf_junos_interfaces_desc = {
    JUCONF_ABI_VERSION,
    "interfaces",
    JUCONF_NODE_OBJECT,
    juconf_junos_interfaces_children,
    sizeof(juconf_junos_interfaces_children) /
        sizeof(juconf_junos_interfaces_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_validation_desc
    juconf_junos_address_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &juconf_junos_ipv4_cidr_validator,
        1,
        &juconf_junos_validation_sections[1]
    };

static const juconf_node_desc juconf_junos_source_address_desc = {
    JUCONF_ABI_VERSION,
    "source-address",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    &juconf_junos_address_validation
};

static const juconf_node_desc juconf_junos_destination_address_desc = {
    JUCONF_ABI_VERSION,
    "destination-address",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    &juconf_junos_address_validation
};

static const char *const juconf_junos_protocol_values[] = {
    "tcp",
    "udp",
    "icmp",
    "icmp6",
    "sctp",
    "esp",
    "ah",
    "gre"
};

static const juconf_constraint_desc
    juconf_junos_protocol_constraints[] = {
        {
            JUCONF_ABI_VERSION,
            JUCONF_CONSTRAINT_ENUM_VALUES,
            {
                .enum_values = {
                    .values = juconf_junos_protocol_values,
                    .count = sizeof(juconf_junos_protocol_values) /
                             sizeof(juconf_junos_protocol_values[0])
                }
            }
        }
    };

static const juconf_node_validation_desc
    juconf_junos_protocol_validation = {
        JUCONF_ABI_VERSION,
        false,
        juconf_junos_protocol_constraints,
        sizeof(juconf_junos_protocol_constraints) /
            sizeof(juconf_junos_protocol_constraints[0]),
        NULL,
        0,
        &juconf_junos_validation_sections[1]
    };

static const juconf_node_desc juconf_junos_protocol_desc = {
    JUCONF_ABI_VERSION,
    "protocol",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_ENUM,
    &juconf_junos_protocol_validation
};

static const juconf_node_validation_desc
    juconf_junos_port_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &juconf_junos_port_range_validator,
        1,
        &juconf_junos_validation_sections[1]
    };

static const juconf_node_desc juconf_junos_source_port_desc = {
    JUCONF_ABI_VERSION,
    "source-port",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    &juconf_junos_port_validation
};

static const juconf_node_desc juconf_junos_destination_port_desc = {
    JUCONF_ABI_VERSION,
    "destination-port",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    &juconf_junos_port_validation
};

static const juconf_node_desc juconf_junos_term_from_children[] = {
    juconf_junos_source_address_desc,
    juconf_junos_destination_address_desc,
    juconf_junos_protocol_desc,
    juconf_junos_source_port_desc,
    juconf_junos_destination_port_desc
};

static const juconf_node_validation_desc
    juconf_junos_term_from_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &juconf_junos_port_protocol_validator,
        1,
        &juconf_junos_validation_sections[1]
    };

static const juconf_node_desc juconf_junos_term_from_desc = {
    JUCONF_ABI_VERSION,
    "from",
    JUCONF_NODE_OBJECT,
    juconf_junos_term_from_children,
    sizeof(juconf_junos_term_from_children) /
        sizeof(juconf_junos_term_from_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    &juconf_junos_term_from_validation
};

static const juconf_node_validation_desc
    juconf_junos_presence_true_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &juconf_junos_presence_true_validator,
        1,
        &juconf_junos_validation_sections[1]
    };

static const juconf_node_desc juconf_junos_term_accept_desc = {
    JUCONF_ABI_VERSION,
    "accept",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_BOOL,
    &juconf_junos_presence_true_validation
};

static const juconf_node_desc juconf_junos_term_discard_desc = {
    JUCONF_ABI_VERSION,
    "discard",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_BOOL,
    &juconf_junos_presence_true_validation
};

static const juconf_node_desc juconf_junos_term_reject_desc = {
    JUCONF_ABI_VERSION,
    "reject",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_BOOL,
    &juconf_junos_presence_true_validation
};

static const juconf_node_desc juconf_junos_term_then_children[] = {
    juconf_junos_term_accept_desc,
    juconf_junos_term_discard_desc,
    juconf_junos_term_reject_desc
};

static const juconf_node_validation_desc
    juconf_junos_term_then_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &juconf_junos_term_actions_validator,
        1,
        &juconf_junos_validation_sections[1]
    };

static const juconf_node_desc juconf_junos_term_then_desc = {
    JUCONF_ABI_VERSION,
    "then",
    JUCONF_NODE_OBJECT,
    juconf_junos_term_then_children,
    sizeof(juconf_junos_term_then_children) /
        sizeof(juconf_junos_term_then_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    &juconf_junos_term_then_validation
};

static const juconf_node_desc juconf_junos_term_name_desc = {
    JUCONF_ABI_VERSION,
    "name",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    NULL
};

static const juconf_node_desc juconf_junos_term_children[] = {
    juconf_junos_term_name_desc,
    juconf_junos_term_from_desc,
    juconf_junos_term_then_desc
};

static const juconf_node_desc juconf_junos_term_item_desc = {
    JUCONF_ABI_VERSION,
    "term",
    JUCONF_NODE_OBJECT,
    juconf_junos_term_children,
    sizeof(juconf_junos_term_children) /
        sizeof(juconf_junos_term_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_term_list_desc = {
    JUCONF_ABI_VERSION,
    "term",
    JUCONF_NODE_LIST,
    NULL,
    0,
    NULL,
    &juconf_junos_term_item_desc,
    "name",
    0,
    NULL
};

static const juconf_node_desc juconf_junos_filter_name_desc = {
    JUCONF_ABI_VERSION,
    "name",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    NULL
};

static const juconf_node_desc juconf_junos_filter_children[] = {
    juconf_junos_filter_name_desc,
    juconf_junos_term_list_desc
};

static const juconf_node_desc juconf_junos_filter_item_desc = {
    JUCONF_ABI_VERSION,
    "filter",
    JUCONF_NODE_OBJECT,
    juconf_junos_filter_children,
    sizeof(juconf_junos_filter_children) /
        sizeof(juconf_junos_filter_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_filter_list_desc = {
    JUCONF_ABI_VERSION,
    "filter",
    JUCONF_NODE_LIST,
    NULL,
    0,
    NULL,
    &juconf_junos_filter_item_desc,
    "name",
    0,
    NULL
};

static const juconf_node_desc juconf_junos_firewall_inet_children[] = {
    juconf_junos_filter_list_desc
};

static const juconf_node_desc juconf_junos_firewall_inet_desc = {
    JUCONF_ABI_VERSION,
    "inet",
    JUCONF_NODE_OBJECT,
    juconf_junos_firewall_inet_children,
    sizeof(juconf_junos_firewall_inet_children) /
        sizeof(juconf_junos_firewall_inet_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_firewall_family_children[] = {
    juconf_junos_firewall_inet_desc
};

static const juconf_node_desc juconf_junos_firewall_family_desc = {
    JUCONF_ABI_VERSION,
    "family",
    JUCONF_NODE_OBJECT,
    juconf_junos_firewall_family_children,
    sizeof(juconf_junos_firewall_family_children) /
        sizeof(juconf_junos_firewall_family_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_firewall_children[] = {
    juconf_junos_firewall_family_desc
};

JUCONF_PUBLIC const juconf_node_desc juconf_junos_firewall_desc = {
    JUCONF_ABI_VERSION,
    "firewall",
    JUCONF_NODE_OBJECT,
    juconf_junos_firewall_children,
    sizeof(juconf_junos_firewall_children) /
        sizeof(juconf_junos_firewall_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_root_children[] = {
    juconf_junos_system_desc,
    juconf_junos_interfaces_desc,
    juconf_junos_firewall_desc
};

static const juconf_node_desc juconf_junos_root_desc = {
    JUCONF_ABI_VERSION,
    "root",
    JUCONF_NODE_OBJECT,
    juconf_junos_root_children,
    sizeof(juconf_junos_root_children) /
        sizeof(juconf_junos_root_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

JUCONF_PUBLIC const juconf_schema_desc juconf_junos_schema = {
    JUCONF_ABI_VERSION,
    "juconf.original-junos",
    1,
    &juconf_junos_root_desc,
    juconf_junos_validation_sections,
    JUCONF_JUNOS_VALIDATION_SECTION_COUNT
};
#endif

#endif
