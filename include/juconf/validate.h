#ifndef JUCONF_VALIDATE_H
#define JUCONF_VALIDATE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <juconf/tree.h>

/*
 * Built-in constraints are checked in declaration order. String lengths are
 * measured in UTF-8 bytes. A constraint is valid only on the matching node
 * form:
 *
 * - enum values on an enum leaf;
 * - string length limits on a string or enum leaf;
 * - numeric limits on the matching numeric leaf type;
 * - item or entry limits on a list or map.
 */
typedef enum juconf_constraint_kind {
    JUCONF_CONSTRAINT_ENUM_VALUES = 1,
    JUCONF_CONSTRAINT_STRING_MIN_LENGTH = 2,
    JUCONF_CONSTRAINT_STRING_MAX_LENGTH = 3,
    JUCONF_CONSTRAINT_INT64_MIN = 4,
    JUCONF_CONSTRAINT_INT64_MAX = 5,
    JUCONF_CONSTRAINT_UINT64_MIN = 6,
    JUCONF_CONSTRAINT_UINT64_MAX = 7,
    JUCONF_CONSTRAINT_DOUBLE_MIN = 8,
    JUCONF_CONSTRAINT_DOUBLE_MAX = 9,
    JUCONF_CONSTRAINT_LIST_MIN_ITEMS = 10,
    JUCONF_CONSTRAINT_LIST_MAX_ITEMS = 11,
    JUCONF_CONSTRAINT_MAP_MIN_ENTRIES = 12,
    JUCONF_CONSTRAINT_MAP_MAX_ENTRIES = 13
} juconf_constraint_kind;

typedef struct juconf_constraint_desc {
    uint32_t abi_version;
    juconf_constraint_kind kind;
    union {
        struct {
            const char *const *values;
            size_t count;
        } enum_values;
        size_t length;
        size_t count;
        int64_t int64_value;
        uint64_t uint64_value;
        double double_value;
    } value;
} juconf_constraint_desc;

/*
 * A validator callback is pure and synchronous. It receives the whole
 * read-only tree and the path of the present node being validated. Returning
 * NULL accepts the node. A non-NULL result rejects the node and may use
 * juconf_validation_failure() to name a more specific descendant path.
 */
typedef juconf_result *(*juconf_validator_callback)(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context);

typedef struct juconf_validator_desc {
    uint32_t abi_version;
    juconf_validator_callback callback;
    const void *context;
} juconf_validator_desc;

/*
 * A validator fragment is a reusable static validator array. Including a
 * fragment in another validator array preserves the fragment's validators
 * and their order. Omitting the include is an explicit replacement of the
 * base validator list.
 */
typedef struct juconf_validator_fragment_desc {
    uint32_t abi_version;
    const juconf_validator_desc *validators;
    size_t validator_count;
} juconf_validator_fragment_desc;

#define JUCONF_VALIDATORS_FRAGMENT(validators_, count_)                    \
    {                                                                     \
        .abi_version = JUCONF_ABI_VERSION,                                \
        .validators = (validators_),                                      \
        .validator_count = (count_)                                       \
    }

#define JUCONF_VALIDATORS_INCLUDE(fragment_)                               \
    {                                                                     \
        .abi_version = JUCONF_ABI_VERSION,                                \
        .callback = juconf_validator_include,                             \
        .context = &(fragment_)                                           \
    }

/*
 * A validation section is a named configuration scope whose completeness and
 * value rules can be validated without invoking rules from other sections.
 * The schema lists named descriptors in evaluation order. A node validation
 * with section == NULL belongs to the implicit root section, which whole-tree
 * validation evaluates first.
 */
struct juconf_validation_section_desc {
    uint32_t abi_version;
    const char *name;
};

#define JUCONF_VALIDATION_SECTION(name_)                                   \
    {                                                                      \
        .abi_version = JUCONF_ABI_VERSION,                                 \
        .name = (name_)                                                    \
    }

struct juconf_node_validation_desc {
    uint32_t abi_version;
    bool required;
    const juconf_constraint_desc *constraints;
    size_t constraint_count;
    const juconf_validator_desc *validators;
    size_t validator_count;
    const juconf_validation_section_desc *section;
};

/*
 * Completeness checks required descendants only. Whole-tree validation runs
 * each section in declared order: the implicit root section first, then named
 * schema sections. Within a section, completeness runs first, then semantic
 * rules visit present descendants before their parent. At each node, built-in
 * constraints run in declaration order, followed by callbacks in declaration
 * order. Both operations compute validity on every call and never cache it in
 * the tree.
 */
JUCONF_PUBLIC juconf_result *
juconf_tree_validate_completeness(const juconf_tree *tree);

JUCONF_PUBLIC juconf_result *
juconf_tree_validate(const juconf_tree *tree);

/*
 * These entries validate only the named section declared by the tree's
 * schema. Completeness and value rules from other sections are not invoked,
 * but section callbacks still receive the whole read-only tree.
 */
JUCONF_PUBLIC juconf_result *
juconf_tree_validate_completeness_section(
    const juconf_tree *tree,
    const char *section);

JUCONF_PUBLIC juconf_result *
juconf_tree_validate_section(
    const juconf_tree *tree,
    const char *section);

