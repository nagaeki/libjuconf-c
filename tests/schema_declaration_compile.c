#include <juconf/schema.h>

const char *
juconf_declaration_schema_name(const juconf_schema_desc *schema)
{
    return schema == NULL ? NULL : schema->identifier;
}
