#include <juconf/schema.h>

#if defined(JSON_C_VERSION)
#error "juconf/schema.h must not expose json-c in declaration-only mode"
#endif

const char *
juconf_declaration_schema_name(const juconf_schema_desc *schema)
{
    return schema == NULL ? NULL : schema->identifier;
}
