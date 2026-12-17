#include <juconf/edit.h>

bool
juconf_declaration_edit_create(
    juconf_tree *tree,
    const juconf_path *path)
{
    return juconf_tree_create(tree, path, NULL);
}
