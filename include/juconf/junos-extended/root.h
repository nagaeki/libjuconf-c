#ifndef JUCONF_JUNOS_EXTENDED_ROOT_H
#define JUCONF_JUNOS_EXTENDED_ROOT_H

#include <juconf/junos-extended/system.h>
#include <juconf/junos-extended/interfaces.h>

JUCONF_PUBLIC extern const juconf_schema_desc
    juconf_junos_extended_schema;

#if defined(JUCONF_JUNOS_EXTENDED_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

static const juconf_node_desc juconf_junos_extended_root_children[] = {
    juconf_junos_extended_system_desc,
    juconf_junos_extended_interfaces_desc,
    JUCONF_JUNOS_FIREWALL_FRAGMENT
};

static const juconf_node_desc juconf_junos_extended_root_desc = {
    JUCONF_ABI_VERSION,
    "root",
    JUCONF_NODE_OBJECT,
    juconf_junos_extended_root_children,
    sizeof(juconf_junos_extended_root_children) /
        sizeof(juconf_junos_extended_root_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

JUCONF_PUBLIC const juconf_schema_desc
    juconf_junos_extended_schema = {
        JUCONF_ABI_VERSION,
        "juconf.junos-extended",
        2,
        &juconf_junos_extended_root_desc,
        juconf_junos_validation_sections,
        JUCONF_JUNOS_VALIDATION_SECTION_COUNT
    };
#endif

#endif
