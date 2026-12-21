#ifndef JUCONF_JUNOS_H
#define JUCONF_JUNOS_H

/*
 * The published Original Junos subset has this hierarchy:
 *
 *   /system/host-name
 *   /interfaces/interface[]/unit[]/family/inet/filter/{input,output}
 *   /firewall/family/inet/filter[]/term[]/from
 *   /firewall/family/inet/filter[]/term[]/then
 *
 * The items in brackets are Named Ordered Lists identified by "name".
 * A term's "from" may contain source-address, destination-address, protocol,
 * source-port, and destination-port leaves. Addresses are IPv4 addresses or
 * IPv4 prefix lengths from /0 through /32. Ports are decimal ports from 1
 * through 65535 or ascending low-high ranges. A port match requires tcp or udp
 * as the protocol.
 *
 * The "then" object is optional, matching Original Junos behavior. Its
 * presence-only accept, discard, and reject statements use JSON true, and at
 * most one terminating action may be present in a term.
 *
 * Validation sections are "interfaces" and "firewall" in that order. The
 * interfaces section may read firewall filters to check attachment
 * references without invoking firewall validation rules.
 *
 * This schema contains no Linux-specific options. A Consumer can add one
 * under /system by composing the exported fragments:
 *
 *   static const juconf_node_desc system_children[] = {
 *       JUCONF_JUNOS_SYSTEM_CHILDREN_FRAGMENT,
 *       extension_child
 *   };
 *   static const juconf_node_desc system =
 *       JUCONF_JUNOS_SYSTEM_WITH_CHILDREN(
 *           system_children,
 *           sizeof(system_children) / sizeof(system_children[0]));
 *   static const juconf_node_desc root_children[] = {
 *       system,
 *       JUCONF_JUNOS_INTERFACES_FRAGMENT,
 *       JUCONF_JUNOS_FIREWALL_FRAGMENT
 *   };
 *
 * The derived schema reuses juconf_junos_validation_sections so the shared
 * Original Junos rules retain their names and declaration order.
 *
 * Headers below juconf/junos/ organize the implementation by domain. They are
 * included here in dependency order and are not supported standalone modules.
 */
#include <juconf/junos/validators.h>
#include <juconf/junos/system.h>
#include <juconf/junos/interfaces.h>
#include <juconf/junos/firewall.h>
#include <juconf/junos/root.h>

#endif
