/* Compile the extended Junos layer against the Original Junos declarations. */
#define JUCONF_JUNOS_EXTENDED_IMPLEMENTATION
#include <juconf/junos-extended.h>

const juconf_schema_desc *
juconf_declaration_junos_extended_schema(void)
{
    return &juconf_junos_extended_schema;
}
