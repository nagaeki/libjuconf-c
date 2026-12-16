#include <juconf/tree.h>

juconf_node_kind
juconf_declaration_tree_kind(
    const juconf_tree *tree,
    const juconf_path *path)
{
    return juconf_tree_kind_at(tree, path, NULL);
}
