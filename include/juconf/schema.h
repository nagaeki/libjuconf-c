#ifndef JUCONF_SCHEMA_H
#define JUCONF_SCHEMA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <juconf/result.h>

typedef enum juconf_node_kind {
    JUCONF_NODE_OBJECT = 1,
    JUCONF_NODE_MAP = 2,
    JUCONF_NODE_LIST = 3,
    JUCONF_NODE_LEAF = 4,
    JUCONF_NODE_FRAGMENT = 5
} juconf_node_kind;

typedef enum juconf_leaf_type {
    JUCONF_LEAF_STRING = 1,
    JUCONF_LEAF_INT64 = 2,
    JUCONF_LEAF_UINT64 = 3,
    JUCONF_LEAF_DOUBLE = 4,
    JUCONF_LEAF_BOOL = 5,
    JUCONF_LEAF_ENUM = 6
} juconf_leaf_type;

typedef struct juconf_node_desc juconf_node_desc;
typedef struct juconf_node_validation_desc juconf_node_validation_desc;
typedef struct juconf_validation_section_desc
    juconf_validation_section_desc;

struct juconf_node_desc {
    uint32_t abi_version;
    const char *name;
    juconf_node_kind kind;
    const juconf_node_desc *children;
    size_t child_count;
    const juconf_node_desc *dynamic_child;
    const juconf_node_desc *list_item;
    const char *identity_leaf;
    juconf_leaf_type leaf_type;
    const juconf_node_validation_desc *validation;
};

/*
 * A children fragment includes another static node array in an object's
 * source child list. It is descriptor-only and never becomes a tree node.
 * Fragments are expanded in declaration order.
 */
#define JUCONF_CHILDREN_FRAGMENT(children_, child_count_)                  \
    {                                                                     \
        .abi_version = JUCONF_ABI_VERSION,                                \
        .kind = JUCONF_NODE_FRAGMENT,                                     \
        .children = (children_),                                          \
        .child_count = (child_count_)                                     \
    }

typedef struct juconf_schema_desc juconf_schema_desc;

struct juconf_schema_desc {
    uint32_t abi_version;
    const char *identifier;
    uint64_t configuration_schema_version;
    const juconf_node_desc *root;
    /*
     * Named validation sections are evaluated in this declaration order,
     * after the implicit root section. Each node validation declaration's
     * section must have the ABI version and name of one of these descriptors,
     * or be NULL for the root section.
     */
    const juconf_validation_section_desc *validation_sections;
    size_t validation_section_count;
};

JUCONF_PUBLIC juconf_result *
juconf_schema_validate(const juconf_schema_desc *schema);

/*
 * Resolve a literal path segment sequence through a Configuration Schema
 * without constructing a Configuration Tree. Object segments select declared
 * children, map segments select the declared dynamic child, and list segments
 * select the declared list item. Fragments are expanded during lookup.
 *
 * Returns the declared storage type when the path resolves to a leaf. Returns
 * zero and reports INVALID_PATH when it does not, or INVALID_ARGUMENT for a
 * null schema, null segment array with a nonzero count, or null segment.
 * Schema validation failures are reported with their status.
 */
JUCONF_PUBLIC juconf_leaf_type
juconf_schema_leaf_type_at(
    const juconf_schema_desc *schema,
    const char *const *segments,
    size_t segment_count,
    juconf_result **result);

