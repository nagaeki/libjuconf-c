#ifndef JUCONF_EDIT_H
#define JUCONF_EDIT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <juconf/tree.h>

/*
 * Edit operations enforce structural invariants only. They do not require
 * absent required nodes or enforce enum membership, value limits, or
 * callbacks. Failed operations leave the tree unchanged.
 */
JUCONF_PUBLIC juconf_tree *
juconf_tree_copy(
    const juconf_tree *tree,
    juconf_result **result);

JUCONF_PUBLIC bool
juconf_tree_create(
    juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result);

JUCONF_PUBLIC bool
juconf_tree_set_string(
    juconf_tree *tree,
    const juconf_path *path,
    const char *value,
    size_t length,
    juconf_result **result);

JUCONF_PUBLIC bool
juconf_tree_set_int64(
    juconf_tree *tree,
    const juconf_path *path,
    int64_t value,
    juconf_result **result);

JUCONF_PUBLIC bool
juconf_tree_set_uint64(
    juconf_tree *tree,
    const juconf_path *path,
    uint64_t value,
    juconf_result **result);

JUCONF_PUBLIC bool
juconf_tree_set_double(
    juconf_tree *tree,
    const juconf_path *path,
    double value,
    juconf_result **result);

JUCONF_PUBLIC bool
juconf_tree_set_bool(
    juconf_tree *tree,
    const juconf_path *path,
    bool value,
    juconf_result **result);

JUCONF_PUBLIC bool
juconf_tree_list_append(
    juconf_tree *tree,
    const juconf_path *list_path,
    const char *identity,
    size_t identity_length,
    juconf_result **result);

JUCONF_PUBLIC bool
juconf_tree_list_update(
    juconf_tree *tree,
    const juconf_path *list_path,
    const char *identity,
    size_t identity_length,
    const char *new_identity,
    size_t new_identity_length,
    juconf_result **result);

JUCONF_PUBLIC bool
juconf_tree_delete(
    juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result);

/*
 * Canonical JSON is compact, uses schema order for objects, bytewise order for
 * map keys, and stored order for named lists. It can serialize structurally
 * valid trees that have not passed configuration validation.
 */
JUCONF_PUBLIC char *
juconf_tree_to_json(
    const juconf_tree *tree,
    size_t *length,
    juconf_result **result);

JUCONF_PUBLIC void
juconf_tree_json_destroy(char *json);

#if defined(JUCONF_EDIT_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)
#include <float.h>
#include <json-c/json.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef union juconf_edit_scalar_value {
    const char *text;
    int64_t int64_value;
    uint64_t uint64_value;
    double double_value;
    bool bool_value;
} juconf_edit_scalar_value;

static bool
juconf_edit_error(
    juconf_result **result,
    juconf_status status,
    const char *message,
    const juconf_path *path)
{
    if (result != NULL) {
        *result = juconf_result_internal_new(
            status,
            message,
            path == NULL ? NULL : juconf_path_text(path));
    }
    return false;
}

static juconf_tree *
juconf_edit_working_copy(
    const juconf_tree *tree,
    juconf_result **result)
{
    juconf_tree *working = juconf_tree_internal_copy(tree);

    if (working == NULL) {
        (void)juconf_edit_error(
            result,
            JUCONF_STATUS_INTERNAL_ERROR,
            "out of memory",
            NULL);
    }
    return working;
}

static bool
juconf_edit_leaf_type_matches(
    const juconf_node_desc *schema,
    juconf_leaf_type actual)
{
    if (schema->kind != JUCONF_NODE_LEAF) {
        return false;
    }
    if (actual == JUCONF_LEAF_STRING) {
        return schema->leaf_type == JUCONF_LEAF_STRING ||
               schema->leaf_type == JUCONF_LEAF_ENUM;
    }
    return schema->leaf_type == actual;
}

