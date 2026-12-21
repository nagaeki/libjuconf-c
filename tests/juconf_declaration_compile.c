#include <juconf/juconf.h>

#if defined(JSON_C_VERSION)
#error "juconf/juconf.h must not expose json-c in declaration-only mode"
#endif

const juconf_schema_desc *
juconf_declaration_tree_schema(const juconf_tree *tree)
{
    return juconf_tree_schema(tree);
}