/*
 * Strictly decodes one configuration JSON value, validates the whole resulting
 * tree, and returns that owned tree on success. On success, *result is set to
 * NULL when result is non-NULL. Decoding failures retain their specific
 * statuses. Validation failures return no tree and retain the validator's
 * status, message, and path.
 */
JUCONF_PUBLIC juconf_tree *
juconf_tree_validate_json(
    const juconf_schema_desc *schema,
    const char *bytes,
    size_t length,
    juconf_result **result);

JUCONF_PUBLIC juconf_result *
juconf_validation_failure(
    const char *message,
    const juconf_path *path);

/*
 * This callback is used by JUCONF_VALIDATORS_INCLUDE() to run a reusable
 * validator fragment. Callers do not need to invoke it directly.
 */
JUCONF_PUBLIC juconf_result *
juconf_validator_include(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context);

#if defined(JUCONF_VALIDATE_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)
#include <float.h>
#include <stdlib.h>
#include <string.h>

static juconf_result *
juconf_validate_failure(
    juconf_status status,
    const char *message,
    const juconf_path *path)
{
    return juconf_result_internal_new(
        status,
        message,
        path == NULL ? NULL : juconf_path_text(path));
}

static juconf_path *
juconf_validate_child_path(
    const juconf_path *parent,
    const char *name)
{
    size_t count = juconf_path_segment_count(parent);
    const char **segments;
    juconf_path *path;

    if (count == (size_t)-1) {
        return NULL;
    }
    segments = malloc((count + 1) * sizeof(*segments));
    if (segments == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < count; ++i) {
        segments[i] = juconf_path_segment(parent, i);
    }
    segments[count] = name;
    path = juconf_path_from_segments(segments, count + 1, NULL);
    free(segments);
    return path;
}

static bool
juconf_validate_constraint_matches_node(
    const juconf_node_desc *node,
    juconf_constraint_kind kind)
{
    switch (kind) {
    case JUCONF_CONSTRAINT_ENUM_VALUES:
        return node->kind == JUCONF_NODE_LEAF &&
               node->leaf_type == JUCONF_LEAF_ENUM;
    case JUCONF_CONSTRAINT_STRING_MIN_LENGTH:
    case JUCONF_CONSTRAINT_STRING_MAX_LENGTH:
        return node->kind == JUCONF_NODE_LEAF &&
               (node->leaf_type == JUCONF_LEAF_STRING ||
                node->leaf_type == JUCONF_LEAF_ENUM);
    case JUCONF_CONSTRAINT_INT64_MIN:
    case JUCONF_CONSTRAINT_INT64_MAX:
        return node->kind == JUCONF_NODE_LEAF &&
               node->leaf_type == JUCONF_LEAF_INT64;
    case JUCONF_CONSTRAINT_UINT64_MIN:
    case JUCONF_CONSTRAINT_UINT64_MAX:
        return node->kind == JUCONF_NODE_LEAF &&
               node->leaf_type == JUCONF_LEAF_UINT64;
    case JUCONF_CONSTRAINT_DOUBLE_MIN:
    case JUCONF_CONSTRAINT_DOUBLE_MAX:
        return node->kind == JUCONF_NODE_LEAF &&
               node->leaf_type == JUCONF_LEAF_DOUBLE;
    case JUCONF_CONSTRAINT_LIST_MIN_ITEMS:
    case JUCONF_CONSTRAINT_LIST_MAX_ITEMS:
        return node->kind == JUCONF_NODE_LIST;
    case JUCONF_CONSTRAINT_MAP_MIN_ENTRIES:
    case JUCONF_CONSTRAINT_MAP_MAX_ENTRIES:
        return node->kind == JUCONF_NODE_MAP;
    }
    return false;
}

static juconf_result *
juconf_validate_validator_declarations(
    const juconf_validator_desc *validators,
    size_t validator_count,
    const juconf_validator_fragment_desc *const *ancestors,
    size_t ancestor_count)
{
    for (size_t i = 0; i < validator_count; ++i) {
        const juconf_validator_desc *validator = &validators[i];

        if (validator->abi_version != JUCONF_ABI_VERSION) {
            return juconf_validate_failure(
                JUCONF_STATUS_INVALID_SCHEMA,
                "validator descriptor ABI version is unsupported",
                NULL);
        }
        if (validator->callback == NULL) {
            return juconf_validate_failure(
                JUCONF_STATUS_INVALID_SCHEMA,
                "validator callback is missing",
                NULL);
        }
        if (validator->callback == juconf_validator_include) {
            const juconf_validator_fragment_desc *fragment =
                (const juconf_validator_fragment_desc *)
                    validator->context;
            const juconf_validator_fragment_desc **next_ancestors;
            juconf_result *failure;

            if (fragment == NULL) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INVALID_SCHEMA,
                    "validator fragment is missing",
                    NULL);
            }
            for (size_t j = 0; j < ancestor_count; ++j) {
                if (ancestors[j] == fragment) {
                    return juconf_validate_failure(
                        JUCONF_STATUS_INVALID_SCHEMA,
                        "validator fragment graph is cyclic",
                        NULL);
                }
            }
            if (fragment->abi_version != JUCONF_ABI_VERSION) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INVALID_SCHEMA,
                    "validator fragment ABI version is unsupported",
                    NULL);
            }
            if ((fragment->validator_count == 0) !=
                (fragment->validators == NULL)) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INVALID_SCHEMA,
                    "validator fragment fields are inconsistent",
                    NULL);
            }
            if (fragment->validator_count == 0) {
                continue;
            }
            if (ancestor_count >=
                (size_t)-1 / sizeof(*next_ancestors)) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "out of memory",
                    NULL);
            }
            next_ancestors = malloc(
                (ancestor_count + 1) * sizeof(*next_ancestors));
            if (next_ancestors == NULL) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "out of memory",
                    NULL);
            }
            for (size_t j = 0; j < ancestor_count; ++j) {
                next_ancestors[j] = ancestors[j];
            }
            next_ancestors[ancestor_count] = fragment;
            failure = juconf_validate_validator_declarations(
                fragment->validators,
                fragment->validator_count,
                next_ancestors,
                ancestor_count + 1);
            free(next_ancestors);
            if (failure != NULL) {
                return failure;
            }
        }
    }
    return NULL;
}