static juconf_path *
juconf_edit_list_item_path(
    const juconf_path *list_path,
    const char *identity,
    size_t identity_length)
{
    size_t segment_count = juconf_path_segment_count(list_path);
    const char **segments = NULL;
    char *identity_text;
    juconf_path *item_path;

    if (segment_count == (size_t)-1) {
        return NULL;
    }
    segments =
        malloc((segment_count + 1) * sizeof(*segments));
    identity_text = malloc(identity_length + 1);
    if (segments == NULL || identity_text == NULL) {
        free(segments);
        free(identity_text);
        return NULL;
    }
    for (size_t i = 0; i < segment_count; ++i) {
        segments[i] = juconf_path_segment(list_path, i);
    }
    if (identity_length != 0) {
        memcpy(identity_text, identity, identity_length);
    }
    identity_text[identity_length] = '\0';
    segments[segment_count] = identity_text;
    item_path = juconf_path_from_segments(
        segments, segment_count + 1, NULL);
    free(identity_text);
    free(segments);
    return item_path;
}

static bool
juconf_edit_fail_at_item(
    juconf_result **result,
    juconf_status status,
    const char *message,
    const juconf_path *list_path,
    const char *identity,
    size_t identity_length)
{
    juconf_path *item_path = juconf_edit_list_item_path(
        list_path, identity, identity_length);
    bool failed;

    if (item_path == NULL) {
        return juconf_edit_error(
            result,
            JUCONF_STATUS_INTERNAL_ERROR,
            "out of memory",
            list_path);
    }
    failed =
        juconf_edit_error(result, status, message, item_path);
    juconf_path_destroy(item_path);
    return failed;
}

static bool
juconf_edit_identity_valid(
    const char *identity,
    size_t identity_length,
    const juconf_path *list_path,
    juconf_result **result)
{
    if (identity_length == 0 ||
        memchr(identity, '\0', identity_length) != NULL ||
        !juconf_tree_internal_utf8_valid(
            identity, identity_length)) {
        return juconf_edit_error(
            result,
            JUCONF_STATUS_INVALID_VALUE,
            "named-list identity is invalid",
            list_path);
    }
    return true;
}

