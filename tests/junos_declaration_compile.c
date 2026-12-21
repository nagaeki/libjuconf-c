#include <juconf/junos.h>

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