static juconf_result *
juconf_validate_section_declarations(
    const juconf_schema_desc *schema)
{
    if ((schema->validation_section_count == 0) !=
        (schema->validation_sections == NULL)) {
        return juconf_validate_failure(
            JUCONF_STATUS_INVALID_SCHEMA,
            "validation section fields are inconsistent",
            NULL);
    }
    for (size_t i = 0; i < schema->validation_section_count; ++i) {
        const juconf_validation_section_desc *section =
            &schema->validation_sections[i];

        if (section->abi_version != JUCONF_ABI_VERSION) {
            return juconf_validate_failure(
                JUCONF_STATUS_INVALID_SCHEMA,
                "validation section ABI version is unsupported",
                NULL);
        }
        if (section->name == NULL || section->name[0] == '\0' ||
            strchr(section->name, '/') != NULL ||
            !juconf_result_internal_utf8_valid(
                section->name, strlen(section->name))) {
            return juconf_validate_failure(
                JUCONF_STATUS_INVALID_SCHEMA,
                "validation section name is invalid",
                NULL);
        }
        for (size_t j = 0; j < i; ++j) {
            if (strcmp(
                    section->name,
                    schema->validation_sections[j].name) == 0) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INVALID_SCHEMA,
                    "validation section names are not unique",
                    NULL);
            }
        }
    }
    return NULL;
}

static bool
juconf_validate_section_is_declared(
    const juconf_schema_desc *schema,
    const juconf_validation_section_desc *section)
{
    if (section == NULL) {
        return true;
    }
    if (section->abi_version != JUCONF_ABI_VERSION ||
        section->name == NULL) {
        return false;
    }
    for (size_t i = 0; i < schema->validation_section_count; ++i) {
        if (strcmp(
                schema->validation_sections[i].name,
                section->name) == 0) {
            return true;
        }
    }
    return false;
}

static bool
juconf_validate_node_in_section(
    const juconf_node_desc *node,
    const juconf_validation_section_desc *section)
{
    const juconf_validation_section_desc *declared;

    if (node->validation == NULL) {
        return false;
    }
    declared = node->validation->section;
    if (section == NULL) {
        return declared == NULL;
    }
    return declared != NULL &&
           declared->name != NULL &&
           strcmp(declared->name, section->name) == 0;
}