static bool
juconf_edit_set_scalar(
    juconf_tree *tree,
    const juconf_path *path,
    juconf_leaf_type type,
    juconf_edit_scalar_value value,
    size_t text_length,
    juconf_result **result)
{
    juconf_tree *working;
    juconf_tree_node *node;

    if (result != NULL) {
        *result = NULL;
    }
    if (tree == NULL || path == NULL ||
        (type == JUCONF_LEAF_STRING && value.text == NULL)) {
        return juconf_edit_error(
            result,
            JUCONF_STATUS_INVALID_ARGUMENT,
            "tree, path, and value are required",
            path);
    }
    if (type == JUCONF_LEAF_STRING &&
        !juconf_tree_internal_utf8_valid(
            value.text, text_length)) {
        return juconf_edit_error(
            result,
            JUCONF_STATUS_INVALID_VALUE,
            "string value is not valid UTF-8",
            path);
    }
    if (type == JUCONF_LEAF_DOUBLE &&
        !isfinite(value.double_value)) {
        return juconf_edit_error(
            result,
            JUCONF_STATUS_INVALID_VALUE,
            "double value is not finite",
            path);
    }
    working = juconf_edit_working_copy(tree, result);
    if (working == NULL) {
        return false;
    }
    node = juconf_tree_internal_resolve_or_create(
        working, path, result);
    if (node == NULL) {
        juconf_tree_destroy(working);
        return false;
    }
    if (!juconf_edit_leaf_type_matches(
            juconf_tree_internal_node_schema(node), type)) {
        juconf_tree_destroy(working);
        return juconf_edit_error(
            result,
            JUCONF_STATUS_INVALID_VALUE,
            "value does not match the leaf storage type",
            path);
    }
    if (type == JUCONF_LEAF_STRING &&
        !juconf_tree_internal_identity_accepts_text(
            node, value.text, text_length)) {
        juconf_tree_destroy(working);
        return juconf_edit_error(
            result,
            JUCONF_STATUS_INVALID_VALUE,
            "named-list identity cannot be changed directly",
            path);
    }
    switch (type) {
    case JUCONF_LEAF_STRING:
        if (!juconf_tree_internal_set_string(
                node, value.text, text_length)) {
            juconf_tree_destroy(working);
            return juconf_edit_error(
                result,
                JUCONF_STATUS_INTERNAL_ERROR,
                "out of memory",
                path);
        }
        break;
    case JUCONF_LEAF_INT64:
        if (!juconf_tree_internal_set_int64(
                node, value.int64_value)) {
            juconf_tree_destroy(working);
            return juconf_edit_error(
                result,
                JUCONF_STATUS_INTERNAL_ERROR,
                "out of memory",
                path);
        }
        break;
    case JUCONF_LEAF_UINT64:
        if (!juconf_tree_internal_set_uint64(
                node, value.uint64_value)) {
            juconf_tree_destroy(working);
            return juconf_edit_error(
                result,
                JUCONF_STATUS_INTERNAL_ERROR,
                "out of memory",
                path);
        }
        break;
    case JUCONF_LEAF_DOUBLE:
        if (!juconf_tree_internal_set_double(
                node, value.double_value)) {
            juconf_tree_destroy(working);
            return juconf_edit_error(
                result,
                JUCONF_STATUS_INTERNAL_ERROR,
                "out of memory",
                path);
        }
        break;
    case JUCONF_LEAF_BOOL:
        if (!juconf_tree_internal_set_bool(
                node, value.bool_value)) {
            juconf_tree_destroy(working);
            return juconf_edit_error(
                result,
                JUCONF_STATUS_INTERNAL_ERROR,
                "out of memory",
                path);
        }
        break;
    default:
        juconf_tree_destroy(working);
        return juconf_edit_error(
            result,
            JUCONF_STATUS_INVALID_VALUE,
            "leaf storage type is unsupported",
            path);
    }
    juconf_tree_internal_commit(tree, working);
    return true;
}

bool
juconf_tree_create(
    juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result)
{
    juconf_tree *working;
    juconf_tree_node *node;

    if (result != NULL) {
        *result = NULL;
    }
    if (tree == NULL || path == NULL) {
        return juconf_edit_error(
            result,
            JUCONF_STATUS_INVALID_ARGUMENT,
            "tree and path are required",
            path);
    }
    working = juconf_edit_working_copy(tree, result);
    if (working == NULL) {
        return false;
    }
    node = juconf_tree_internal_resolve_or_create(
        working, path, result);
    if (node == NULL) {
        juconf_tree_destroy(working);
        return false;
    }
    if (juconf_tree_internal_node_schema(node)->kind ==
        JUCONF_NODE_LEAF) {
        juconf_tree_destroy(working);
        return juconf_edit_error(
            result,
            JUCONF_STATUS_INVALID_VALUE,
            "path does not name a configuration container",
            path);
    }
    juconf_tree_internal_commit(tree, working);
    return true;
}

juconf_tree *
juconf_tree_copy(
    const juconf_tree *tree,
    juconf_result **result)
{
    juconf_tree *copy;

    if (result != NULL) {
        *result = NULL;
    }
    if (tree == NULL) {
        if (result != NULL) {
            *result = juconf_result_internal_new(
                JUCONF_STATUS_INVALID_ARGUMENT,
                "tree is required",
                NULL);
        }
        return NULL;
    }
    copy = juconf_tree_internal_copy(tree);
    if (copy == NULL && result != NULL) {
        *result = juconf_result_internal_new(
            JUCONF_STATUS_INTERNAL_ERROR,
            "out of memory",
            NULL);
    }
    return copy;
}

bool
juconf_tree_set_string(
    juconf_tree *tree,
    const juconf_path *path,
    const char *value,
    size_t length,
    juconf_result **result)
{
    juconf_edit_scalar_value scalar;

    scalar.text = value;
    return juconf_edit_set_scalar(
        tree, path, JUCONF_LEAF_STRING, scalar, length, result);
}