#if defined(JUCONF_RESULT_IMPLEMENTATION) || \
    defined(JUCONF_SCHEMA_IMPLEMENTATION) || \
    defined(JUCONF_TREE_IMPLEMENTATION) || \
    defined(JUCONF_VALIDATE_IMPLEMENTATION) || \
    defined(JUCONF_EDIT_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

JUCONF_INTERNAL bool
juconf_schema_internal_expanded_child_count(
    const juconf_node_desc *node,
    size_t *count);

JUCONF_INTERNAL const juconf_node_desc *
juconf_schema_internal_child_at(
    const juconf_node_desc *node,
    size_t index);

JUCONF_INTERNAL const juconf_node_desc *
juconf_schema_internal_child_named(
    const juconf_node_desc *node,
    const char *name);

JUCONF_INTERNAL size_t
juconf_schema_internal_child_position(
    const juconf_node_desc *node,
    const juconf_node_desc *target);

#endif

#if defined(JUCONF_SCHEMA_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)
#include <stdlib.h>
#include <string.h>

static bool
juconf_schema_name_valid(const char *name)
{
    return name != NULL && name[0] != '\0' &&
           strchr(name, '/') == NULL &&
           juconf_result_internal_utf8_valid(name, strlen(name));
}

bool
juconf_schema_internal_expanded_child_count(
    const juconf_node_desc *node,
    size_t *count)
{
    for (size_t i = 0; i < node->child_count; ++i) {
        const juconf_node_desc *child = &node->children[i];

        if (child->kind == JUCONF_NODE_FRAGMENT) {
            if (!juconf_schema_internal_expanded_child_count(
                    child, count)) {
                return false;
            }
            continue;
        }
        if (*count == (size_t)-1) {
            return false;
        }
        ++*count;
    }
    return true;
}

const juconf_node_desc *
juconf_schema_internal_child_at(
    const juconf_node_desc *node,
    size_t index)
{
    for (size_t i = 0; i < node->child_count; ++i) {
        const juconf_node_desc *child = &node->children[i];

        if (child->kind == JUCONF_NODE_FRAGMENT) {
            size_t fragment_count = 0;

            (void)juconf_schema_internal_expanded_child_count(
                child, &fragment_count);
            if (index < fragment_count) {
                return juconf_schema_internal_child_at(child, index);
            }
            index -= fragment_count;
            continue;
        }
        if (index == 0) {
            return child;
        }
        --index;
    }
    return NULL;
}

static bool
juconf_schema_child_position_in(
    const juconf_node_desc *node,
    const juconf_node_desc *target,
    size_t *position)
{
    for (size_t i = 0; i < node->child_count; ++i) {
        const juconf_node_desc *child = &node->children[i];

        if (child->kind == JUCONF_NODE_FRAGMENT) {
            if (juconf_schema_child_position_in(
                    child, target, position)) {
                return true;
            }
            continue;
        }
        if (child == target) {
            return true;
        }
        ++*position;
    }
    return false;
}

size_t
juconf_schema_internal_child_position(
    const juconf_node_desc *node,
    const juconf_node_desc *target)
{
    size_t position = 0;

    (void)juconf_schema_child_position_in(
        node, target, &position);
    return position;
}

const juconf_node_desc *
juconf_schema_internal_child_named(
    const juconf_node_desc *node,
    const char *name)
{
    for (size_t i = 0; i < node->child_count; ++i) {
        const juconf_node_desc *child = &node->children[i];

        if (child->kind == JUCONF_NODE_FRAGMENT) {
            const juconf_node_desc *found =
                juconf_schema_internal_child_named(child, name);

            if (found != NULL) {
                return found;
            }
            continue;
        }
        if (strcmp(child->name, name) == 0) {
            return child;
        }
    }
    return NULL;
}

static juconf_result *
juconf_schema_validate_node(
    const juconf_node_desc *node,
    bool root,
    bool allow_fragment,
    const juconf_node_desc *const *ancestors,
    size_t ancestor_count)
{
    if (node == NULL) {
        return juconf_result_new(
            JUCONF_STATUS_INVALID_ARGUMENT,
            "schema node is null",
            NULL);
    }
    for (size_t i = 0; i < ancestor_count; ++i) {
        if (ancestors[i] == node) {
            return juconf_result_new(
                JUCONF_STATUS_INVALID_SCHEMA,
                "schema node graph is cyclic",
                NULL);
        }
    }
    if (node->abi_version != JUCONF_ABI_VERSION) {
        return juconf_result_new(
            JUCONF_STATUS_INVALID_ARGUMENT,
            "schema node ABI version is unsupported",
            NULL);
    }
    if (node->kind == JUCONF_NODE_FRAGMENT) {
        const juconf_node_desc **next_ancestors;
        juconf_result *result;

        if (root || !allow_fragment) {
            return juconf_result_new(
                JUCONF_STATUS_INVALID_SCHEMA,
                "node fragment is only valid in an object child list",
                NULL);
        }
        if (node->name != NULL || node->dynamic_child != NULL ||
            node->list_item != NULL || node->identity_leaf != NULL ||
            node->leaf_type != 0 || node->validation != NULL) {
            return juconf_result_new(
                JUCONF_STATUS_INVALID_SCHEMA,
                "fragment schema contains fields for another node form",
                NULL);
        }
        if ((node->child_count == 0) != (node->children == NULL)) {
            return juconf_result_new(
                JUCONF_STATUS_INVALID_SCHEMA,
                "fragment schema child fields are inconsistent",
                NULL);
        }
        if (node->child_count == 0) {
            return juconf_result_new(
                JUCONF_STATUS_OK, "schema node is valid", NULL);
        }
        if (ancestor_count >=
            (size_t)-1 / sizeof(*next_ancestors)) {
            return juconf_result_new(
                JUCONF_STATUS_INTERNAL_ERROR, "out of memory", NULL);
        }
        next_ancestors = malloc(
            (ancestor_count + 1) * sizeof(*next_ancestors));
        if (next_ancestors == NULL) {
            return juconf_result_new(
                JUCONF_STATUS_INTERNAL_ERROR, "out of memory", NULL);
        }
        for (size_t i = 0; i < ancestor_count; ++i) {
            next_ancestors[i] = ancestors[i];
        }
        next_ancestors[ancestor_count] = node;
        for (size_t i = 0; i < node->child_count; ++i) {
            result = juconf_schema_validate_node(
                &node->children[i],
                false,
                true,
                next_ancestors,
                ancestor_count + 1);
            if (juconf_result_status(result) != JUCONF_STATUS_OK) {
                free(next_ancestors);
                return result;
            }
            juconf_result_destroy(result);
        }
        free(next_ancestors);
        return juconf_result_new(
            JUCONF_STATUS_OK, "schema node is valid", NULL);
    }
    if (!juconf_schema_name_valid(node->name)) {
        return juconf_result_new(
            JUCONF_STATUS_INVALID_SCHEMA,
            "schema node name is invalid",
            NULL);
    }
    if (root && node->kind != JUCONF_NODE_OBJECT) {
        return juconf_result_new(
            JUCONF_STATUS_INVALID_SCHEMA,
            "schema root must be an object",
            NULL);
    }

    if (node->kind == JUCONF_NODE_OBJECT) {
        const juconf_node_desc **next_ancestors;
        juconf_result *result;

        if (node->dynamic_child != NULL || node->list_item != NULL ||
            node->identity_leaf != NULL || node->leaf_type != 0) {
            return juconf_result_new(
                JUCONF_STATUS_INVALID_SCHEMA,
                "object schema contains fields for another node form",
                NULL);
        }
        if ((node->child_count == 0) != (node->children == NULL)) {
            return juconf_result_new(
                JUCONF_STATUS_INVALID_SCHEMA,
                "object schema child fields are inconsistent",
                NULL);
        }
        if (node->child_count == 0) {
            return juconf_result_new(
                JUCONF_STATUS_OK, "schema node is valid", NULL);
        }
        if (ancestor_count >=
            (size_t)-1 / sizeof(*next_ancestors)) {
            return juconf_result_new(
                JUCONF_STATUS_INTERNAL_ERROR, "out of memory", NULL);
        }
        next_ancestors = malloc(
            (ancestor_count + 1) * sizeof(*next_ancestors));
        if (next_ancestors == NULL) {
            return juconf_result_new(
                JUCONF_STATUS_INTERNAL_ERROR, "out of memory", NULL);
        }
        for (size_t i = 0; i < ancestor_count; ++i) {
            next_ancestors[i] = ancestors[i];
        }
        next_ancestors[ancestor_count] = node;
        for (size_t i = 0; i < node->child_count; ++i) {
            result = juconf_schema_validate_node(
                &node->children[i],
                false,
                true,
                next_ancestors,
                ancestor_count + 1);
            if (juconf_result_status(result) != JUCONF_STATUS_OK) {
                free(next_ancestors);
                return result;
            }
            juconf_result_destroy(result);
        }
        {
            size_t expanded_count = 0;

            if (!juconf_schema_internal_expanded_child_count(
                    node, &expanded_count)) {
                free(next_ancestors);
                return juconf_result_new(
                    JUCONF_STATUS_INVALID_SCHEMA,
                    "object schema has too many children",
                    NULL);
            }
            for (size_t i = 0; i < expanded_count; ++i) {
                const juconf_node_desc *left =
                    juconf_schema_internal_child_at(node, i);

                for (size_t j = i + 1; j < expanded_count; ++j) {
                    const juconf_node_desc *right =
                        juconf_schema_internal_child_at(node, j);

                    if (left == NULL || right == NULL) {
                        free(next_ancestors);
                        return juconf_result_new(
                            JUCONF_STATUS_INTERNAL_ERROR,
                            "schema child expansion failed",
                            NULL);
                    }
                    if (strcmp(left->name, right->name) == 0) {
                        free(next_ancestors);
                        return juconf_result_new(
                            JUCONF_STATUS_INVALID_SCHEMA,
                            "object schema child names are not unique",
                            NULL);
                    }
                }
            }
        }
        free(next_ancestors);
        return juconf_result_new(
            JUCONF_STATUS_OK, "schema node is valid", NULL);
    }

    if (node->kind == JUCONF_NODE_MAP) {
        const juconf_node_desc **next_ancestors;
        juconf_result *result;

        if (node->dynamic_child == NULL || node->children != NULL ||
            node->child_count != 0 || node->list_item != NULL ||
            node->identity_leaf != NULL || node->leaf_type != 0) {
            return juconf_result_new(
                JUCONF_STATUS_INVALID_SCHEMA,
                "map schema shape is invalid",
                NULL);
        }
        if (ancestor_count >=
            (size_t)-1 / sizeof(*next_ancestors)) {
            return juconf_result_new(
                JUCONF_STATUS_INTERNAL_ERROR, "out of memory", NULL);
        }
        next_ancestors = malloc(
            (ancestor_count + 1) * sizeof(*next_ancestors));
        if (next_ancestors == NULL) {
            return juconf_result_new(
                JUCONF_STATUS_INTERNAL_ERROR, "out of memory", NULL);
        }
        for (size_t i = 0; i < ancestor_count; ++i) {
            next_ancestors[i] = ancestors[i];
        }
        next_ancestors[ancestor_count] = node;
        result = juconf_schema_validate_node(
            node->dynamic_child,
            false,
            false,
            next_ancestors,
            ancestor_count + 1);
        free(next_ancestors);
        return result;
    }

    if (node->kind == JUCONF_NODE_LIST) {
        const juconf_node_desc **next_ancestors;
        const juconf_node_desc *identity;
        juconf_result *result;

        if (node->list_item == NULL || node->children != NULL ||
            node->child_count != 0 || node->dynamic_child != NULL ||
            node->leaf_type != 0 ||
            !juconf_schema_name_valid(node->identity_leaf)) {
            return juconf_result_new(
                JUCONF_STATUS_INVALID_SCHEMA,
                "list schema shape is invalid",
                NULL);
        }
        if (ancestor_count >=
            (size_t)-1 / sizeof(*next_ancestors)) {
            return juconf_result_new(
                JUCONF_STATUS_INTERNAL_ERROR, "out of memory", NULL);
        }
        next_ancestors = malloc(
            (ancestor_count + 1) * sizeof(*next_ancestors));
        if (next_ancestors == NULL) {
            return juconf_result_new(
                JUCONF_STATUS_INTERNAL_ERROR, "out of memory", NULL);
        }
        for (size_t i = 0; i < ancestor_count; ++i) {
            next_ancestors[i] = ancestors[i];
        }
        next_ancestors[ancestor_count] = node;
        result = juconf_schema_validate_node(
            node->list_item,
            false,
            false,
            next_ancestors,
            ancestor_count + 1);
        free(next_ancestors);
        if (juconf_result_status(result) != JUCONF_STATUS_OK) {
            return result;
        }
        juconf_result_destroy(result);
        if (node->list_item->kind != JUCONF_NODE_OBJECT) {
            return juconf_result_new(
                JUCONF_STATUS_INVALID_SCHEMA,
                "list item schema must be an object",
                NULL);
        }
        identity = juconf_schema_internal_child_named(
            node->list_item, node->identity_leaf);
        if (identity == NULL || identity->kind != JUCONF_NODE_LEAF ||
            (identity->leaf_type != JUCONF_LEAF_STRING &&
             identity->leaf_type != JUCONF_LEAF_ENUM)) {
            return juconf_result_new(
                JUCONF_STATUS_INVALID_SCHEMA,
                "list identity leaf is invalid",
                NULL);
        }
        return juconf_result_new(
            JUCONF_STATUS_OK, "schema node is valid", NULL);
    }

    if (node->kind == JUCONF_NODE_LEAF) {
        if (node->children != NULL || node->child_count != 0 ||
            node->dynamic_child != NULL || node->list_item != NULL ||
            node->identity_leaf != NULL) {
            return juconf_result_new(
                JUCONF_STATUS_INVALID_SCHEMA,
                "leaf schema contains fields for another node form",
                NULL);
        }
        if (node->leaf_type < JUCONF_LEAF_STRING ||
            node->leaf_type > JUCONF_LEAF_ENUM) {
            return juconf_result_new(
                JUCONF_STATUS_INVALID_SCHEMA,
                "leaf storage type is invalid or unsupported",
                NULL);
        }
        return juconf_result_new(
            JUCONF_STATUS_OK, "schema node is valid", NULL);
    }

    return juconf_result_new(
        JUCONF_STATUS_INVALID_SCHEMA,
        "node kind is invalid or unsupported",
        NULL);
}

juconf_result *
juconf_schema_validate(const juconf_schema_desc *schema)
{
    if (schema == NULL) {
        return juconf_result_new(
            JUCONF_STATUS_INVALID_ARGUMENT, "schema is null", NULL);
    }
    if (schema->abi_version != JUCONF_ABI_VERSION) {
        return juconf_result_new(
            JUCONF_STATUS_INVALID_ARGUMENT,
            "schema ABI version is unsupported",
            NULL);
    }
    if (schema->identifier == NULL || schema->identifier[0] == '\0') {
        return juconf_result_new(
            JUCONF_STATUS_INVALID_SCHEMA,
            "schema identifier is invalid",
            NULL);
    }
    if (schema->root == NULL) {
        return juconf_result_new(
            JUCONF_STATUS_INVALID_ARGUMENT, "schema root is null", NULL);
    }
    return juconf_schema_validate_node(
        schema->root, true, false, NULL, 0);
}

juconf_leaf_type
juconf_schema_leaf_type_at(
    const juconf_schema_desc *schema,
    const char *const *segments,
    size_t segment_count,
    juconf_result **result)
{
    const juconf_node_desc *node;
    juconf_result *validation;
    size_t i;

    if (result != NULL) {
        *result = NULL;
    }
    if ((segment_count != 0 && segments == NULL) ||
        schema == NULL) {
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INVALID_ARGUMENT,
                "schema and segments are required",
                NULL);
        }
        return 0;
    }
    for (i = 0; i < segment_count; ++i) {
        if (segments[i] == NULL) {
            if (result != NULL) {
                *result = juconf_result_new(
                    JUCONF_STATUS_INVALID_ARGUMENT,
                    "schema path segment is null",
                    NULL);
            }
            return 0;
        }
    }

    validation = juconf_schema_validate(schema);
    if (validation == NULL) {
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INTERNAL_ERROR,
                "out of memory",
                NULL);
        }
        return 0;
    }
    if (juconf_result_status(validation) != JUCONF_STATUS_OK) {
        if (result != NULL) {
            *result = validation;
        } else {
            juconf_result_destroy(validation);
        }
        return 0;
    }
    juconf_result_destroy(validation);

    node = schema->root;
    for (i = 0; i < segment_count; ++i) {
        const char *segment = segments[i];

        if (segment[0] == '\0') {
            if (result != NULL) {
                *result = juconf_result_new(
                    JUCONF_STATUS_INVALID_PATH,
                    "schema path contains an empty segment",
                    NULL);
            }
            return 0;
        }
        if (node->kind == JUCONF_NODE_OBJECT) {
            node = juconf_schema_internal_child_named(node, segment);
        } else if (node->kind == JUCONF_NODE_MAP) {
            node = node->dynamic_child;
        } else if (node->kind == JUCONF_NODE_LIST) {
            node = node->list_item;
        } else {
            node = NULL;
        }
        if (node == NULL) {
            if (result != NULL) {
                *result = juconf_result_new(
                    JUCONF_STATUS_INVALID_PATH,
                    "path does not resolve to a schema leaf",
                    NULL);
            }
            return 0;
        }
    }
    if (node->kind != JUCONF_NODE_LEAF) {
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INVALID_PATH,
                "path does not name a schema leaf",
                NULL);
        }
        return 0;
    }
    return node->leaf_type;
}
#endif

#endif
