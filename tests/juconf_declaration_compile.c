#include <juconf/juconf.h>

const juconf_schema_desc *
juconf_declaration_tree_schema(const juconf_tree *tree)
{
    return juconf_tree_schema(tree);
}