bool
juconf_tree_set_int64(
    juconf_tree *tree,
    const juconf_path *path,
    int64_t value,
    juconf_result **result)
{
    juconf_edit_scalar_value scalar;

    scalar.int64_value = value;
    return juconf_edit_set_scalar(
        tree, path, JUCONF_LEAF_INT64, scalar, 0, result);
}

bool
juconf_tree_set_uint64(
    juconf_tree *tree,
    const juconf_path *path,
    uint64_t value,
    juconf_result **result)
{
    juconf_edit_scalar_value scalar;

    scalar.uint64_value = value;
    return juconf_edit_set_scalar(
        tree, path, JUCONF_LEAF_UINT64, scalar, 0, result);
}

bool
juconf_tree_set_double(
    juconf_tree *tree,
    const juconf_path *path,
    double value,
    juconf_result **result)
{
    juconf_edit_scalar_value scalar;

    scalar.double_value = value;
    return juconf_edit_set_scalar(
        tree, path, JUCONF_LEAF_DOUBLE, scalar, 0, result);
}

bool
juconf_tree_set_bool(
    juconf_tree *tree,
    const juconf_path *path,
    bool value,
    juconf_result **result)
{
    juconf_edit_scalar_value scalar;

    scalar.bool_value = value;
    return juconf_edit_set_scalar(
        tree, path, JUCONF_LEAF_BOOL, scalar, 0, result);
}

bool
juconf_tree_list_append(
    juconf_tree *tree,
    const juconf_path *list_path,
    const char *identity,
    size_t identity_length,
    juconf_result **result)
{
    juconf_tree *working;
    juconf_tree_node *list_node;

    if (result != NULL) {
        *result = NULL;
    }
    if (tree == NULL || list_path == NULL || identity == NULL) {
        return juconf_edit_error(
            result,
            JUCONF_STATUS_INVALID_ARGUMENT,
            "tree, list path, and identity are required",
            list_path);
    }
    if (!juconf_edit_identity_valid(
            identity, identity_length, list_path, result)) {
        return false;
    }
    working = juconf_edit_working_copy(tree, result);
    if (working == NULL) {
        return false;
    }
    list_node = juconf_tree_internal_resolve_or_create(
        working, list_path, result);
    if (list_node == NULL) {
        juconf_tree_destroy(working);
        return false;
    }
    if (juconf_tree_internal_node_schema(list_node)->kind !=
        JUCONF_NODE_LIST) {
        juconf_tree_destroy(working);
        return juconf_edit_error(
            result,
            JUCONF_STATUS_INVALID_VALUE,
            "path does not name a named list",
            list_path);
    }
    if (juconf_tree_internal_find_list_item(
            list_node, identity, identity_length) != NULL) {
        juconf_tree_destroy(working);
        return juconf_edit_fail_at_item(
            result,
            JUCONF_STATUS_DUPLICATE_IDENTITY,
            "named-list identity already exists",
            list_path,
            identity,
            identity_length);
    }
    if (juconf_tree_internal_append_list_item(
            list_node, identity, identity_length, NULL) == NULL) {
        juconf_tree_destroy(working);
        return juconf_edit_fail_at_item(
            result,
            JUCONF_STATUS_INTERNAL_ERROR,
            "out of memory",
            list_path,
            identity,
            identity_length);
    }
    juconf_tree_internal_commit(tree, working);
    return true;
}

