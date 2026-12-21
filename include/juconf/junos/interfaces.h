#ifndef JUCONF_JUNOS_INTERFACES_H
#define JUCONF_JUNOS_INTERFACES_H

#include <juconf/junos/interfaces/filter_attachments.h>
#include <juconf/junos/interfaces/units.h>

JUCONF_PUBLIC extern const juconf_node_desc
    juconf_junos_interfaces_desc;
JUCONF_PUBLIC extern const juconf_node_desc
    juconf_junos_interfaces_interface_children[2];

#define JUCONF_JUNOS_INTERFACES_FRAGMENT                                  \
    JUCONF_CHILDREN_FRAGMENT(&juconf_junos_interfaces_desc, 1u)

#define JUCONF_JUNOS_INTERFACES_INTERFACE_CHILDREN_FRAGMENT               \
    JUCONF_CHILDREN_FRAGMENT(                                           \
        juconf_junos_interfaces_interface_children,                       \
        sizeof(juconf_junos_interfaces_interface_children) /              \
            sizeof(juconf_junos_interfaces_interface_children[0]))

#define JUCONF_JUNOS_INTERFACES_INTERFACE_WITH_CHILDREN(                  \
    children_, child_count_)                                              \
    {                                                                     \
        .abi_version = JUCONF_ABI_VERSION,                                \
        .name = "interface",                                              \
        .kind = JUCONF_NODE_OBJECT,                                       \
        .children = (children_),                                          \
        .child_count = (child_count_)                                     \
    }

#define JUCONF_JUNOS_INTERFACES_INTERFACE_LIST_WITH_ITEM(item_)           \
    {                                                                     \
        .abi_version = JUCONF_ABI_VERSION,                                \
        .name = "interface",                                              \
        .kind = JUCONF_NODE_LIST,                                         \
        .list_item = (item_),                                             \
        .identity_leaf = "name"                                           \
    }

#define JUCONF_JUNOS_INTERFACES_WITH_CHILDREN(                           \
    children_, child_count_)                                              \
    {                                                                     \
        .abi_version = JUCONF_ABI_VERSION,                                \
        .name = "interfaces",                                             \
        .kind = JUCONF_NODE_OBJECT,                                       \
        .children = (children_),                                          \
        .child_count = (child_count_)                                     \
    }

#if defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

static const juconf_node_desc
    juconf_junos_interfaces_children[] = {
        juconf_junos_interfaces_interface_list_desc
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
#endif

#endif
