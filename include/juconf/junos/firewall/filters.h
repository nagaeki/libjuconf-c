#ifndef JUCONF_JUNOS_FIREWALL_FILTERS_H
#define JUCONF_JUNOS_FIREWALL_FILTERS_H

#include <juconf/junos/firewall/terms.h>

#if defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

static const juconf_node_desc juconf_junos_firewall_filter_name_desc = {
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

static const juconf_node_desc juconf_junos_firewall_filter_children[] = {
    juconf_junos_firewall_filter_name_desc,
    juconf_junos_firewall_term_list_desc
};

static const juconf_node_desc juconf_junos_firewall_filter_item_desc = {
    JUCONF_ABI_VERSION,
    "filter",
    JUCONF_NODE_OBJECT,
    juconf_junos_firewall_filter_children,
    sizeof(juconf_junos_firewall_filter_children) /
        sizeof(juconf_junos_firewall_filter_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_firewall_filter_list_desc = {
    JUCONF_ABI_VERSION,
    "filter",
    JUCONF_NODE_LIST,
    NULL,
    0,
    NULL,
    &juconf_junos_firewall_filter_item_desc,
    "name",
    0,
    NULL
};

static const juconf_node_desc juconf_junos_firewall_inet_children[] = {
    juconf_junos_firewall_filter_list_desc
};

static const juconf_node_desc juconf_junos_firewall_inet_desc = {
    JUCONF_ABI_VERSION,
    "inet",
    JUCONF_NODE_OBJECT,
    juconf_junos_firewall_inet_children,
    sizeof(juconf_junos_firewall_inet_children) /
        sizeof(juconf_junos_firewall_inet_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_firewall_family_children[] = {
    juconf_junos_firewall_inet_desc
};

static const juconf_node_desc juconf_junos_firewall_family_desc = {
    JUCONF_ABI_VERSION,
    "family",
    JUCONF_NODE_OBJECT,
    juconf_junos_firewall_family_children,
    sizeof(juconf_junos_firewall_family_children) /
        sizeof(juconf_junos_firewall_family_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_firewall_children[] = {
    juconf_junos_firewall_family_desc
};

JUCONF_PUBLIC const juconf_node_desc juconf_junos_firewall_desc = {
    JUCONF_ABI_VERSION,
    "firewall",
    JUCONF_NODE_OBJECT,
    juconf_junos_firewall_children,
    sizeof(juconf_junos_firewall_children) /
        sizeof(juconf_junos_firewall_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};
#endif

#endif