bool
juconf_tree_list_update(
    juconf_tree *tree,
    const juconf_path *list_path,
    const char *identity,
    size_t identity_length,
    const char *new_identity,
    size_t new_identity_length,
    juconf_result **result)
{
    juconf_tree *working;
    juconf_tree_node *list_node;
    juconf_tree_node *item;

    if (result != NULL) {
        *result = NULL;
    }
    if (tree == NULL || list_path == NULL ||
        identity == NULL || new_identity == NULL) {
        return juconf_edit_error(
            result,
            JUCONF_STATUS_INVALID_ARGUMENT,
            "tree, list path, and identities are required",
            list_path);
    }
    if (!juconf_edit_identity_valid(
            identity, identity_length, list_path, result) ||
        !juconf_edit_identity_valid(
            new_identity, new_identity_length, list_path, result)) {
        return false;
    }
    working = juconf_edit_working_copy(tree, result);
    if (working == NULL) {
        return false;
    }
    list_node = juconf_tree_internal_resolve_or_create(
        working, list_path, result);
    if (list_node == NULL) {
        juconf_tree_destroy(working);
        return false;
    }
    if (juconf_tree_internal_node_schema(list_node)->kind !=
        JUCONF_NODE_LIST) {
        juconf_tree_destroy(working);
        return juconf_edit_error(
            result,
            JUCONF_STATUS_INVALID_VALUE,
            "path does not name a named list",
            list_path);
    }
    item = juconf_tree_internal_find_list_item(
        list_node, identity, identity_length);
    if (item == NULL) {
        juconf_tree_destroy(working);
        return juconf_edit_fail_at_item(
            result,
            JUCONF_STATUS_INVALID_PATH,
            "named-list identity does not exist",
            list_path,
            identity,
            identity_length);
    }
    if (identity_length == new_identity_length &&
        memcmp(identity, new_identity, identity_length) == 0) {
        juconf_tree_internal_commit(tree, working);
        return true;
    }
    if (juconf_tree_internal_find_list_item(
            list_node,
            new_identity,
            new_identity_length) != NULL) {
        juconf_tree_destroy(working);
        return juconf_edit_fail_at_item(
            result,
            JUCONF_STATUS_DUPLICATE_IDENTITY,
            "named-list identity already exists",
            list_path,
            new_identity,
            new_identity_length);
    }
    if (!juconf_tree_internal_reidentify_list_item(
            item, new_identity, new_identity_length)) {
        juconf_tree_destroy(working);
        return juconf_edit_fail_at_item(
            result,
            JUCONF_STATUS_INTERNAL_ERROR,
            "out of memory",
            list_path,
            new_identity,
            new_identity_length);
    }
    juconf_tree_internal_commit(tree, working);
    return true;
}

bool
juconf_tree_delete(
    juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result)
{
    juconf_tree *working;

    if (result != NULL) {
        *result = NULL;
    }
    if (tree == NULL || path == NULL) {
        return juconf_edit_error(
            result,
            JUCONF_STATUS_INVALID_ARGUMENT,
            "tree and path are required",
            path);
    }
    working = juconf_edit_working_copy(tree, result);
    if (working == NULL) {
        return false;
    }
    if (!juconf_tree_internal_delete_node(
            working, path, result)) {
        juconf_tree_destroy(working);
        return false;
    }
    juconf_tree_internal_commit(tree, working);
    return true;
}

typedef struct juconf_edit_json_path {
    const char **segments;
    size_t count;
    size_t capacity;
} juconf_edit_json_path;

static bool
juconf_edit_json_path_push(
    juconf_edit_json_path *path,
    const char *segment)
{
    if (path->count == path->capacity) {
        size_t capacity =
            path->capacity == 0 ? 8 : path->capacity * 2;
        const char **segments;

        if (capacity < path->capacity ||
            capacity > (size_t)-1 / sizeof(*segments)) {
            return false;
        }
        segments =
            realloc(path->segments, capacity * sizeof(*segments));
        if (segments == NULL) {
            return false;
        }
        path->segments = segments;
        path->capacity = capacity;
    }
    path->segments[path->count++] = segment;
    return true;
}

