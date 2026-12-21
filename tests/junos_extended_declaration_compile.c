#include <juconf/junos-extended.h>

#if defined(JSON_C_VERSION)
#error "juconf/junos-extended.h must not expose json-c in declaration-only mode"
#endif

const juconf_schema_desc *
juconf_declaration_junos_extended_schema(void)
{
    return &juconf_junos_extended_schema;
}
