#ifndef JUCONF_JUNOS_FIREWALL_TERMS_H
#define JUCONF_JUNOS_FIREWALL_TERMS_H

#include <juconf/junos/firewall/actions.h>
#include <juconf/junos/firewall/match.h>

#if defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

static const juconf_node_desc juconf_junos_firewall_term_name_desc = {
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

static const juconf_node_desc juconf_junos_firewall_term_children[] = {
    juconf_junos_firewall_term_name_desc,
    juconf_junos_firewall_term_from_desc,
    juconf_junos_firewall_term_then_desc
};

static const juconf_node_desc juconf_junos_firewall_term_item_desc = {
    JUCONF_ABI_VERSION,
    "term",
    JUCONF_NODE_OBJECT,
    juconf_junos_firewall_term_children,
    sizeof(juconf_junos_firewall_term_children) /
        sizeof(juconf_junos_firewall_term_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc juconf_junos_firewall_term_list_desc = {
    JUCONF_ABI_VERSION,
    "term",
    JUCONF_NODE_LIST,
    NULL,
    0,
    NULL,
    &juconf_junos_firewall_term_item_desc,
    "name",
    0,
    NULL
};
#endif

#endif
