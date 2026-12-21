#include <juconf/edit.h>

#if defined(JSON_C_VERSION)
#error "juconf/edit.h must not expose json-c in declaration-only mode"
#endif

bool
juconf_declaration_edit_create(
    juconf_tree *tree,
    const juconf_path *path)
{
    return juconf_tree_create(tree, path, NULL);
}
