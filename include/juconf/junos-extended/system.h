#ifndef JUCONF_JUNOS_EXTENDED_SYSTEM_H
#define JUCONF_JUNOS_EXTENDED_SYSTEM_H

#include <juconf/junos.h>

#if defined(JUCONF_JUNOS_EXTENDED_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

static const juconf_node_desc
    juconf_junos_extended_firewall_backend_desc = {
        JUCONF_ABI_VERSION,
        "firewall-backend",
        JUCONF_NODE_LEAF,
        NULL,
        0,
        NULL,
        NULL,
        NULL,
        JUCONF_LEAF_STRING,
        NULL
    };

static const juconf_node_desc juconf_junos_extended_system_children[] = {
    JUCONF_JUNOS_SYSTEM_CHILDREN_FRAGMENT,
    juconf_junos_extended_firewall_backend_desc
};

static const juconf_node_desc juconf_junos_extended_system_desc =
    JUCONF_JUNOS_SYSTEM_WITH_CHILDREN(
        juconf_junos_extended_system_children,
        sizeof(juconf_junos_extended_system_children) /
            sizeof(juconf_junos_extended_system_children[0]));
#endif

#endif