static juconf_result *
juconf_validate_validation_declaration(
    const juconf_schema_desc *schema,
    const juconf_node_desc *node,
    const juconf_node_validation_desc *validation)
{
    bool string_has_min = false;
    bool string_has_max = false;
    bool int64_has_min = false;
    bool int64_has_max = false;
    bool uint64_has_min = false;
    bool uint64_has_max = false;
    bool double_has_min = false;
    bool double_has_max = false;
    bool list_has_min = false;
    bool list_has_max = false;
    bool map_has_min = false;
    bool map_has_max = false;
    size_t string_min = 0;
    size_t string_max = 0;
    int64_t int64_min = 0;
    int64_t int64_max = 0;
    uint64_t uint64_min = 0;
    uint64_t uint64_max = 0;
    double double_min = 0.0;
    double double_max = 0.0;
    size_t list_min = 0;
    size_t list_max = 0;
    size_t map_min = 0;
    size_t map_max = 0;

    if (validation->abi_version != JUCONF_ABI_VERSION) {
        return juconf_validate_failure(
            JUCONF_STATUS_INVALID_SCHEMA,
            "validation descriptor ABI version is unsupported",
            NULL);
    }
    if (!juconf_validate_section_is_declared(
            schema, validation->section)) {
        return juconf_validate_failure(
            JUCONF_STATUS_INVALID_SCHEMA,
            "validation section is not declared by the schema",
            NULL);
    }
    if ((validation->constraint_count == 0) !=
        (validation->constraints == NULL)) {
        return juconf_validate_failure(
            JUCONF_STATUS_INVALID_SCHEMA,
            "validation constraint fields are inconsistent",
            NULL);
    }
    if ((validation->validator_count == 0) !=
        (validation->validators == NULL)) {
        return juconf_validate_failure(
            JUCONF_STATUS_INVALID_SCHEMA,
            "validator callback fields are inconsistent",
            NULL);
    }

    for (size_t i = 0; i < validation->constraint_count; ++i) {
        const juconf_constraint_desc *constraint =
            &validation->constraints[i];

        if (constraint->abi_version != JUCONF_ABI_VERSION) {
            return juconf_validate_failure(
                JUCONF_STATUS_INVALID_SCHEMA,
                "constraint descriptor ABI version is unsupported",
                NULL);
        }
        if (!juconf_validate_constraint_matches_node(
                node, constraint->kind)) {
            return juconf_validate_failure(
                JUCONF_STATUS_INVALID_SCHEMA,
                "constraint does not match its schema node",
                NULL);
        }
        if (constraint->kind == JUCONF_CONSTRAINT_ENUM_VALUES) {
            const char *const *values =
                constraint->value.enum_values.values;
            size_t count = constraint->value.enum_values.count;

            if (values == NULL || count == 0) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INVALID_SCHEMA,
                    "enum constraint has no values",
                    NULL);
            }
            for (size_t j = 0; j < count; ++j) {
                if (values[j] == NULL ||
                    !juconf_result_internal_utf8_valid(
                        values[j], strlen(values[j]))) {
                    return juconf_validate_failure(
                        JUCONF_STATUS_INVALID_SCHEMA,
                        "enum constraint value is invalid",
                        NULL);
                }
                for (size_t k = 0; k < j; ++k) {
                    if (strcmp(values[j], values[k]) == 0) {
                        return juconf_validate_failure(
                            JUCONF_STATUS_INVALID_SCHEMA,
                            "enum constraint values are not unique",
                            NULL);
                    }
                }
            }
        }
        if (constraint->kind == JUCONF_CONSTRAINT_DOUBLE_MIN ||
            constraint->kind == JUCONF_CONSTRAINT_DOUBLE_MAX) {
            double bound = constraint->value.double_value;
            if (bound != bound ||
                bound > DBL_MAX || bound < -DBL_MAX) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INVALID_SCHEMA,
                    "numeric constraint bound is not finite",
                    NULL);
            }
        }
        switch (constraint->kind) {
        case JUCONF_CONSTRAINT_STRING_MIN_LENGTH:
            if (!string_has_min ||
                constraint->value.length > string_min) {
                string_min = constraint->value.length;
                string_has_min = true;
            }
            break;
        case JUCONF_CONSTRAINT_STRING_MAX_LENGTH:
            if (!string_has_max ||
                constraint->value.length < string_max) {
                string_max = constraint->value.length;
                string_has_max = true;
            }
            break;
        case JUCONF_CONSTRAINT_INT64_MIN:
            if (!int64_has_min ||
                constraint->value.int64_value > int64_min) {
                int64_min = constraint->value.int64_value;
                int64_has_min = true;
            }
            break;
        case JUCONF_CONSTRAINT_INT64_MAX:
            if (!int64_has_max ||
                constraint->value.int64_value < int64_max) {
                int64_max = constraint->value.int64_value;
                int64_has_max = true;
            }
            break;
        case JUCONF_CONSTRAINT_UINT64_MIN:
            if (!uint64_has_min ||
                constraint->value.uint64_value > uint64_min) {
                uint64_min = constraint->value.uint64_value;
                uint64_has_min = true;
            }
            break;
        case JUCONF_CONSTRAINT_UINT64_MAX:
            if (!uint64_has_max ||
                constraint->value.uint64_value < uint64_max) {
                uint64_max = constraint->value.uint64_value;
                uint64_has_max = true;
            }
            break;
        case JUCONF_CONSTRAINT_DOUBLE_MIN:
            if (!double_has_min ||
                constraint->value.double_value > double_min) {
                double_min = constraint->value.double_value;
                double_has_min = true;
            }
            break;
        case JUCONF_CONSTRAINT_DOUBLE_MAX:
            if (!double_has_max ||
                constraint->value.double_value < double_max) {
                double_max = constraint->value.double_value;
                double_has_max = true;
            }
            break;
        case JUCONF_CONSTRAINT_LIST_MIN_ITEMS:
            if (!list_has_min ||
                constraint->value.count > list_min) {
                list_min = constraint->value.count;
                list_has_min = true;
            }
            break;
        case JUCONF_CONSTRAINT_LIST_MAX_ITEMS:
            if (!list_has_max ||
                constraint->value.count < list_max) {
                list_max = constraint->value.count;
                list_has_max = true;
            }
            break;
        case JUCONF_CONSTRAINT_MAP_MIN_ENTRIES:
            if (!map_has_min ||
                constraint->value.count > map_min) {
                map_min = constraint->value.count;
                map_has_min = true;
            }
            break;
        case JUCONF_CONSTRAINT_MAP_MAX_ENTRIES:
            if (!map_has_max ||
                constraint->value.count < map_max) {
                map_max = constraint->value.count;
                map_has_max = true;
            }
            break;
        case JUCONF_CONSTRAINT_ENUM_VALUES:
            break;
        }
    }
    if ((string_has_min && string_has_max &&
         string_min > string_max) ||
        (int64_has_min && int64_has_max && int64_min > int64_max) ||
        (uint64_has_min && uint64_has_max &&
         uint64_min > uint64_max) ||
        (double_has_min && double_has_max &&
         double_min > double_max) ||
        (list_has_min && list_has_max && list_min > list_max) ||
        (map_has_min && map_has_max && map_min > map_max)) {
        return juconf_validate_failure(
            JUCONF_STATUS_INVALID_SCHEMA,
            "validation constraints declare an empty range",
            NULL);
    }
    return juconf_validate_validator_declarations(
        validation->validators,
        validation->validator_count,
        NULL,
        0);
}

