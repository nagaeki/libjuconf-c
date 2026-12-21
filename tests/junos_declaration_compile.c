#include <juconf/junos.h>

#if defined(JSON_C_VERSION)
#error "juconf/junos.h must not expose json-c in declaration-only mode"
#endif

const juconf_schema_desc *
juconf_declaration_junos_schema(void)
{
    return &juconf_junos_schema;
}

const juconf_validator_desc *
juconf_declaration_junos_cidr_validator(void)
{
    return &juconf_junos_ipv4_cidr_validator;
}
