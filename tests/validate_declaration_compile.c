#include <juconf/validate.h>

#if defined(JSON_C_VERSION)
#error "juconf/validate.h must not expose json-c in declaration-only mode"
#endif

juconf_result *
juconf_declaration_tree_validate(const juconf_tree *tree)
{
    return juconf_tree_validate(tree);
}