static juconf_result *
juconf_validate_node_declarations(
    const juconf_schema_desc *schema,
    const juconf_node_desc *node)
{
    juconf_result *failure;

    if (node->validation != NULL) {
        failure = juconf_validate_validation_declaration(
            schema, node, node->validation);
        if (failure != NULL) {
            return failure;
        }
    }
    if (node->kind == JUCONF_NODE_OBJECT) {
        size_t child_count = 0;

        (void)juconf_schema_internal_expanded_child_count(
            node, &child_count);
        for (size_t i = 0; i < child_count; ++i) {
            const juconf_node_desc *child =
                juconf_schema_internal_child_at(node, i);

            failure = juconf_validate_node_declarations(
                schema, child);
            if (failure != NULL) {
                return failure;
            }
        }
    } else if (node->kind == JUCONF_NODE_FRAGMENT) {
        for (size_t i = 0; i < node->child_count; ++i) {
            failure = juconf_validate_node_declarations(
                schema, &node->children[i]);
            if (failure != NULL) {
                return failure;
            }
        }
    } else if (node->kind == JUCONF_NODE_MAP) {
        return juconf_validate_node_declarations(
            schema, node->dynamic_child);
    } else if (node->kind == JUCONF_NODE_LIST) {
        return juconf_validate_node_declarations(
            schema, node->list_item);
    }
    return NULL;
}

static juconf_result *
juconf_validate_completeness_node(
    const juconf_tree *tree,
    const juconf_path *path,
    const juconf_node_desc *node,
    const juconf_validation_section_desc *section)
{
    if (node->kind == JUCONF_NODE_LEAF) {
        return NULL;
    }
    if (node->kind == JUCONF_NODE_OBJECT) {
        size_t child_count = 0;

        (void)juconf_schema_internal_expanded_child_count(
            node, &child_count);
        for (size_t i = 0; i < child_count; ++i) {
            const juconf_node_desc *child =
                juconf_schema_internal_child_at(node, i);
            juconf_path *child_path =
                juconf_validate_child_path(path, child->name);
            juconf_result *failure = NULL;

            if (child_path == NULL) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "out of memory",
                    path);
            }
            if (!juconf_tree_contains(tree, child_path)) {
                if (juconf_validate_node_in_section(
                        child, section) &&
                    child->validation->required) {
                    failure = juconf_validate_failure(
                        JUCONF_STATUS_MISSING_REQUIRED,
                        "required configuration node is missing",
                        child_path);
                }
            } else {
                failure = juconf_validate_completeness_node(
                    tree, child_path, child, section);
            }
            juconf_path_destroy(child_path);
            if (failure != NULL) {
                return failure;
            }
        }
        return NULL;
    }
    {
        const juconf_node_desc *child_schema =
            node->kind == JUCONF_NODE_MAP
                ? node->dynamic_child
                : node->list_item;
        size_t child_count =
            juconf_tree_child_count(tree, path, NULL);

        for (size_t i = 0; i < child_count; ++i) {
            const char *name =
                juconf_tree_child_name_at(tree, path, i);
            juconf_path *child_path =
                name == NULL
                    ? NULL
                    : juconf_validate_child_path(path, name);
            juconf_result *failure;

            if (child_path == NULL) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "out of memory",
                    path);
            }
            failure = juconf_validate_completeness_node(
                tree, child_path, child_schema, section);
            juconf_path_destroy(child_path);
            if (failure != NULL) {
                return failure;
            }
        }
    }
    return NULL;
}

