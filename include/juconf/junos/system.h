#ifndef JUCONF_JUNOS_SYSTEM_H
#define JUCONF_JUNOS_SYSTEM_H

#include <juconf/validate.h>

JUCONF_PUBLIC extern const juconf_node_desc
    juconf_junos_system_desc;
JUCONF_PUBLIC extern const juconf_node_desc
    juconf_junos_system_children[1];
JUCONF_PUBLIC extern const juconf_node_validation_desc
    juconf_junos_system_validation;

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

#if defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

static const juconf_node_desc juconf_junos_system_host_name_desc = {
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
    juconf_junos_system_host_name_desc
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
#endif

#endif
