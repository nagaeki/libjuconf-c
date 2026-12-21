/* Compile the Junos layer against the read-only validation core. */
#define JUCONF_JUNOS_IMPLEMENTATION
#include <juconf/junos.h>

const juconf_schema_desc *
juconf_declaration_junos_schema(void)
{
    return &juconf_junos_schema;
}
