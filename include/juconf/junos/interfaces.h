#ifndef JUCONF_JUNOS_INTERFACES_H
#define JUCONF_JUNOS_INTERFACES_H

#include <juconf/junos/interfaces/filter_attachments.h>
#include <juconf/junos/interfaces/units.h>

JUCONF_PUBLIC extern const juconf_node_desc
    juconf_junos_interfaces_desc;

#define JUCONF_JUNOS_INTERFACES_FRAGMENT                                  \
    JUCONF_CHILDREN_FRAGMENT(&juconf_junos_interfaces_desc, 1u)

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
