#ifndef JUCONF_JUNOS_INTERFACES_UNITS_H
#define JUCONF_JUNOS_INTERFACES_UNITS_H

#include <juconf/junos/interfaces/filter_attachments.h>

#if defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

static const juconf_node_desc juconf_junos_interfaces_inet_children[] = {
    juconf_junos_interfaces_inet_filter_attachment_desc
};

static const juconf_node_desc juconf_junos_interfaces_inet_desc = {
    JUCONF_ABI_VERSION,
    "inet",
    JUCONF_NODE_OBJECT,
    juconf_junos_interfaces_inet_children,
    sizeof(juconf_junos_interfaces_inet_children) /
        sizeof(juconf_junos_interfaces_inet_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_interfaces_family_children[] = {
    juconf_junos_interfaces_inet_desc
};

static const juconf_node_desc juconf_junos_interfaces_family_desc = {
    JUCONF_ABI_VERSION,
    "family",
    JUCONF_NODE_OBJECT,
    juconf_junos_interfaces_family_children,
    sizeof(juconf_junos_interfaces_family_children) /
        sizeof(juconf_junos_interfaces_family_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_interfaces_unit_name_desc = {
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

static const juconf_node_desc juconf_junos_interfaces_unit_children[] = {
    juconf_junos_interfaces_unit_name_desc,
    juconf_junos_interfaces_family_desc
};

static const juconf_node_desc juconf_junos_interfaces_unit_item_desc = {
    JUCONF_ABI_VERSION,
    "unit",
    JUCONF_NODE_OBJECT,
    juconf_junos_interfaces_unit_children,
    sizeof(juconf_junos_interfaces_unit_children) /
        sizeof(juconf_junos_interfaces_unit_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_interfaces_unit_list_desc = {
    JUCONF_ABI_VERSION,
    "unit",
    JUCONF_NODE_LIST,
    NULL,
    0,
    NULL,
    &juconf_junos_interfaces_unit_item_desc,
    "name",
    0,
    NULL
};

static const juconf_node_desc juconf_junos_interfaces_interface_name_desc = {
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

JUCONF_PUBLIC const juconf_node_desc
    juconf_junos_interfaces_interface_children[] = {
    juconf_junos_interfaces_interface_name_desc,
    juconf_junos_interfaces_unit_list_desc
};

static const juconf_node_desc juconf_junos_interfaces_interface_item_desc = {
    JUCONF_ABI_VERSION,
    "interface",
    JUCONF_NODE_OBJECT,
    juconf_junos_interfaces_interface_children,
    sizeof(juconf_junos_interfaces_interface_children) /
        sizeof(juconf_junos_interfaces_interface_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_interfaces_interface_list_desc = {
    JUCONF_ABI_VERSION,
    "interface",
    JUCONF_NODE_LIST,
    NULL,
    0,
    NULL,
    &juconf_junos_interfaces_interface_item_desc,
    "name",
    0,
    NULL
};
#endif

#endif
