#include <juconf/validate.h>

juconf_result *
juconf_declaration_tree_validate(const juconf_tree *tree)
{
    return juconf_tree_validate(tree);
}