static juconf_result *
juconf_validate_constraints(
    const juconf_tree *tree,
    const juconf_path *path,
    const juconf_node_desc *node)
{
    const juconf_node_validation_desc *validation = node->validation;
    const juconf_value *value = NULL;

    if (validation == NULL) {
        return NULL;
    }
    if (node->kind == JUCONF_NODE_LEAF) {
        value = juconf_tree_get(tree, path, NULL);
    }
    for (size_t i = 0; i < validation->constraint_count; ++i) {
        const juconf_constraint_desc *constraint =
            &validation->constraints[i];
        const char *message = NULL;
        bool valid = true;

        switch (constraint->kind) {
        case JUCONF_CONSTRAINT_ENUM_VALUES: {
            const char *actual;
            size_t actual_length = 0;
            bool found = false;

            if (value == NULL) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "enum constraint does not match its tree node",
                    path);
            }
            actual = juconf_value_as_string(value, &actual_length);
            for (size_t j = 0;
                 j < constraint->value.enum_values.count;
                 ++j) {
                const char *allowed =
                    constraint->value.enum_values.values[j];
                if (allowed != NULL &&
                    strlen(allowed) == actual_length &&
                    memcmp(allowed, actual, actual_length) == 0) {
                    found = true;
                    break;
                }
            }
            valid = found;
            message =
                "value is not one of the allowed enum values";
            break;
        }
        case JUCONF_CONSTRAINT_STRING_MIN_LENGTH: {
            size_t actual_length = 0;

            if (value == NULL) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "string constraint does not match its tree node",
                    path);
            }
            (void)juconf_value_as_string(value, &actual_length);
            valid = actual_length >= constraint->value.length;
            message = "string length is below the minimum";
            break;
        }
        case JUCONF_CONSTRAINT_STRING_MAX_LENGTH: {
            size_t actual_length = 0;

            if (value == NULL) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "string constraint does not match its tree node",
                    path);
            }
            (void)juconf_value_as_string(value, &actual_length);
            valid = actual_length <= constraint->value.length;
            message = "string length is above the maximum";
            break;
        }
        case JUCONF_CONSTRAINT_INT64_MIN: {
            if (value == NULL) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "integer constraint does not match its tree node",
                    path);
            }
            valid = juconf_value_as_int64(value) >=
                    constraint->value.int64_value;
            message = "integer value is below the minimum";
            break;
        }
        case JUCONF_CONSTRAINT_INT64_MAX: {
            if (value == NULL) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "integer constraint does not match its tree node",
                    path);
            }
            valid = juconf_value_as_int64(value) <=
                    constraint->value.int64_value;
            message = "integer value is above the maximum";
            break;
        }
        case JUCONF_CONSTRAINT_UINT64_MIN: {
            if (value == NULL) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "unsigned integer constraint does not match its tree node",
                    path);
            }
            valid = juconf_value_as_uint64(value) >=
                    constraint->value.uint64_value;
            message = "unsigned integer value is below the minimum";
            break;
        }
        case JUCONF_CONSTRAINT_UINT64_MAX: {
            if (value == NULL) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "unsigned integer constraint does not match its tree node",
                    path);
            }
            valid = juconf_value_as_uint64(value) <=
                    constraint->value.uint64_value;
            message = "unsigned integer value is above the maximum";
            break;
        }
        case JUCONF_CONSTRAINT_DOUBLE_MIN: {
            if (value == NULL) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "double constraint does not match its tree node",
                    path);
            }
            valid = juconf_value_as_double(value) >=
                    constraint->value.double_value;
            message = "number is below the minimum";
            break;
        }
        case JUCONF_CONSTRAINT_DOUBLE_MAX: {
            if (value == NULL) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "double constraint does not match its tree node",
                    path);
            }
            valid = juconf_value_as_double(value) <=
                    constraint->value.double_value;
            message = "number is above the maximum";
            break;
        }
        case JUCONF_CONSTRAINT_LIST_MIN_ITEMS:
        case JUCONF_CONSTRAINT_MAP_MIN_ENTRIES:
            valid = juconf_tree_child_count(tree, path, NULL) >=
                    constraint->value.count;
            message =
                constraint->kind == JUCONF_CONSTRAINT_LIST_MIN_ITEMS
                    ? "list has fewer items than the minimum"
                    : "map has fewer entries than the minimum";
            break;
        case JUCONF_CONSTRAINT_LIST_MAX_ITEMS:
        case JUCONF_CONSTRAINT_MAP_MAX_ENTRIES:
            valid = juconf_tree_child_count(tree, path, NULL) <=
                    constraint->value.count;
            message =
                constraint->kind == JUCONF_CONSTRAINT_LIST_MAX_ITEMS
                    ? "list has more items than the maximum"
                    : "map has more entries than the maximum";
            break;
        default:
            return juconf_validate_failure(
                JUCONF_STATUS_INVALID_SCHEMA,
                "validation constraint kind is unsupported",
                path);
        }
        if (!valid) {
            return juconf_validate_failure(
                JUCONF_STATUS_VALIDATION_FAILED,
                message,
                path);
        }
    }
    return NULL;
}

static juconf_result *
juconf_validate_callback_list(
    const juconf_tree *tree,
    const juconf_path *path,
    const juconf_validator_desc *validators,
    size_t validator_count)
{
    for (size_t i = 0; i < validator_count; ++i) {
        const juconf_validator_desc *validator = &validators[i];
        juconf_result *callback_result;
        juconf_status callback_status;
        const char *message;
        const char *callback_path;
        juconf_result *failure;

        if (validator->callback == NULL) {
            return juconf_validate_failure(
                JUCONF_STATUS_INVALID_SCHEMA,
                "validator callback is missing",
                path);
        }
        callback_result = validator->callback(
            tree, path, validator->context);
        if (callback_result == NULL) {
            continue;
        }
        callback_path = juconf_result_path(callback_result);
        message = juconf_result_message(callback_result);
        callback_status = juconf_result_status(callback_result);
        if (callback_status == JUCONF_STATUS_INTERNAL_ERROR) {
            return callback_result;
        }
        if (callback_status ==
                JUCONF_STATUS_VALIDATION_FAILED &&
            callback_path != NULL && callback_path[0] != '\0' &&
            message != NULL && message[0] != '\0') {
            return callback_result;
        }
        failure = juconf_result_internal_new(
            JUCONF_STATUS_VALIDATION_FAILED,
            message == NULL || message[0] == '\0'
                ? "configuration validator rejected the configuration"
                : message,
            callback_path != NULL && callback_path[0] != '\0'
                ? callback_path
                : juconf_path_text(path));
        if (failure == NULL) {
            return callback_result;
        }
        juconf_result_destroy(callback_result);
        return failure;
    }
    return NULL;
}

