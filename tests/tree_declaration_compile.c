#include <juconf/tree.h>

#if defined(JSON_C_VERSION)
#error "juconf/tree.h must not expose json-c in declaration-only mode"
#endif

juconf_node_kind
juconf_declaration_tree_kind(
    const juconf_tree *tree,
    const juconf_path *path)
{
    return juconf_tree_kind_at(tree, path, NULL);
}