static bool
juconf_edit_double_text(
    double value,
    char *text,
    size_t capacity)
{
    char raw[128];
    int written = snprintf(
        raw, sizeof(raw), "%.*g", DECIMAL_DIG, value);
    size_t position = 0;
    bool separator_written = false;

    if (written <= 0 || (size_t)written >= sizeof(raw)) {
        return false;
    }
    for (size_t i = 0; raw[i] != '\0'; ++i) {
        char character = raw[i];
        bool json_number_character =
            (character >= '0' && character <= '9') ||
            character == '+' || character == '-' ||
            character == 'e' || character == 'E' ||
            character == '.';

        if (position + 1 >= capacity) {
            return false;
        }
        if (json_number_character) {
            text[position++] = character;
            separator_written = false;
        } else if (!separator_written) {
            text[position++] = '.';
            separator_written = true;
        }
    }
    text[position] = '\0';
    return true;
}

static juconf_status
juconf_edit_value_to_json(
    const juconf_value *value,
    json_object **serialized)
{
    size_t length = 0;
    const char *text;

    *serialized = NULL;
    switch (juconf_value_type(value)) {
    case JUCONF_LEAF_STRING:
    case JUCONF_LEAF_ENUM:
        text = juconf_value_as_string(value, &length);
        if (text == NULL || length > (size_t)INT_MAX) {
            return JUCONF_STATUS_INVALID_VALUE;
        }
        *serialized =
            json_object_new_string_len(text, (int)length);
        return *serialized == NULL
                   ? JUCONF_STATUS_INTERNAL_ERROR
                   : JUCONF_STATUS_OK;
    case JUCONF_LEAF_INT64:
        *serialized = json_object_new_int64(
            juconf_value_as_int64(value));
        return *serialized == NULL
                   ? JUCONF_STATUS_INTERNAL_ERROR
                   : JUCONF_STATUS_OK;
    case JUCONF_LEAF_UINT64:
        *serialized = json_object_new_uint64(
            juconf_value_as_uint64(value));
        return *serialized == NULL
                   ? JUCONF_STATUS_INTERNAL_ERROR
                   : JUCONF_STATUS_OK;
    case JUCONF_LEAF_DOUBLE: {
        char text[160];
        double double_value = juconf_value_as_double(value);

        if (!isfinite(double_value)) {
            return JUCONF_STATUS_INVALID_VALUE;
        }
        if (!juconf_edit_double_text(
                double_value, text, sizeof(text))) {
            return JUCONF_STATUS_INTERNAL_ERROR;
        }
        *serialized =
            json_object_new_double_s(double_value, text);
        return *serialized == NULL
                   ? JUCONF_STATUS_INTERNAL_ERROR
                   : JUCONF_STATUS_OK;
    }
    case JUCONF_LEAF_BOOL:
        *serialized = json_object_new_boolean(
            juconf_value_as_bool(value));
        return *serialized == NULL
                   ? JUCONF_STATUS_INTERNAL_ERROR
                   : JUCONF_STATUS_OK;
    default:
        return JUCONF_STATUS_INVALID_VALUE;
    }
}

