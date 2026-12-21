#ifndef JUCONF_JUNOS_FIREWALL_MATCH_H
#define JUCONF_JUNOS_FIREWALL_MATCH_H

#include <juconf/junos/validators/ipv4_cidr.h>
#include <juconf/junos/validators/port_protocol.h>
#include <juconf/junos/validators/port_range.h>

JUCONF_PUBLIC extern const juconf_validation_section_desc
    juconf_junos_validation_sections[2];

#if defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

static const juconf_node_validation_desc
    juconf_junos_firewall_address_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &juconf_junos_ipv4_cidr_validator,
        1,
        &juconf_junos_validation_sections[1]
    };

static const juconf_node_desc juconf_junos_firewall_source_address_desc = {
    JUCONF_ABI_VERSION,
    "source-address",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    &juconf_junos_firewall_address_validation
};

static const juconf_node_desc
    juconf_junos_firewall_destination_address_desc = {
        JUCONF_ABI_VERSION,
        "destination-address",
        JUCONF_NODE_LEAF,
        NULL,
        0,
        NULL,
        NULL,
        NULL,
        JUCONF_LEAF_STRING,
        &juconf_junos_firewall_address_validation
    };

static const char *const juconf_junos_firewall_protocol_values[] = {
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
    juconf_junos_firewall_protocol_constraints[] = {
        {
            JUCONF_ABI_VERSION,
            JUCONF_CONSTRAINT_ENUM_VALUES,
            {
                .enum_values = {
                    .values = juconf_junos_firewall_protocol_values,
                    .count = sizeof(juconf_junos_firewall_protocol_values) /
                             sizeof(
                                 juconf_junos_firewall_protocol_values[0])
                }
            }
        }
    };

static const juconf_node_validation_desc
    juconf_junos_firewall_protocol_validation = {
        JUCONF_ABI_VERSION,
        false,
        juconf_junos_firewall_protocol_constraints,
        sizeof(juconf_junos_firewall_protocol_constraints) /
            sizeof(juconf_junos_firewall_protocol_constraints[0]),
        NULL,
        0,
        &juconf_junos_validation_sections[1]
    };

static const juconf_node_desc juconf_junos_firewall_protocol_desc = {
    JUCONF_ABI_VERSION,
    "protocol",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_ENUM,
    &juconf_junos_firewall_protocol_validation
};

static const juconf_node_validation_desc
    juconf_junos_firewall_port_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &juconf_junos_port_range_validator,
        1,
        &juconf_junos_validation_sections[1]
    };

static const juconf_node_desc juconf_junos_firewall_source_port_desc = {
    JUCONF_ABI_VERSION,
    "source-port",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    &juconf_junos_firewall_port_validation
};

static const juconf_node_desc juconf_junos_firewall_destination_port_desc = {
    JUCONF_ABI_VERSION,
    "destination-port",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    &juconf_junos_firewall_port_validation
};

static const juconf_node_desc juconf_junos_firewall_term_from_children[] = {
    juconf_junos_firewall_source_address_desc,
    juconf_junos_firewall_destination_address_desc,
    juconf_junos_firewall_protocol_desc,
    juconf_junos_firewall_source_port_desc,
    juconf_junos_firewall_destination_port_desc
};

static const juconf_node_validation_desc
    juconf_junos_firewall_term_from_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &juconf_junos_port_protocol_validator,
        1,
        &juconf_junos_validation_sections[1]
    };

static const juconf_node_desc juconf_junos_firewall_term_from_desc = {
    JUCONF_ABI_VERSION,
    "from",
    JUCONF_NODE_OBJECT,
    juconf_junos_firewall_term_from_children,
    sizeof(juconf_junos_firewall_term_from_children) /
        sizeof(juconf_junos_firewall_term_from_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    &juconf_junos_firewall_term_from_validation
};
#endif

#endif
