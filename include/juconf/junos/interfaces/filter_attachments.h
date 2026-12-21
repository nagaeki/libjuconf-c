#ifndef JUCONF_JUNOS_INTERFACES_FILTER_ATTACHMENTS_H
#define JUCONF_JUNOS_INTERFACES_FILTER_ATTACHMENTS_H

#include <juconf/junos/validators/filter_reference.h>

JUCONF_PUBLIC extern const juconf_validation_section_desc
    juconf_junos_validation_sections[2];

#if defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

static const juconf_node_validation_desc
    juconf_junos_interfaces_filter_reference_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &juconf_junos_interface_filter_reference_validator,
        1,
        &juconf_junos_validation_sections[0]
    };

static const juconf_node_desc juconf_junos_interfaces_in_filter_input_desc = {
    JUCONF_ABI_VERSION,
    "input",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    &juconf_junos_interfaces_filter_reference_validation
};

static const juconf_node_desc juconf_junos_interfaces_in_filter_output_desc = {
    JUCONF_ABI_VERSION,
    "output",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    &juconf_junos_interfaces_filter_reference_validation
};

static const juconf_node_desc
    juconf_junos_interfaces_inet_filter_attachment_children[] = {
        juconf_junos_interfaces_in_filter_input_desc,
        juconf_junos_interfaces_in_filter_output_desc
    };

static const juconf_node_desc
    juconf_junos_interfaces_inet_filter_attachment_desc = {
        JUCONF_ABI_VERSION,
        "filter",
        JUCONF_NODE_OBJECT,
        juconf_junos_interfaces_inet_filter_attachment_children,
        sizeof(juconf_junos_interfaces_inet_filter_attachment_children) /
            sizeof(
                juconf_junos_interfaces_inet_filter_attachment_children[0]),
        NULL,
        NULL,
        NULL,
        0,
        NULL
    };
#endif

#endif