static json_object *
juconf_edit_node_to_json(
    const juconf_tree *tree,
    juconf_edit_json_path *builder,
    juconf_result **result)
{
    juconf_path *path = juconf_path_from_segments(
        builder->segments, builder->count, NULL);
    juconf_node_kind kind;
    json_object *serialized;

    if (path == NULL) {
        juconf_edit_error(
            result,
            JUCONF_STATUS_INTERNAL_ERROR,
            "out of memory",
            NULL);
        return NULL;
    }
    kind = juconf_tree_kind_at(tree, path, NULL);
    if (kind == JUCONF_NODE_LEAF) {
        const juconf_value *value =
            juconf_tree_get(tree, path, NULL);
        juconf_status serialization_status;

        juconf_path_destroy(path);
        serialization_status =
            juconf_edit_value_to_json(value, &serialized);
        if (serialization_status != JUCONF_STATUS_OK) {
            juconf_edit_error(
                result,
                serialization_status,
                serialization_status == JUCONF_STATUS_INTERNAL_ERROR
                    ? "out of memory"
                    : "configuration value cannot be serialized",
                NULL);
        }
        return serialized;
    }
    if (kind != JUCONF_NODE_OBJECT &&
        kind != JUCONF_NODE_MAP &&
        kind != JUCONF_NODE_LIST) {
        juconf_path_destroy(path);
        juconf_edit_error(
            result,
            JUCONF_STATUS_INTERNAL_ERROR,
            "configuration tree is structurally invalid",
            NULL);
        return NULL;
    }
    serialized = kind == JUCONF_NODE_LIST
                     ? json_object_new_array()
                     : json_object_new_object();
    if (serialized == NULL) {
        juconf_path_destroy(path);
        juconf_edit_error(
            result,
            JUCONF_STATUS_INTERNAL_ERROR,
            "out of memory",
            NULL);
        return NULL;
    }
    {
        size_t child_count =
            juconf_tree_child_count(tree, path, NULL);

        for (size_t i = 0; i < child_count; ++i) {
            const char *child_name =
                juconf_tree_child_name_at(tree, path, i);
            json_object *child;

            if (child_name == NULL ||
                !juconf_edit_json_path_push(builder, child_name)) {
                json_object_put(serialized);
                juconf_path_destroy(path);
                juconf_edit_error(
                    result,
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "out of memory",
                    NULL);
                return NULL;
            }
            child = juconf_edit_node_to_json(
                tree, builder, result);
            --builder->count;
            if (child == NULL) {
                json_object_put(serialized);
                juconf_path_destroy(path);
                return NULL;
            }
            if (kind == JUCONF_NODE_LIST) {
                if (json_object_array_add(serialized, child) != 0) {
                    json_object_put(child);
                    json_object_put(serialized);
                    juconf_path_destroy(path);
                    juconf_edit_error(
                        result,
                        JUCONF_STATUS_INTERNAL_ERROR,
                        "out of memory",
                        NULL);
                    return NULL;
                }
            } else {
                if (json_object_object_add(
                        serialized, child_name, child) != 0) {
                    json_object_put(child);
                    json_object_put(serialized);
                    juconf_path_destroy(path);
                    juconf_edit_error(
                        result,
                        JUCONF_STATUS_INTERNAL_ERROR,
                        "out of memory",
                        NULL);
                    return NULL;
                }
            }
        }
    }
    juconf_path_destroy(path);
    return serialized;
}

char *
juconf_tree_to_json(
    const juconf_tree *tree,
    size_t *length,
    juconf_result **result)
{
    juconf_edit_json_path builder = {NULL, 0, 0};
    json_object *configuration;
    const char *serialized;
    size_t serialized_length;
    char *copy;

    if (result != NULL) {
        *result = NULL;
    }
    if (length != NULL) {
        *length = 0;
    }
    if (tree == NULL) {
        if (result != NULL) {
            *result = juconf_result_internal_new(
                JUCONF_STATUS_INVALID_ARGUMENT,
                "configuration tree is required",
                NULL);
        }
        return NULL;
    }
    configuration = juconf_edit_node_to_json(
        tree, &builder, result);
    free(builder.segments);
    if (configuration == NULL) {
        return NULL;
    }
    serialized = json_object_to_json_string_ext(
        configuration, JSON_C_TO_STRING_PLAIN);
    if (serialized == NULL) {
        json_object_put(configuration);
        juconf_edit_error(
            result,
            JUCONF_STATUS_INTERNAL_ERROR,
            "configuration JSON formatting failed",
            NULL);
        return NULL;
    }
    serialized_length = strlen(serialized);
    copy = malloc(serialized_length + 1);
    if (copy == NULL) {
        json_object_put(configuration);
        juconf_edit_error(
            result,
            JUCONF_STATUS_INTERNAL_ERROR,
            "out of memory",
            NULL);
        return NULL;
    }
    memcpy(copy, serialized, serialized_length + 1);
    json_object_put(configuration);
    if (length != NULL) {
        *length = serialized_length;
    }
    return copy;
}

void
juconf_tree_json_destroy(char *json)
{
    free(json);
}

#endif

#endif