juconf_result *
juconf_validator_include(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    const juconf_validator_fragment_desc *fragment = context;

    if (fragment == NULL ||
        fragment->abi_version != JUCONF_ABI_VERSION ||
        (fragment->validator_count == 0) !=
            (fragment->validators == NULL)) {
        return juconf_validate_failure(
            JUCONF_STATUS_INVALID_SCHEMA,
            "validator fragment is invalid",
            path);
    }
    return juconf_validate_callback_list(
        tree,
        path,
        fragment->validators,
        fragment->validator_count);
}

static juconf_result *
juconf_validate_callbacks(
    const juconf_tree *tree,
    const juconf_path *path,
    const juconf_node_desc *node)
{
    const juconf_node_validation_desc *validation = node->validation;

    if (validation == NULL) {
        return NULL;
    }
    return juconf_validate_callback_list(
        tree,
        path,
        validation->validators,
        validation->validator_count);
}

static juconf_result *
juconf_validate_semantics_node(
    const juconf_tree *tree,
    const juconf_path *path,
    const juconf_node_desc *node,
    const juconf_validation_section_desc *section)
{
    juconf_result *failure = NULL;

    if (node->kind == JUCONF_NODE_LEAF) {
        if (!juconf_validate_node_in_section(node, section)) {
            return NULL;
        }
        failure = juconf_validate_constraints(tree, path, node);
        if (failure != NULL) {
            return failure;
        }
        return juconf_validate_callbacks(tree, path, node);
    }
    if (node->kind == JUCONF_NODE_OBJECT) {
        size_t child_count = 0;

        (void)juconf_schema_internal_expanded_child_count(
            node, &child_count);
        for (size_t i = 0; i < child_count; ++i) {
            const juconf_node_desc *child =
                juconf_schema_internal_child_at(node, i);
            juconf_path *child_path =
                juconf_validate_child_path(path, child->name);

            if (child_path == NULL) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "out of memory",
                    path);
            }
            if (juconf_tree_contains(tree, child_path)) {
                failure = juconf_validate_semantics_node(
                    tree, child_path, child, section);
            }
            juconf_path_destroy(child_path);
            if (failure != NULL) {
                return failure;
            }
        }
    } else {
        const juconf_node_desc *child_schema =
            node->kind == JUCONF_NODE_MAP
                ? node->dynamic_child
                : node->list_item;
        size_t child_count =
            juconf_tree_child_count(tree, path, NULL);

        for (size_t i = 0; i < child_count; ++i) {
            const char *name =
                juconf_tree_child_name_at(tree, path, i);
            juconf_path *child_path =
                name == NULL
                    ? NULL
                    : juconf_validate_child_path(path, name);

            if (child_path == NULL) {
                return juconf_validate_failure(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "out of memory",
                    path);
            }
            failure = juconf_validate_semantics_node(
                tree, child_path, child_schema, section);
            juconf_path_destroy(child_path);
            if (failure != NULL) {
                return failure;
            }
        }
    }
    if (!juconf_validate_node_in_section(node, section)) {
        return NULL;
    }
    failure = juconf_validate_constraints(tree, path, node);
    if (failure != NULL) {
        return failure;
    }
    return juconf_validate_callbacks(tree, path, node);
}

static juconf_result *
juconf_validate_in_section(
    const juconf_tree *tree,
    const juconf_path *root_path,
    const juconf_node_desc *root,
    const juconf_validation_section_desc *section,
    bool include_semantics)
{
    juconf_result *failure = juconf_validate_completeness_node(
        tree, root_path, root, section);

    if (failure == NULL && include_semantics) {
        failure = juconf_validate_semantics_node(
            tree, root_path, root, section);
    }
    return failure;
}

static juconf_result *
juconf_validate_run(
    const juconf_tree *tree,
    bool include_semantics,
    const char *section_name)
{
    const juconf_schema_desc *schema;
    const juconf_validation_section_desc *selected = NULL;
    juconf_result *result;
    juconf_path *root_path;
    juconf_result *failure;

    if (tree == NULL) {
        return juconf_validate_failure(
            JUCONF_STATUS_INVALID_ARGUMENT,
            "tree is required",
            NULL);
    }
    schema = juconf_tree_schema(tree);
    result = juconf_schema_validate(schema);
    if (result == NULL) {
        return juconf_validate_failure(
            JUCONF_STATUS_INTERNAL_ERROR,
            "out of memory",
            NULL);
    }
    if (juconf_result_status(result) != JUCONF_STATUS_OK) {
        return result;
    }
    juconf_result_destroy(result);
    failure = juconf_validate_section_declarations(schema);
    if (failure == NULL) {
        failure = juconf_validate_node_declarations(
            schema, schema->root);
    }
    if (failure != NULL) {
        return failure;
    }
    if (section_name != NULL) {
        if (section_name[0] == '\0') {
            return juconf_validate_failure(
                JUCONF_STATUS_INVALID_ARGUMENT,
                "validation section name is required",
                NULL);
        }
        for (size_t i = 0;
             i < schema->validation_section_count;
             ++i) {
            if (strcmp(
                    schema->validation_sections[i].name,
                    section_name) == 0) {
                selected = &schema->validation_sections[i];
                break;
            }
        }
        if (selected == NULL) {
            return juconf_validate_failure(
                JUCONF_STATUS_INVALID_ARGUMENT,
                "validation section is not declared by the schema",
                NULL);
        }
    }
    root_path = juconf_path_create("", 0, NULL);
    if (root_path == NULL) {
        return juconf_validate_failure(
            JUCONF_STATUS_INTERNAL_ERROR,
            "out of memory",
            NULL);
    }
    if (section_name != NULL) {
        failure = juconf_validate_in_section(
            tree,
            root_path,
            schema->root,
            selected,
            include_semantics);
    } else {
        failure = juconf_validate_in_section(
            tree,
            root_path,
            schema->root,
            NULL,
            include_semantics);
        for (size_t i = 0;
             failure == NULL &&
             i < schema->validation_section_count;
             ++i) {
            failure = juconf_validate_in_section(
                tree,
                root_path,
                schema->root,
                &schema->validation_sections[i],
                include_semantics);
        }
    }
    juconf_path_destroy(root_path);
    return failure;
}

