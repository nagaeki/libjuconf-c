#ifndef JUCONF_JUNOS_EXTENDED_INTERFACES_H
#define JUCONF_JUNOS_EXTENDED_INTERFACES_H

#include <juconf/junos.h>

#if defined(JUCONF_JUNOS_EXTENDED_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

static const juconf_node_desc
    juconf_junos_extended_bind_mac_address_desc = {
        JUCONF_ABI_VERSION,
        "bind-mac-address",
        JUCONF_NODE_LEAF,
        NULL,
        0,
        NULL,
        NULL,
        NULL,
        JUCONF_LEAF_STRING,
        NULL
    };

static const juconf_node_desc
    juconf_junos_extended_interface_children[] = {
        JUCONF_JUNOS_INTERFACES_INTERFACE_CHILDREN_FRAGMENT,
        juconf_junos_extended_bind_mac_address_desc
    };

static const juconf_node_desc juconf_junos_extended_interface_item_desc =
    JUCONF_JUNOS_INTERFACES_INTERFACE_WITH_CHILDREN(
        juconf_junos_extended_interface_children,
        sizeof(juconf_junos_extended_interface_children) /
            sizeof(juconf_junos_extended_interface_children[0]));

static const juconf_node_desc juconf_junos_extended_interface_list_desc =
    JUCONF_JUNOS_INTERFACES_INTERFACE_LIST_WITH_ITEM(
        &juconf_junos_extended_interface_item_desc);

static const juconf_node_desc
    juconf_junos_extended_interfaces_children[] = {
        juconf_junos_extended_interface_list_desc
    };

static const juconf_node_desc juconf_junos_extended_interfaces_desc =
    JUCONF_JUNOS_INTERFACES_WITH_CHILDREN(
        juconf_junos_extended_interfaces_children,
        sizeof(juconf_junos_extended_interfaces_children) /
            sizeof(juconf_junos_extended_interfaces_children[0]));
#endif

#endif
