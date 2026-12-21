#ifndef JUCONF_JUNOS_EXTENDED_H
#define JUCONF_JUNOS_EXTENDED_H

/*
 * An optional Configuration Schema derived from Original Junos for
 * Linux-facing Consumers. It reuses the Original Junos structure and
 * validation sections, adding Linux-specific Consumer Extensions:
 *
 *   /system/firewall-backend
 *   /interfaces/interface[]/bind-mac-address
 *
 * The Original Junos schema remains separate and does not recognize these
 * fields. Headers below juconf/junos-extended/ organize this layer and are
 * included here; only this header is a supported public include.
 */
#include <juconf/junos.h>
#include <juconf/junos-extended/root.h>

#endif
