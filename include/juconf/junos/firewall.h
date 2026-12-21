#ifndef JUCONF_JUNOS_FIREWALL_H
#define JUCONF_JUNOS_FIREWALL_H

#include <juconf/junos/validators.h>

JUCONF_PUBLIC extern const juconf_node_desc
    juconf_junos_firewall_desc;

#include <juconf/junos/firewall/actions.h>
#include <juconf/junos/firewall/match.h>
#include <juconf/junos/firewall/terms.h>
#include <juconf/junos/firewall/filters.h>

#define JUCONF_JUNOS_FIREWALL_FRAGMENT                                    \
    JUCONF_CHILDREN_FRAGMENT(&juconf_junos_firewall_desc, 1u)

#endif