juconf_result *
juconf_validation_failure(
    const char *message,
    const juconf_path *path)
{
    if (message == NULL || message[0] == '\0') {
        message = "configuration validation failed";
    }
    return juconf_result_internal_new(
        JUCONF_STATUS_VALIDATION_FAILED,
        message,
        path == NULL ? NULL : juconf_path_text(path));
}

juconf_result *
juconf_tree_validate_completeness(const juconf_tree *tree)
{
    juconf_result *failure = juconf_validate_run(tree, false, NULL);

    if (failure != NULL) {
        return failure;
    }
    return juconf_result_internal_new(
        JUCONF_STATUS_OK,
        "configuration is complete",
        NULL);
}

juconf_result *
juconf_tree_validate(const juconf_tree *tree)
{
    juconf_result *failure = juconf_validate_run(tree, true, NULL);

    if (failure != NULL) {
        return failure;
    }
    return juconf_result_internal_new(
        JUCONF_STATUS_OK,
        "configuration is valid",
        NULL);
}

juconf_result *
juconf_tree_validate_completeness_section(
    const juconf_tree *tree,
    const char *section)
{
    juconf_result *failure;

    if (tree == NULL) {
        return juconf_validate_failure(
            JUCONF_STATUS_INVALID_ARGUMENT,
            "tree is required",
            NULL);
    }
    if (section == NULL) {
        return juconf_validate_failure(
            JUCONF_STATUS_INVALID_ARGUMENT,
            "validation section is required",
            NULL);
    }
    failure = juconf_validate_run(tree, false, section);
    if (failure != NULL) {
        return failure;
    }
    return juconf_result_internal_new(
        JUCONF_STATUS_OK,
        "configuration section is complete",
        NULL);
}

juconf_result *
juconf_tree_validate_section(
    const juconf_tree *tree,
    const char *section)
{
    juconf_result *failure;

    if (tree == NULL) {
        return juconf_validate_failure(
            JUCONF_STATUS_INVALID_ARGUMENT,
            "tree is required",
            NULL);
    }
    if (section == NULL) {
        return juconf_validate_failure(
            JUCONF_STATUS_INVALID_ARGUMENT,
            "validation section is required",
            NULL);
    }
    failure = juconf_validate_run(tree, true, section);
    if (failure != NULL) {
        return failure;
    }
    return juconf_result_internal_new(
        JUCONF_STATUS_OK,
        "configuration section is valid",
        NULL);
}

juconf_tree *
juconf_tree_validate_json(
    const juconf_schema_desc *schema,
    const char *bytes,
    size_t length,
    juconf_result **result)
{
    juconf_result *declarations;
    juconf_tree *tree;
    juconf_result *validation;

    if (result != NULL) {
        *result = NULL;
    }
    declarations = juconf_schema_validate(schema);
    if (declarations == NULL) {
        return NULL;
    }
    if (juconf_result_status(declarations) != JUCONF_STATUS_OK) {
        if (result != NULL) {
            *result = declarations;
        } else {
            juconf_result_destroy(declarations);
        }
        return NULL;
    }
    juconf_result_destroy(declarations);
    declarations = juconf_validate_section_declarations(schema);
    if (declarations == NULL) {
        declarations = juconf_validate_node_declarations(
            schema, schema->root);
    }
    if (declarations != NULL) {
        if (result != NULL) {
            *result = declarations;
        } else {
            juconf_result_destroy(declarations);
        }
        return NULL;
    }

    tree = juconf_tree_from_json(schema, bytes, length, result);
    if (tree == NULL) {
        return NULL;
    }
    validation = juconf_tree_validate(tree);
    if (validation == NULL) {
        juconf_tree_destroy(tree);
        if (result != NULL) {
            *result = juconf_result_internal_new(
                JUCONF_STATUS_INTERNAL_ERROR,
                "out of memory",
                NULL);
        }
        return NULL;
    }
    if (juconf_result_status(validation) != JUCONF_STATUS_OK) {
        juconf_tree_destroy(tree);
        if (result != NULL) {
            *result = validation;
        } else {
            juconf_result_destroy(validation);
        }
        return NULL;
    }
    juconf_result_destroy(validation);
    return tree;
}
#endif

#endif
