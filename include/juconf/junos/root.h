#ifndef JUCONF_JUNOS_ROOT_H
#define JUCONF_JUNOS_ROOT_H

#include <juconf/junos/system.h>
#include <juconf/junos/interfaces.h>
#include <juconf/junos/firewall.h>

JUCONF_PUBLIC extern const juconf_schema_desc juconf_junos_schema;
JUCONF_PUBLIC extern const juconf_validation_section_desc
    juconf_junos_validation_sections[2];

#define JUCONF_JUNOS_VALIDATION_SECTION_COUNT                             \
    (sizeof(juconf_junos_validation_sections) /                           \
     sizeof(juconf_junos_validation_sections[0]))

#if defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

JUCONF_PUBLIC const juconf_validation_section_desc
    juconf_junos_validation_sections[2] = {
        JUCONF_VALIDATION_SECTION("interfaces"),
        JUCONF_VALIDATION_SECTION("firewall")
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
