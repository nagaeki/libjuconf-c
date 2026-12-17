#ifndef JUCONF_TREE_H
#define JUCONF_TREE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <juconf/schema.h>

/*
 * Paths are canonical absolute sequences of configuration node names.
 * "" and "/" both normalize to the root path "/". A non-root path starts
 * with "/" and has no empty or trailing segments. Input percent escapes are
 * decoded and then re-emitted canonically: "%", "/", and ASCII control bytes
 * use uppercase "%XX" escapes.
 */
JUCONF_PUBLIC juconf_path *
juconf_path_create(
    const char *text,
    size_t length,
    juconf_result **result);

JUCONF_PUBLIC juconf_path *
juconf_path_from_segments(
    const char *const *segments,
    size_t segment_count,
    juconf_result **result);

JUCONF_PUBLIC const char *
juconf_path_text(const juconf_path *path);

JUCONF_PUBLIC size_t
juconf_path_segment_count(const juconf_path *path);

JUCONF_PUBLIC const char *
juconf_path_segment(const juconf_path *path, size_t index);

JUCONF_PUBLIC void
juconf_path_destroy(juconf_path *path);

JUCONF_PUBLIC juconf_leaf_type
juconf_value_type(const juconf_value *value);

JUCONF_PUBLIC const char *
juconf_value_as_string(
    const juconf_value *value,
    size_t *length);

JUCONF_PUBLIC int64_t
juconf_value_as_int64(const juconf_value *value);

JUCONF_PUBLIC uint64_t
juconf_value_as_uint64(const juconf_value *value);

JUCONF_PUBLIC double
juconf_value_as_double(const juconf_value *value);

JUCONF_PUBLIC bool
juconf_value_as_bool(const juconf_value *value);

JUCONF_PUBLIC juconf_tree *
juconf_tree_from_json(
    const juconf_schema_desc *schema,
    const char *bytes,
    size_t length,
    juconf_result **result);

JUCONF_PUBLIC void
juconf_tree_destroy(juconf_tree *tree);

JUCONF_PUBLIC const juconf_schema_desc *
juconf_tree_schema(const juconf_tree *tree);

JUCONF_PUBLIC bool
juconf_tree_contains(
    const juconf_tree *tree,
    const juconf_path *path);

JUCONF_PUBLIC juconf_node_kind
juconf_tree_kind_at(
    const juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result);

JUCONF_PUBLIC juconf_leaf_type
juconf_tree_leaf_type_at(
    const juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result);

JUCONF_PUBLIC const juconf_value *
juconf_tree_get(
    const juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result);

/*
 * Containers expose children in deterministic order:
 * - objects use schema declaration order, independent of JSON key order;
 * - maps use bytewise ascending key order; and
 * - named lists preserve their stored order, with each list item named by its
 *   identity value.
 *
 * Returned child names are owned by the tree. For a named list, the identity
 * leaf name returned by juconf_tree_identity_leaf_at is owned by the static
 * Configuration Schema.
 */
JUCONF_PUBLIC size_t
juconf_tree_child_count(
    const juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result);

JUCONF_PUBLIC const char *
juconf_tree_child_name_at(
    const juconf_tree *tree,
    const juconf_path *path,
    size_t index);

JUCONF_PUBLIC const char *
juconf_tree_identity_leaf_at(
    const juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result);

/*
 * Tree-owned implementation interface for the optional edit module.
 *
 * The tree module owns the opaque node representation. These declarations let
 * the edit module request tree operations without inspecting that
 * representation. They are not part of the public ABI and are not visible to
 * declaration-only consumers.
 */
#if defined(JUCONF_TREE_IMPLEMENTATION) || \
    defined(JUCONF_EDIT_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

typedef struct juconf_tree_node juconf_tree_node;

JUCONF_INTERNAL bool
juconf_tree_internal_utf8_valid(const char *text, size_t length);

JUCONF_INTERNAL juconf_tree *
juconf_tree_internal_copy(const juconf_tree *source);

JUCONF_INTERNAL void
juconf_tree_internal_commit(
    juconf_tree *destination,
    juconf_tree *working);

JUCONF_INTERNAL const juconf_node_desc *
juconf_tree_internal_node_schema(const juconf_tree_node *node);

JUCONF_INTERNAL juconf_tree_node *
juconf_tree_internal_resolve_or_create(
    juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result);

JUCONF_INTERNAL bool
juconf_tree_internal_set_string(
    juconf_tree_node *node,
    const char *value,
    size_t length);

JUCONF_INTERNAL juconf_tree_node *
juconf_tree_internal_find_list_item(
    juconf_tree_node *list,
    const char *identity,
    size_t identity_length);

JUCONF_INTERNAL juconf_tree_node *
juconf_tree_internal_append_list_item(
    juconf_tree_node *list,
    const char *identity,
    size_t identity_length,
    juconf_result **result);

JUCONF_INTERNAL bool
juconf_tree_internal_reidentify_list_item(
    juconf_tree_node *item,
    const char *new_identity,
    size_t new_identity_length);

JUCONF_INTERNAL bool
juconf_tree_internal_identity_accepts_text(
    const juconf_tree_node *node,
    const char *text,
    size_t length);

JUCONF_INTERNAL bool
juconf_tree_internal_set_int64(
    juconf_tree_node *node,
    int64_t value);

JUCONF_INTERNAL bool
juconf_tree_internal_set_uint64(
    juconf_tree_node *node,
    uint64_t value);

JUCONF_INTERNAL bool
juconf_tree_internal_set_double(
    juconf_tree_node *node,
    double value);

JUCONF_INTERNAL bool
juconf_tree_internal_set_bool(
    juconf_tree_node *node,
    bool value);

JUCONF_INTERNAL bool
juconf_tree_internal_delete_node(
    juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result);

#endif

#if defined(JUCONF_TREE_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)
#include <json-c/json.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

struct juconf_path {
    char *text;
    char **segments;
    size_t segment_count;
};

struct juconf_value {
    juconf_leaf_type type;
    char *text;
    size_t length;
    union {
        int64_t int64_value;
        uint64_t uint64_value;
        double double_value;
        bool bool_value;
    } data;
};

struct juconf_tree_node {
    const juconf_node_desc *schema;
    char *name;
    juconf_value *value;
    struct juconf_tree_node *children;
    struct juconf_tree_node *next;
    bool list_item;
    bool identity_leaf;
};

struct juconf_tree {
    const juconf_schema_desc *schema;
    juconf_tree_node *root;
};

typedef struct juconf_path_builder {
    const char **segments;
    size_t count;
    size_t capacity;
} juconf_path_builder;

typedef struct juconf_json_number_binding {
    char *path;
    const char *token;
    size_t token_length;
    bool is_integer;
    bool is_negative;
    const char *digits;
    size_t digit_count;
    struct juconf_json_number_binding *next;
} juconf_json_number_binding;

typedef struct juconf_json_number_bindings {
    juconf_json_number_binding *first;
    juconf_json_number_binding *last;
} juconf_json_number_bindings;

static void
juconf_path_free_segments(char **segments, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        free(segments[i]);
    }
    free(segments);
}

static bool
juconf_path_byte_needs_escape(unsigned char byte)
{
    return byte == '/' || byte == '%' || byte < 0x20 || byte == 0x7f;
}

static char *
juconf_path_encode_segment(
    const char *segment,
    size_t length)
{
    static const char hex[] = "0123456789ABCDEF";
    size_t encoded_length = 0;
    size_t position = 0;
    char *encoded;

    for (size_t i = 0; i < length; ++i) {
        size_t width =
            juconf_path_byte_needs_escape((unsigned char)segment[i]) ? 3 : 1;
        if (encoded_length > (size_t)-1 - width) {
            return NULL;
        }
        encoded_length += width;
    }
    if (encoded_length == (size_t)-1) {
        return NULL;
    }
    encoded = malloc(encoded_length + 1);
    if (encoded == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < length; ++i) {
        unsigned char byte = (unsigned char)segment[i];
        if (juconf_path_byte_needs_escape(byte)) {
            encoded[position++] = '%';
            encoded[position++] = hex[byte >> 4];
            encoded[position++] = hex[byte & 0x0f];
        } else {
            encoded[position++] = (char)byte;
        }
    }
    encoded[position] = '\0';
    return encoded;
}

static juconf_path *
juconf_path_build(
    const char *const *segments,
    size_t segment_count,
    juconf_result **result_out)
{
    juconf_path *path;
    char **encoded_segments = NULL;
    size_t text_length = 1;

    if (result_out != NULL) {
        *result_out = NULL;
    }
    if (segment_count != 0 && segments == NULL) {
        if (result_out != NULL) {
            *result_out = juconf_result_new(
                JUCONF_STATUS_INVALID_ARGUMENT,
                "path segments are null",
                NULL);
        }
        return NULL;
    }
    path = calloc(1, sizeof(*path));
    if (path == NULL) {
        goto internal_error;
    }
    path->segments = calloc(
        segment_count == 0 ? 1 : segment_count,
        sizeof(*path->segments));
    if (path->segments == NULL) {
        goto internal_error;
    }
    path->segment_count = segment_count;
    if (segment_count != 0) {
        encoded_segments = calloc(segment_count, sizeof(*encoded_segments));
        if (encoded_segments == NULL) {
            goto internal_error;
        }
    }

    for (size_t i = 0; i < segment_count; ++i) {
        size_t length;
        size_t separator_length = i == 0 ? 0 : 1;

        if (segments[i] == NULL || segments[i][0] == '\0') {
            if (result_out != NULL) {
                *result_out = juconf_result_new(
                    JUCONF_STATUS_INVALID_PATH,
                    "path contains an empty segment",
                    NULL);
            }
            free(encoded_segments);
            juconf_path_destroy(path);
            return NULL;
        }
        length = strlen(segments[i]);
        path->segments[i] = juconf_string_copy(segments[i], length);
        if (path->segments[i] == NULL) {
            goto internal_error;
        }
        encoded_segments[i] = juconf_path_encode_segment(segments[i], length);
        if (encoded_segments[i] == NULL) {
            goto internal_error;
        }
        if (text_length > (size_t)-1 - separator_length ||
            text_length + separator_length >
                (size_t)-1 - strlen(encoded_segments[i])) {
            goto internal_error;
        }
        text_length += separator_length + strlen(encoded_segments[i]);
    }

    if (text_length == (size_t)-1) {
        goto internal_error;
    }
    path->text = malloc(text_length + 1);
    if (path->text == NULL) {
        goto internal_error;
    }
    if (segment_count == 0) {
        path->text[0] = '/';
        path->text[1] = '\0';
    } else {
        size_t position = 0;
        path->text[position++] = '/';
        for (size_t i = 0; i < segment_count; ++i) {
            size_t encoded_length = strlen(encoded_segments[i]);
            if (i != 0) {
                path->text[position++] = '/';
            }
            memcpy(path->text + position, encoded_segments[i], encoded_length);
            position += encoded_length;
        }
        path->text[position] = '\0';
    }
    for (size_t i = 0; i < segment_count; ++i) {
        free(encoded_segments[i]);
    }
    free(encoded_segments);
    return path;

internal_error:
    if (encoded_segments != NULL) {
        for (size_t i = 0; i < segment_count; ++i) {
            free(encoded_segments[i]);
        }
        free(encoded_segments);
    }
    if (result_out != NULL) {
        *result_out = juconf_result_new(
            JUCONF_STATUS_INTERNAL_ERROR, "out of memory", NULL);
    }
    juconf_path_destroy(path);
    return NULL;
}

static int
juconf_path_hex_value(char character)
{
    if (character >= '0' && character <= '9') {
        return character - '0';
    }
    if (character >= 'a' && character <= 'f') {
        return character - 'a' + 10;
    }
    if (character >= 'A' && character <= 'F') {
        return character - 'A' + 10;
    }
    return -1;
}

juconf_path *
juconf_path_create(
    const char *text,
    size_t length,
    juconf_result **result)
{
    char **segments = NULL;
    size_t segment_count = 0;
    size_t position;
    juconf_path *path;

    if (result != NULL) {
        *result = NULL;
    }
    if (text == NULL) {
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INVALID_ARGUMENT, "path is null", NULL);
        }
        return NULL;
    }
    if (length == 0 || (length == 1 && text[0] == '/')) {
        return juconf_path_build(NULL, 0, result);
    }
    if (text[0] != '/' || text[length - 1] == '/' ||
        memchr(text, '\0', length) != NULL) {
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INVALID_PATH,
                "path must be an absolute non-empty segment sequence",
                NULL);
        }
        return NULL;
    }
    for (size_t i = 1; i < length; ++i) {
        if (text[i] == '/') {
            ++segment_count;
        }
    }
    ++segment_count;
    segments = calloc(segment_count, sizeof(*segments));
    if (segments == NULL) {
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INTERNAL_ERROR, "out of memory", NULL);
        }
        return NULL;
    }

    position = 1;
    for (size_t segment_index = 0; segment_index < segment_count;
         ++segment_index) {
        size_t start = position;
        size_t decoded_length = 0;
        char *decoded;

        while (position < length && text[position] != '/') {
            ++position;
        }
        if (position == start) {
            juconf_path_free_segments(segments, segment_index);
            if (result != NULL) {
                *result = juconf_result_new(
                    JUCONF_STATUS_INVALID_PATH,
                    "path contains an empty segment",
                    NULL);
            }
            return NULL;
        }
        decoded = malloc(position - start + 1);
        if (decoded == NULL) {
            juconf_path_free_segments(segments, segment_index);
            if (result != NULL) {
                *result = juconf_result_new(
                    JUCONF_STATUS_INTERNAL_ERROR, "out of memory", NULL);
            }
            return NULL;
        }
        for (size_t i = start; i < position; ++i) {
            unsigned char byte = (unsigned char)text[i];
            if (byte == '%') {
                int high;
                int low;
                if (i + 2 >= position ||
                    (high = juconf_path_hex_value(text[i + 1])) < 0 ||
                    (low = juconf_path_hex_value(text[i + 2])) < 0) {
                    free(decoded);
                    juconf_path_free_segments(segments, segment_index);
                    if (result != NULL) {
                        *result = juconf_result_new(
                            JUCONF_STATUS_INVALID_PATH,
                            "path contains an invalid percent escape",
                            NULL);
                    }
                    return NULL;
                }
                byte = (unsigned char)((high << 4) | low);
                i += 2;
            }
            if (byte == '\0') {
                free(decoded);
                juconf_path_free_segments(segments, segment_index);
                if (result != NULL) {
                    *result = juconf_result_new(
                        JUCONF_STATUS_INVALID_PATH,
                        "path segment contains a NUL byte",
                        NULL);
                }
                return NULL;
            }
            decoded[decoded_length++] = (char)byte;
        }
        decoded[decoded_length] = '\0';
        segments[segment_index] = decoded;
        ++position;
    }
    path = juconf_path_build(
        (const char *const *)segments, segment_count, result);
    juconf_path_free_segments(segments, segment_count);
    return path;
}

juconf_path *
juconf_path_from_segments(
    const char *const *segments,
    size_t segment_count,
    juconf_result **result)
{
    return juconf_path_build(segments, segment_count, result);
}

const char *
juconf_path_text(const juconf_path *path)
{
    return path == NULL ? NULL : path->text;
}

size_t
juconf_path_segment_count(const juconf_path *path)
{
    return path == NULL ? 0 : path->segment_count;
}

const char *
juconf_path_segment(const juconf_path *path, size_t index)
{
    if (path == NULL || index >= path->segment_count) {
        return NULL;
    }
    return path->segments[index];
}

void
juconf_path_destroy(juconf_path *path)
{
    if (path == NULL) {
        return;
    }
    juconf_path_free_segments(path->segments, path->segment_count);
    free(path->text);
    free(path);
}

juconf_leaf_type
juconf_value_type(const juconf_value *value)
{
    return value == NULL ? 0 : value->type;
}

const char *
juconf_value_as_string(
    const juconf_value *value,
    size_t *length)
{
    if (length != NULL) {
        *length = 0;
    }
    if (value == NULL ||
        (value->type != JUCONF_LEAF_STRING &&
         value->type != JUCONF_LEAF_ENUM)) {
        return NULL;
    }
    if (length != NULL) {
        *length = value->length;
    }
    return value->text;
}

int64_t
juconf_value_as_int64(const juconf_value *value)
{
    return value != NULL && value->type == JUCONF_LEAF_INT64
               ? value->data.int64_value
               : 0;
}

uint64_t
juconf_value_as_uint64(const juconf_value *value)
{
    return value != NULL && value->type == JUCONF_LEAF_UINT64
               ? value->data.uint64_value
               : 0;
}

double
juconf_value_as_double(const juconf_value *value)
{
    return value != NULL && value->type == JUCONF_LEAF_DOUBLE
               ? value->data.double_value
               : 0.0;
}

bool
juconf_value_as_bool(const juconf_value *value)
{
    return value != NULL && value->type == JUCONF_LEAF_BOOL
               ? value->data.bool_value
               : false;
}

static juconf_tree_node *
juconf_tree_node_new(const juconf_node_desc *schema, const char *name)
{
    juconf_tree_node *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        return NULL;
    }
    node->schema = schema;
    node->name = juconf_string_copy(name, strlen(name));
    if (node->name == NULL) {
        free(node);
        return NULL;
    }
    return node;
}

static void
juconf_tree_node_destroy(juconf_tree_node *node)
{
    while (node != NULL) {
        juconf_tree_node *next = node->next;
        juconf_tree_node_destroy(node->children);
        if (node->value != NULL) {
            free(node->value->text);
            free(node->value);
        }
        free(node->name);
        free(node);
        node = next;
    }
}

static void
juconf_tree_node_attach(
    juconf_tree_node *parent,
    juconf_tree_node *child)
{
    juconf_tree_node **position = &parent->children;

    if (parent->schema->kind == JUCONF_NODE_OBJECT) {
        size_t child_index = parent->schema->child_count;
        for (size_t i = 0; i < parent->schema->child_count; ++i) {
            if (&parent->schema->children[i] == child->schema) {
                child_index = i;
                break;
            }
        }
        while (*position != NULL) {
            size_t position_index = parent->schema->child_count;
            for (size_t i = 0; i < parent->schema->child_count; ++i) {
                if (&parent->schema->children[i] ==
                    (*position)->schema) {
                    position_index = i;
                    break;
                }
            }
            if (position_index > child_index) {
                break;
            }
            position = &(*position)->next;
        }
    } else if (parent->schema->kind == JUCONF_NODE_MAP) {
        while (*position != NULL &&
               strcmp((*position)->name, child->name) < 0) {
            position = &(*position)->next;
        }
    } else {
        while (*position != NULL) {
            position = &(*position)->next;
        }
    }
    child->next = *position;
    *position = child;
}

static juconf_tree_node *
juconf_tree_node_child(
    const juconf_tree_node *parent,
    const char *name)
{
    for (juconf_tree_node *child = parent->children;
         child != NULL;
         child = child->next) {
        if (strcmp(child->name, name) == 0) {
            return child;
        }
    }
    return NULL;
}

static bool
juconf_path_builder_push(
    juconf_path_builder *builder,
    const char *segment)
{
    if (builder->count == builder->capacity) {
        size_t capacity = builder->capacity == 0 ? 8 : builder->capacity * 2;
        const char **segments;
        if (capacity < builder->capacity ||
            capacity > (size_t)-1 / sizeof(*segments)) {
            return false;
        }
        segments = realloc(builder->segments, capacity * sizeof(*segments));
        if (segments == NULL) {
            return false;
        }
        builder->segments = segments;
        builder->capacity = capacity;
    }
    builder->segments[builder->count++] = segment;
    return true;
}

static char *
juconf_path_builder_text(const juconf_path_builder *builder)
{
    juconf_path *path = juconf_path_from_segments(
        builder->segments, builder->count, NULL);
    char *text;
    if (path == NULL) {
        return NULL;
    }
    text = juconf_string_copy(path->text, strlen(path->text));
    juconf_path_destroy(path);
    return text;
}

static void
juconf_json_number_bindings_release(
    juconf_json_number_bindings *bindings)
{
    juconf_json_number_binding *binding;

    if (bindings == NULL) {
        return;
    }
    binding = bindings->first;
    while (binding != NULL) {
        juconf_json_number_binding *next = binding->next;
        free(binding->path);
        free(binding);
        binding = next;
    }
    bindings->first = NULL;
    bindings->last = NULL;
}

static bool
juconf_json_number_bindings_append(
    juconf_json_number_bindings *bindings,
    const juconf_path_builder *builder,
    const char *token,
    size_t token_length,
    bool is_integer,
    bool is_negative,
    const char *digits,
    size_t digit_count)
{
    juconf_json_number_binding *binding;

    if (bindings == NULL || builder == NULL) {
        return false;
    }
    binding = calloc(1, sizeof(*binding));
    if (binding == NULL) {
        return false;
    }
    binding->path = juconf_path_builder_text(builder);
    if (binding->path == NULL) {
        free(binding);
        return false;
    }
    binding->token = token;
    binding->token_length = token_length;
    binding->is_integer = is_integer;
    binding->is_negative = is_negative;
    binding->digits = digits;
    binding->digit_count = digit_count;
    if (bindings->last == NULL) {
        bindings->first = binding;
    } else {
        bindings->last->next = binding;
    }
    bindings->last = binding;
    return true;
}

static const juconf_json_number_binding *
juconf_json_number_binding_find(
    const juconf_json_number_bindings *bindings,
    const juconf_path_builder *builder)
{
    char *path;
    const juconf_json_number_binding *binding;

    if (bindings == NULL || builder == NULL) {
        return NULL;
    }
    path = juconf_path_builder_text(builder);
    if (path == NULL) {
        return NULL;
    }
    for (binding = bindings->first;
         binding != NULL;
         binding = binding->next) {
        if (strcmp(binding->path, path) == 0) {
            break;
        }
    }
    free(path);
    return binding;
}

static uint64_t
juconf_json_digits_value(const char *digits, size_t count)
{
    uint64_t value = 0;

    for (size_t i = 0; i < count; ++i) {
        value = value * 10 + (uint64_t)(digits[i] - '0');
    }
    return value;
}

static bool
juconf_json_token_to_double(
    const char *token,
    size_t length,
    bool is_integer,
    double *decoded)
{
    char *terminated;
    json_object *number;
    double value;

    if (length > (size_t)-1 - (is_integer ? 3 : 1)) {
        return false;
    }
    terminated = malloc(length + (is_integer ? 3 : 1));
    if (terminated == NULL) {
        return false;
    }
    memcpy(terminated, token, length);
    /*
     * JSON-C clamps integer tokens outside its 64-bit range. A zero exponent
     * forces its locale-independent floating-point parser to read the whole
     * token as a double instead.
     */
    if (is_integer) {
        terminated[length] = 'e';
        terminated[length + 1] = '0';
        terminated[length + 2] = '\0';
    } else {
        terminated[length] = '\0';
    }
    number = json_tokener_parse(terminated);
    free(terminated);
    if (number == NULL ||
        !json_object_is_type(number, json_type_double)) {
        json_object_put(number);
        return false;
    }
    value = json_object_get_double(number);
    json_object_put(number);
    if (!isfinite(value)) {
        return false;
    }
    *decoded = value;
    return true;
}

static bool
juconf_tree_decode_error(
    juconf_status status,
    const char *message,
    const juconf_path_builder *builder,
    juconf_result **result)
{
    if (result != NULL) {
        char *path = juconf_path_builder_text(builder);
        *result = juconf_result_new(status, message, path);
        free(path);
    }
    return false;
}

static bool
juconf_tree_restore_node(
    juconf_tree_node *node,
    json_object *object,
    juconf_path_builder *builder,
    const juconf_json_number_bindings *numbers,
    juconf_result **result);

static bool
juconf_tree_restore_object(
    juconf_tree_node *node,
    json_object *object,
    juconf_path_builder *builder,
    const juconf_json_number_bindings *numbers,
    juconf_result **result)
{
    if (object == NULL || !json_object_is_type(object, json_type_object)) {
        return juconf_tree_decode_error(
            JUCONF_STATUS_INVALID_VALUE,
            "configuration object has the wrong shape",
            builder,
            result);
    }

    json_object_object_foreach(object, key, child) {
        const juconf_node_desc *child_schema;
        (void)child;
        child_schema = juconf_schema_child_named(node->schema, key);
        if (child_schema == NULL) {
            if (!juconf_path_builder_push(builder, key)) {
                return juconf_tree_decode_error(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "out of memory",
                    builder,
                    result);
            }
            juconf_tree_decode_error(
                JUCONF_STATUS_UNKNOWN_FIELD,
                "configuration object contains an unknown field",
                builder,
                result);
            --builder->count;
            return false;
        }
    }

    for (size_t i = 0; i < node->schema->child_count; ++i) {
        const juconf_node_desc *child_schema = &node->schema->children[i];
        json_object *child_object = NULL;
        juconf_tree_node *child_node;

        if (!json_object_object_get_ex(
                object, child_schema->name, &child_object)) {
            continue;
        }
        if (!juconf_path_builder_push(builder, child_schema->name)) {
            return juconf_tree_decode_error(
                JUCONF_STATUS_INTERNAL_ERROR,
                "out of memory",
                builder,
                result);
        }
        child_node = juconf_tree_node_new(child_schema, child_schema->name);
        if (child_node == NULL) {
            --builder->count;
            return juconf_tree_decode_error(
                JUCONF_STATUS_INTERNAL_ERROR,
                "out of memory",
                builder,
                result);
        }
        juconf_tree_node_attach(node, child_node);
        if (!juconf_tree_restore_node(
                child_node, child_object, builder, numbers, result)) {
            --builder->count;
            return false;
        }
        --builder->count;
    }
    return true;
}

static bool
juconf_tree_restore_node(
    juconf_tree_node *node,
    json_object *object,
    juconf_path_builder *builder,
    const juconf_json_number_bindings *numbers,
    juconf_result **result)
{
    if (node->schema->kind == JUCONF_NODE_OBJECT) {
        return juconf_tree_restore_object(
            node, object, builder, numbers, result);
    }
    if (node->schema->kind == JUCONF_NODE_MAP) {
        if (object == NULL || !json_object_is_type(object, json_type_object)) {
            return juconf_tree_decode_error(
                JUCONF_STATUS_INVALID_VALUE,
                "configuration map has the wrong shape",
                builder,
                result);
        }

        json_object_object_foreach(object, key, child) {
            const juconf_node_desc *child_schema =
                node->schema->dynamic_child;
            juconf_tree_node *child_node;

            if (key == NULL || key[0] == '\0') {
                return juconf_tree_decode_error(
                    JUCONF_STATUS_INVALID_VALUE,
                    "configuration map key is empty",
                    builder,
                    result);
            }
            if (!juconf_path_builder_push(builder, key)) {
                return juconf_tree_decode_error(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "out of memory",
                    builder,
                    result);
            }
            child_node = juconf_tree_node_new(child_schema, key);
            if (child_node == NULL) {
                --builder->count;
                return juconf_tree_decode_error(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "out of memory",
                    builder,
                    result);
            }
            juconf_tree_node_attach(node, child_node);
            if (!juconf_tree_restore_node(
                    child_node, child, builder, numbers, result)) {
                --builder->count;
                return false;
            }
            --builder->count;
        }
        return true;
    }
    if (node->schema->kind == JUCONF_NODE_LIST) {
        size_t item_count;
        json_object *identity_object;

        if (object == NULL || !json_object_is_type(object, json_type_array)) {
            return juconf_tree_decode_error(
                JUCONF_STATUS_INVALID_VALUE,
                "configuration list has the wrong shape",
                builder,
                result);
        }
        item_count = json_object_array_length(object);
        for (size_t i = 0; i < item_count; ++i) {
            json_object *item = json_object_array_get_idx(object, i);
            const char *identity;
            int identity_length;
            juconf_tree_node *item_node;

            if (item == NULL ||
                !json_object_is_type(item, json_type_object) ||
                !json_object_object_get_ex(
                    item,
                    node->schema->identity_leaf,
                    &identity_object) ||
                !json_object_is_type(identity_object, json_type_string)) {
                return juconf_tree_decode_error(
                    JUCONF_STATUS_INVALID_VALUE,
                    "configuration list item has an invalid identity",
                    builder,
                    result);
            }
            identity = json_object_get_string(identity_object);
            identity_length = json_object_get_string_len(identity_object);
            if (identity == NULL || identity_length <= 0 ||
                memchr(identity, '\0', (size_t)identity_length) != NULL) {
                return juconf_tree_decode_error(
                    JUCONF_STATUS_INVALID_VALUE,
                    "configuration list item has an invalid identity",
                    builder,
                    result);
            }
            if (!juconf_path_builder_push(builder, identity)) {
                return juconf_tree_decode_error(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "out of memory",
                    builder,
                    result);
            }
            if (juconf_tree_node_child(node, identity) != NULL) {
                juconf_tree_decode_error(
                    JUCONF_STATUS_DUPLICATE_IDENTITY,
                    "configuration list contains a duplicate identity",
                    builder,
                    result);
                --builder->count;
                return false;
            }
            item_node =
                juconf_tree_node_new(node->schema->list_item, identity);
            if (item_node == NULL) {
                --builder->count;
                return juconf_tree_decode_error(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "out of memory",
                    builder,
                    result);
            }
            juconf_tree_node_attach(node, item_node);
            item_node->list_item = true;
            if (!juconf_tree_restore_object(
                    item_node, item, builder, numbers, result)) {
                --builder->count;
                return false;
            }
            {
                juconf_tree_node *identity_node =
                    juconf_tree_node_child(
                        item_node, node->schema->identity_leaf);

                if (identity_node != NULL) {
                    identity_node->identity_leaf = true;
                }
            }
            --builder->count;
        }
        return true;
    }
    if (node->schema->kind == JUCONF_NODE_LEAF) {
        juconf_value *value;

        value = calloc(1, sizeof(*value));
        if (value == NULL) {
            return juconf_tree_decode_error(
                JUCONF_STATUS_INTERNAL_ERROR,
                "out of memory",
                builder,
                result);
        }
        value->type = node->schema->leaf_type;
        if (node->schema->leaf_type == JUCONF_LEAF_STRING ||
            node->schema->leaf_type == JUCONF_LEAF_ENUM) {
            const char *text;
            int text_length;

            if (object == NULL ||
                !json_object_is_type(object, json_type_string)) {
                free(value);
                return juconf_tree_decode_error(
                    JUCONF_STATUS_INVALID_VALUE,
                    "configuration leaf has the wrong storage type",
                    builder,
                    result);
            }
            text = json_object_get_string(object);
            text_length = json_object_get_string_len(object);
            if (text == NULL || text_length < 0) {
                free(value);
                return juconf_tree_decode_error(
                    JUCONF_STATUS_INVALID_VALUE,
                    "configuration leaf string is invalid",
                    builder,
                    result);
            }
            value->length = (size_t)text_length;
            value->text = juconf_string_copy(text, value->length);
            if (value->text == NULL) {
                free(value);
                return juconf_tree_decode_error(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "out of memory",
                    builder,
                    result);
            }
            node->value = value;
            return true;
        }
        if (node->schema->leaf_type == JUCONF_LEAF_INT64) {
            const juconf_json_number_binding *number =
                juconf_json_number_binding_find(numbers, builder);
            int64_t decoded;
            uint64_t magnitude;

            if (number == NULL || !number->is_integer) {
                free(value);
                return juconf_tree_decode_error(
                    JUCONF_STATUS_INVALID_VALUE,
                    "configuration leaf has the wrong storage type",
                    builder,
                    result);
            }
            magnitude =
                juconf_json_digits_value(number->digits, number->digit_count);
            if (number->is_negative) {
                if (magnitude == (uint64_t)INT64_MAX + 1) {
                    decoded = INT64_MIN;
                } else {
                    decoded = -(int64_t)magnitude;
                }
            } else {
                decoded = (int64_t)magnitude;
            }
            value->data.int64_value = decoded;
            node->value = value;
            return true;
        }
        if (node->schema->leaf_type == JUCONF_LEAF_UINT64) {
            const juconf_json_number_binding *number =
                juconf_json_number_binding_find(numbers, builder);

            if (number == NULL || !number->is_integer) {
                free(value);
                return juconf_tree_decode_error(
                    JUCONF_STATUS_INVALID_VALUE,
                    "configuration leaf has the wrong storage type",
                    builder,
                    result);
            }
            value->data.uint64_value = number->is_negative
                                           ? 0
                                           : juconf_json_digits_value(
                                                 number->digits,
                                                 number->digit_count);
            node->value = value;
            return true;
        }
        if (node->schema->leaf_type == JUCONF_LEAF_DOUBLE) {
            const juconf_json_number_binding *number =
                juconf_json_number_binding_find(numbers, builder);
            double decoded;

            if (number == NULL) {
                free(value);
                return juconf_tree_decode_error(
                    JUCONF_STATUS_INVALID_VALUE,
                    "configuration leaf has the wrong storage type",
                    builder,
                    result);
            }
            if (!juconf_json_token_to_double(
                    number->token,
                    number->token_length,
                    number->is_integer,
                    &decoded)) {
                free(value);
                return juconf_tree_decode_error(
                    JUCONF_STATUS_INVALID_VALUE,
                    "configuration leaf has an unsupported numeric value",
                    builder,
                    result);
            }
            value->data.double_value = decoded;
            node->value = value;
            return true;
        }
        if (node->schema->leaf_type == JUCONF_LEAF_BOOL) {
            if (object == NULL ||
                !json_object_is_type(object, json_type_boolean)) {
                free(value);
                return juconf_tree_decode_error(
                    JUCONF_STATUS_INVALID_VALUE,
                    "configuration leaf has the wrong storage type",
                    builder,
                    result);
            }
            value->data.bool_value = json_object_get_boolean(object) != 0;
            node->value = value;
            return true;
        }
        free(value);
        return juconf_tree_decode_error(
            JUCONF_STATUS_INVALID_SCHEMA,
            "schema leaf storage type is unsupported",
            builder,
            result);
    }
    return juconf_tree_decode_error(
        JUCONF_STATUS_INVALID_SCHEMA,
        "schema node kind is unsupported",
        builder,
        result);
}

static bool
juconf_json_has_only_trailing_whitespace(
    const char *bytes,
    size_t length,
    size_t parse_end)
{
    for (size_t i = parse_end; i < length; ++i) {
        char character = bytes[i];
        if (character != ' ' && character != '\t' &&
            character != '\r' && character != '\n') {
            return false;
        }
    }
    return true;
}

typedef enum juconf_json_scan_status {
    JUCONF_JSON_SCAN_OK = 0,
    JUCONF_JSON_SCAN_DUPLICATE = 1,
    JUCONF_JSON_SCAN_INVALID_KEY = 2,
    JUCONF_JSON_SCAN_INVALID_SYNTAX = 3,
    JUCONF_JSON_SCAN_INTERNAL_ERROR = 4
} juconf_json_scan_status;

typedef struct juconf_json_key {
    char *data;
    size_t length;
} juconf_json_key;

typedef struct juconf_json_key_set {
    juconf_json_key *items;
    size_t count;
    size_t capacity;
} juconf_json_key_set;

static void
juconf_json_skip_whitespace(
    const char **cursor,
    const char *end)
{
    const char *current = *cursor;
    while (current < end) {
        if (*current == ' ' || *current == '\t' ||
            *current == '\r' || *current == '\n') {
            ++current;
        } else {
            break;
        }
    }
    *cursor = current;
}

static bool
juconf_json_skip_string(
    const char **cursor,
    const char *end)
{
    const char *current = *cursor;
    if (current >= end || *current != '"') {
        return false;
    }
    ++current;
    while (current < end) {
        if (*current == '"') {
            *cursor = current + 1;
            return true;
        }
        if (*current == '\\') {
            ++current;
            if (current >= end) {
                return false;
            }
        }
        ++current;
    }
    return false;
}

static bool
juconf_json_decode_string(
    const char *start,
    size_t length,
    char **decoded,
    size_t *decoded_length)
{
    json_tokener *tokener;
    json_object *object;
    enum json_tokener_error tokener_error;
    const char *value;
    int value_length;
    size_t parse_end;
    char *copy;

    *decoded = NULL;
    *decoded_length = 0;
    if (start == NULL || length == 0 || length > (size_t)INT_MAX) {
        return false;
    }
    tokener = json_tokener_new();
    if (tokener == NULL) {
        return false;
    }
    json_tokener_set_flags(
        tokener, JSON_TOKENER_STRICT | JSON_TOKENER_VALIDATE_UTF8);
    object = json_tokener_parse_ex(tokener, start, (int)length);
    tokener_error = json_tokener_get_error(tokener);
    parse_end = json_tokener_get_parse_end(tokener);
    json_tokener_free(tokener);
    if (tokener_error != json_tokener_success || object == NULL ||
        parse_end != length ||
        !json_object_is_type(object, json_type_string)) {
        json_object_put(object);
        return false;
    }
    value = json_object_get_string(object);
    value_length = json_object_get_string_len(object);
    if (value == NULL || value_length < 0) {
        json_object_put(object);
        return false;
    }
    copy = juconf_string_copy(value, (size_t)value_length);
    json_object_put(object);
    if (copy == NULL) {
        return false;
    }
    *decoded = copy;
    *decoded_length = (size_t)value_length;
    return true;
}

static void
juconf_json_key_set_release(juconf_json_key_set *keys)
{
    for (size_t i = 0; i < keys->count; ++i) {
        free(keys->items[i].data);
    }
    free(keys->items);
    keys->items = NULL;
    keys->count = 0;
    keys->capacity = 0;
}

static bool
juconf_json_key_set_contains(
    const juconf_json_key_set *keys,
    const char *data,
    size_t length)
{
    for (size_t i = 0; i < keys->count; ++i) {
        if (keys->items[i].length == length &&
            memcmp(keys->items[i].data, data, length) == 0) {
            return true;
        }
    }
    return false;
}

static bool
juconf_json_key_set_append(
    juconf_json_key_set *keys,
    char *data,
    size_t length)
{
    if (keys->count == keys->capacity) {
        size_t capacity = keys->capacity == 0 ? 8 : keys->capacity * 2;
        juconf_json_key *resized;
        if (capacity < keys->capacity ||
            capacity > (size_t)-1 / sizeof(*resized)) {
            return false;
        }
        resized = realloc(keys->items, capacity * sizeof(*resized));
        if (resized == NULL) {
            return false;
        }
        keys->items = resized;
        keys->capacity = capacity;
    }
    keys->items[keys->count].data = data;
    keys->items[keys->count].length = length;
    ++keys->count;
    return true;
}

typedef struct juconf_json_scan_context {
    const juconf_node_desc *schema;
    json_object *dom;
    juconf_path_builder *builder;
    juconf_json_number_bindings *bindings;
    juconf_result **numeric_error;
} juconf_json_scan_context;

static bool
juconf_json_delimiter(char character)
{
    return character == ' ' || character == '\t' ||
           character == '\r' || character == '\n' ||
           character == ',' || character == ']' || character == '}';
}

static bool
juconf_json_scan_literal(
    const char **cursor,
    const char *end,
    const char *literal)
{
    size_t length = strlen(literal);
    const char *current = *cursor;

    if ((size_t)(end - current) < length ||
        memcmp(current, literal, length) != 0) {
        return false;
    }
    if (current + length < end &&
        !juconf_json_delimiter(current[length])) {
        return false;
    }
    *cursor = current + length;
    return true;
}

static bool
juconf_json_scan_number(
    const char **cursor,
    const char *end,
    bool *is_integer,
    bool *is_negative,
    const char **digits,
    size_t *digit_count)
{
    const char *current = *cursor;
    bool integer = true;
    bool negative = false;
    const char *number_digits;
    size_t digits_length = 0;

    if (current < end && *current == '-') {
        negative = true;
        ++current;
    }
    if (current >= end) {
        return false;
    }
    number_digits = current;
    if (*current == '0') {
        ++current;
        digits_length = 1;
        if (current < end && *current >= '0' && *current <= '9') {
            return false;
        }
    } else if (*current >= '1' && *current <= '9') {
        while (current < end && *current >= '0' && *current <= '9') {
            ++current;
            ++digits_length;
        }
    } else {
        return false;
    }
    if (current < end && *current == '.') {
        integer = false;
        ++current;
        if (current >= end || *current < '0' || *current > '9') {
            return false;
        }
        while (current < end && *current >= '0' && *current <= '9') {
            ++current;
        }
    }
    if (current < end && (*current == 'e' || *current == 'E')) {
        integer = false;
        ++current;
        if (current < end && (*current == '+' || *current == '-')) {
            ++current;
        }
        if (current >= end || *current < '0' || *current > '9') {
            return false;
        }
        while (current < end && *current >= '0' && *current <= '9') {
            ++current;
        }
    }
    *cursor = current;
    *is_integer = integer;
    *is_negative = negative;
    *digits = number_digits;
    *digit_count = digits_length;
    return true;
}

static bool
juconf_json_integer_fits_leaf(
    juconf_leaf_type leaf_type,
    bool is_negative,
    const char *digits,
    size_t digit_count)
{
    uint64_t limit;
    uint64_t value = 0;

    if (leaf_type == JUCONF_LEAF_UINT64 && is_negative) {
        for (size_t i = 0; i < digit_count; ++i) {
            if (digits[i] != '0') {
                return false;
            }
        }
        return true;
    }
    if (leaf_type == JUCONF_LEAF_INT64) {
        limit = is_negative
                    ? (uint64_t)INT64_MAX + 1
                    : (uint64_t)INT64_MAX;
    } else {
        limit = UINT64_MAX;
    }
    for (size_t i = 0; i < digit_count; ++i) {
        uint64_t digit = (uint64_t)(digits[i] - '0');
        if (value > (limit - digit) / 10) {
            return false;
        }
        value = value * 10 + digit;
    }
    return true;
}

static juconf_json_scan_status
juconf_json_scan_value(
    const char **cursor,
    const char *end,
    const juconf_json_scan_context *context);

static juconf_json_scan_status
juconf_json_scan_object(
    const char **cursor,
    const char *end,
    const juconf_json_scan_context *context)
{
    const char *current = *cursor + 1;
    juconf_json_key_set keys = {NULL, 0, 0};
    juconf_json_scan_status status = JUCONF_JSON_SCAN_OK;

    juconf_json_skip_whitespace(&current, end);
    if (current < end && *current == '}') {
        *cursor = current + 1;
        return JUCONF_JSON_SCAN_OK;
    }
    for (;;) {
        const char *key_start;
        char *decoded = NULL;
        size_t decoded_length = 0;
        const juconf_node_desc *child_schema = NULL;
        json_object *child_dom = NULL;
        juconf_json_scan_context child_context;
        bool pushed = false;

        juconf_json_skip_whitespace(&current, end);
        if (current >= end || *current != '"') {
            status = JUCONF_JSON_SCAN_INVALID_SYNTAX;
            break;
        }
        key_start = current;
        if (!juconf_json_skip_string(&current, end) ||
            !juconf_json_decode_string(
                key_start,
                (size_t)(current - key_start),
                &decoded,
                &decoded_length)) {
            status = JUCONF_JSON_SCAN_INVALID_SYNTAX;
            break;
        }
        if (memchr(decoded, '\0', decoded_length) != NULL) {
            free(decoded);
            status = JUCONF_JSON_SCAN_INVALID_KEY;
            break;
        }
        if (juconf_json_key_set_contains(
                &keys, decoded, decoded_length)) {
            free(decoded);
            status = JUCONF_JSON_SCAN_DUPLICATE;
            break;
        }
        if (!juconf_json_key_set_append(
                &keys, decoded, decoded_length)) {
            free(decoded);
            status = JUCONF_JSON_SCAN_INTERNAL_ERROR;
            break;
        }

        if (decoded_length != 0 && context->schema != NULL) {
            if (context->schema->kind == JUCONF_NODE_OBJECT) {
                child_schema = juconf_schema_child_named(
                    context->schema, decoded);
            } else if (context->schema->kind == JUCONF_NODE_MAP) {
                child_schema = context->schema->dynamic_child;
            }
        }
        if (child_schema != NULL && context->dom != NULL &&
            json_object_is_type(context->dom, json_type_object)) {
            (void)json_object_object_get_ex(
                context->dom, decoded, &child_dom);
        }

        juconf_json_skip_whitespace(&current, end);
        if (current >= end || *current != ':') {
            status = JUCONF_JSON_SCAN_INVALID_SYNTAX;
            break;
        }
        ++current;
        juconf_json_skip_whitespace(&current, end);
        child_context = *context;
        child_context.schema = child_schema;
        child_context.dom = child_dom;
        if (decoded_length != 0 && context->builder != NULL) {
            if (!juconf_path_builder_push(context->builder, decoded)) {
                status = JUCONF_JSON_SCAN_INTERNAL_ERROR;
                break;
            }
            pushed = true;
        }
        status = juconf_json_scan_value(
            &current, end, &child_context);
        if (pushed) {
            --context->builder->count;
        }
        if (status != JUCONF_JSON_SCAN_OK) {
            break;
        }
        juconf_json_skip_whitespace(&current, end);
        if (current >= end) {
            status = JUCONF_JSON_SCAN_INVALID_SYNTAX;
            break;
        }
        if (*current == ',') {
            ++current;
            continue;
        }
        if (*current == '}') {
            *cursor = current + 1;
            status = JUCONF_JSON_SCAN_OK;
            break;
        }
        status = JUCONF_JSON_SCAN_INVALID_SYNTAX;
        break;
    }
    juconf_json_key_set_release(&keys);
    return status;
}

static juconf_json_scan_status
juconf_json_scan_array(
    const char **cursor,
    const char *end,
    const juconf_json_scan_context *context)
{
    const char *current = *cursor + 1;
    size_t index = 0;

    juconf_json_skip_whitespace(&current, end);
    if (current < end && *current == ']') {
        *cursor = current + 1;
        return JUCONF_JSON_SCAN_OK;
    }
    for (;;) {
        juconf_json_scan_context child_context = *context;
        bool pushed = false;
        juconf_json_scan_status status;

        child_context.schema = NULL;
        child_context.dom = NULL;
        if (context->schema != NULL &&
            context->schema->kind == JUCONF_NODE_LIST &&
            context->dom != NULL &&
            json_object_is_type(context->dom, json_type_array) &&
            index < json_object_array_length(context->dom)) {
            json_object *item_dom =
                json_object_array_get_idx(context->dom, index);
            json_object *identity_object = NULL;

            if (item_dom != NULL &&
                json_object_is_type(item_dom, json_type_object) &&
                json_object_object_get_ex(
                    item_dom,
                    context->schema->identity_leaf,
                    &identity_object) &&
                json_object_is_type(identity_object, json_type_string)) {
                const char *identity =
                    json_object_get_string(identity_object);
                int identity_length =
                    json_object_get_string_len(identity_object);
                if (identity != NULL && identity_length > 0 &&
                    memchr(identity, '\0', (size_t)identity_length) == NULL) {
                    if (context->builder != NULL &&
                        !juconf_path_builder_push(
                            context->builder, identity)) {
                        return JUCONF_JSON_SCAN_INTERNAL_ERROR;
                    }
                    pushed = context->builder != NULL;
                    child_context.schema = context->schema->list_item;
                    child_context.dom = item_dom;
                }
            }
        }
        status = juconf_json_scan_value(
            &current, end, &child_context);
        if (pushed) {
            --context->builder->count;
        }
        if (status != JUCONF_JSON_SCAN_OK) {
            return status;
        }
        ++index;
        juconf_json_skip_whitespace(&current, end);
        if (current >= end) {
            return JUCONF_JSON_SCAN_INVALID_SYNTAX;
        }
        if (*current == ',') {
            ++current;
            juconf_json_skip_whitespace(&current, end);
            continue;
        }
        if (*current == ']') {
            *cursor = current + 1;
            return JUCONF_JSON_SCAN_OK;
        }
        return JUCONF_JSON_SCAN_INVALID_SYNTAX;
    }
}

static juconf_json_scan_status
juconf_json_scan_value(
    const char **cursor,
    const char *end,
    const juconf_json_scan_context *context)
{
    const char *current = *cursor;
    if (current >= end) {
        return JUCONF_JSON_SCAN_INVALID_SYNTAX;
    }
    if (*current == '{') {
        return juconf_json_scan_object(cursor, end, context);
    }
    if (*current == '[') {
        return juconf_json_scan_array(cursor, end, context);
    }
    if (*current == '"') {
        const char *start = current;
        char *decoded = NULL;
        size_t decoded_length = 0;
        if (!juconf_json_skip_string(&current, end) ||
            !juconf_json_decode_string(
                start,
                (size_t)(current - start),
                &decoded,
                &decoded_length)) {
            free(decoded);
            return JUCONF_JSON_SCAN_INVALID_SYNTAX;
        }
        free(decoded);
        *cursor = current;
        return JUCONF_JSON_SCAN_OK;
    }
    if (*current == 't') {
        return juconf_json_scan_literal(cursor, end, "true")
                   ? JUCONF_JSON_SCAN_OK
                   : JUCONF_JSON_SCAN_INVALID_SYNTAX;
    }
    if (*current == 'f') {
        return juconf_json_scan_literal(cursor, end, "false")
                   ? JUCONF_JSON_SCAN_OK
                   : JUCONF_JSON_SCAN_INVALID_SYNTAX;
    }
    if (*current == 'n') {
        return juconf_json_scan_literal(cursor, end, "null")
                   ? JUCONF_JSON_SCAN_OK
                   : JUCONF_JSON_SCAN_INVALID_SYNTAX;
    }
    if (*current == '-' || (*current >= '0' && *current <= '9')) {
        const char *number_start = current;
        bool is_integer = false;
        bool is_negative = false;
        const char *digits = NULL;
        size_t digit_count = 0;

        if (!juconf_json_scan_number(
                &current,
                end,
                &is_integer,
                &is_negative,
                &digits,
                &digit_count)) {
            return JUCONF_JSON_SCAN_INVALID_SYNTAX;
        }
        *cursor = current;
        if (context->schema != NULL &&
            context->schema->kind == JUCONF_NODE_LEAF &&
            (context->schema->leaf_type == JUCONF_LEAF_INT64 ||
             context->schema->leaf_type == JUCONF_LEAF_UINT64 ||
             context->schema->leaf_type == JUCONF_LEAF_DOUBLE)) {
            bool fits = true;

            if (is_integer &&
                (context->schema->leaf_type == JUCONF_LEAF_INT64 ||
                 context->schema->leaf_type == JUCONF_LEAF_UINT64)) {
                fits = juconf_json_integer_fits_leaf(
                    context->schema->leaf_type,
                    is_negative,
                    digits,
                    digit_count);
            }
            if (!fits) {
                if (context->numeric_error != NULL &&
                    *context->numeric_error == NULL) {
                    juconf_tree_decode_error(
                        JUCONF_STATUS_INVALID_VALUE,
                        "configuration leaf has an unsupported numeric value",
                        context->builder,
                        context->numeric_error);
                }
            } else if ((context->numeric_error == NULL ||
                        *context->numeric_error == NULL) &&
                       !juconf_json_number_bindings_append(
                           context->bindings,
                           context->builder,
                           number_start,
                           (size_t)(current - number_start),
                           is_integer,
                           is_negative,
                           digits,
                           digit_count)) {
                return JUCONF_JSON_SCAN_INTERNAL_ERROR;
            }
        }
        return JUCONF_JSON_SCAN_OK;
    }
    return JUCONF_JSON_SCAN_INVALID_SYNTAX;
}

static juconf_json_scan_status
juconf_json_validate_syntax_and_ranges(
    const juconf_node_desc *schema,
    json_object *parsed,
    const char *json,
    size_t length,
    juconf_json_number_bindings *bindings,
    juconf_result **numeric_error)
{
    const char *cursor;
    const char *end;
    juconf_json_scan_context context;
    juconf_path_builder builder = {NULL, 0, 0};
    juconf_json_scan_status status;

    if (json == NULL || length == 0) {
        return JUCONF_JSON_SCAN_INVALID_SYNTAX;
    }
    end = json + length;
    cursor = json;
    juconf_json_skip_whitespace(&cursor, end);
    context.schema = schema;
    context.dom = parsed;
    context.builder = &builder;
    context.bindings = bindings;
    context.numeric_error = numeric_error;
    status = juconf_json_scan_value(&cursor, end, &context);
    free(builder.segments);
    if (status != JUCONF_JSON_SCAN_OK) {
        return status;
    }
    juconf_json_skip_whitespace(&cursor, end);
    return cursor == end ? JUCONF_JSON_SCAN_OK
                         : JUCONF_JSON_SCAN_INVALID_SYNTAX;
}

juconf_tree *
juconf_tree_from_json(
    const juconf_schema_desc *schema,
    const char *bytes,
    size_t length,
    juconf_result **result)
{
    juconf_result *validation = NULL;
    char *terminated = NULL;
    json_tokener *tokener = NULL;
    json_object *parsed = NULL;
    enum json_tokener_error parse_error;
    size_t parse_end;
    juconf_json_scan_status scan_status;
    juconf_result *numeric_error = NULL;
    juconf_json_number_bindings bindings = {NULL, NULL};
    juconf_tree *tree = NULL;
    juconf_tree_node *root = NULL;
    juconf_path_builder builder = {NULL, 0, 0};

    if (result != NULL) {
        *result = NULL;
    }
    if (schema == NULL || bytes == NULL) {
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INVALID_ARGUMENT,
                "configuration JSON arguments are invalid",
                NULL);
        }
        return NULL;
    }
    validation = juconf_schema_validate(schema);
    if (validation == NULL) {
        return NULL;
    }
    if (juconf_result_status(validation) != JUCONF_STATUS_OK) {
        if (result != NULL) {
            *result = validation;
        } else {
            juconf_result_destroy(validation);
        }
        return NULL;
    }
    juconf_result_destroy(validation);

    if (length > (size_t)INT_MAX || memchr(bytes, '\0', length) != NULL) {
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INVALID_JSON,
                "configuration JSON input is invalid",
                NULL);
        }
        return NULL;
    }
    terminated = malloc(length + 1);
    if (terminated == NULL) {
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INTERNAL_ERROR, "out of memory", NULL);
        }
        return NULL;
    }
    if (length != 0) {
        memcpy(terminated, bytes, length);
    }
    terminated[length] = '\0';

    tokener = json_tokener_new();
    if (tokener == NULL) {
        free(terminated);
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INTERNAL_ERROR, "out of memory", NULL);
        }
        return NULL;
    }
    json_tokener_set_flags(tokener, JSON_TOKENER_VALIDATE_UTF8);
    parsed = json_tokener_parse_ex(tokener, terminated, (int)length);
    parse_error = json_tokener_get_error(tokener);
    parse_end = json_tokener_get_parse_end(tokener);
    json_tokener_free(tokener);
    free(terminated);

    if (parse_error != json_tokener_success || parsed == NULL ||
        !juconf_json_has_only_trailing_whitespace(
            bytes, length, parse_end)) {
        json_object_put(parsed);
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INVALID_JSON,
                "configuration JSON is malformed or has trailing content",
                NULL);
        }
        return NULL;
    }
    scan_status = juconf_json_validate_syntax_and_ranges(
        schema->root,
        parsed,
        bytes,
        length,
        &bindings,
        &numeric_error);
    if (scan_status != JUCONF_JSON_SCAN_OK) {
        juconf_json_number_bindings_release(&bindings);
        juconf_result_destroy(numeric_error);
        numeric_error = NULL;
        json_object_put(parsed);
        if (result != NULL) {
            if (scan_status == JUCONF_JSON_SCAN_DUPLICATE) {
                *result = juconf_result_new(
                    JUCONF_STATUS_INVALID_JSON,
                    "configuration JSON contains duplicate object keys",
                    NULL);
            } else if (scan_status == JUCONF_JSON_SCAN_INVALID_KEY) {
                *result = juconf_result_new(
                    JUCONF_STATUS_INVALID_VALUE,
                    "configuration JSON contains a NUL object key",
                    NULL);
            } else if (scan_status == JUCONF_JSON_SCAN_INTERNAL_ERROR) {
                *result = juconf_result_new(
                    JUCONF_STATUS_INTERNAL_ERROR,
                    "out of memory",
                    NULL);
            } else {
                *result = juconf_result_new(
                    JUCONF_STATUS_INVALID_JSON,
                    "configuration JSON is malformed",
                    NULL);
            }
        }
        return NULL;
    }
    if (numeric_error != NULL) {
        juconf_json_number_bindings_release(&bindings);
        json_object_put(parsed);
        if (result != NULL) {
            *result = numeric_error;
        } else {
            juconf_result_destroy(numeric_error);
        }
        return NULL;
    }

    tree = calloc(1, sizeof(*tree));
    if (tree == NULL) {
        juconf_json_number_bindings_release(&bindings);
        json_object_put(parsed);
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INTERNAL_ERROR, "out of memory", NULL);
        }
        return NULL;
    }
    tree->schema = schema;
    root = juconf_tree_node_new(schema->root, schema->root->name);
    if (root == NULL) {
        juconf_json_number_bindings_release(&bindings);
        free(tree);
        json_object_put(parsed);
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INTERNAL_ERROR, "out of memory", NULL);
        }
        return NULL;
    }
    tree->root = root;

    if (!juconf_tree_restore_node(
            root, parsed, &builder, &bindings, result)) {
        juconf_json_number_bindings_release(&bindings);
        free(builder.segments);
        juconf_tree_destroy(tree);
        json_object_put(parsed);
        return NULL;
    }
    juconf_json_number_bindings_release(&bindings);
    free(builder.segments);
    json_object_put(parsed);
    return tree;
}

void
juconf_tree_destroy(juconf_tree *tree)
{
    if (tree == NULL) {
        return;
    }
    juconf_tree_node_destroy(tree->root);
    free(tree);
}

const juconf_schema_desc *
juconf_tree_schema(const juconf_tree *tree)
{
    return tree == NULL ? NULL : tree->schema;
}

static juconf_tree_node *
juconf_tree_resolve_node(
    const juconf_tree *tree,
    const juconf_path *path)
{
    juconf_tree_node *node;

    if (tree == NULL || tree->root == NULL || path == NULL) {
        return NULL;
    }
    node = tree->root;
    for (size_t i = 0; i < path->segment_count; ++i) {
        if (node->schema->kind == JUCONF_NODE_OBJECT) {
            if (juconf_schema_child_named(
                    node->schema, path->segments[i]) == NULL) {
                return NULL;
            }
        } else if (node->schema->kind != JUCONF_NODE_MAP &&
                   node->schema->kind != JUCONF_NODE_LIST) {
            return NULL;
        }
        node = juconf_tree_node_child(node, path->segments[i]);
        if (node == NULL) {
            return NULL;
        }
    }
    return node;
}

static juconf_result *
juconf_tree_path_failure(
    const juconf_path *path,
    const char *message)
{
    return juconf_result_new(
        JUCONF_STATUS_INVALID_PATH,
        message,
        path == NULL ? NULL : path->text);
}

bool
juconf_tree_contains(
    const juconf_tree *tree,
    const juconf_path *path)
{
    return juconf_tree_resolve_node(tree, path) != NULL;
}

juconf_node_kind
juconf_tree_kind_at(
    const juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result)
{
    juconf_tree_node *node;

    if (result != NULL) {
        *result = NULL;
    }
    if (tree == NULL || path == NULL) {
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INVALID_ARGUMENT,
                "tree and path are required",
                NULL);
        }
        return 0;
    }
    node = juconf_tree_resolve_node(tree, path);
    if (node == NULL) {
        if (result != NULL) {
            *result = juconf_tree_path_failure(
                path, "path does not resolve to a configuration node");
        }
        return 0;
    }
    return node->schema->kind;
}

juconf_leaf_type
juconf_tree_leaf_type_at(
    const juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result)
{
    juconf_tree_node *node;

    if (result != NULL) {
        *result = NULL;
    }
    if (tree == NULL || path == NULL) {
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INVALID_ARGUMENT,
                "tree and path are required",
                NULL);
        }
        return 0;
    }
    node = juconf_tree_resolve_node(tree, path);
    if (node == NULL || node->schema->kind != JUCONF_NODE_LEAF) {
        if (result != NULL) {
            *result = juconf_tree_path_failure(
                path, "path does not name a leaf");
        }
        return 0;
    }
    return node->schema->leaf_type;
}

const juconf_value *
juconf_tree_get(
    const juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result)
{
    juconf_tree_node *node;

    if (result != NULL) {
        *result = NULL;
    }
    if (tree == NULL || path == NULL) {
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INVALID_ARGUMENT,
                "tree and path are required",
                NULL);
        }
        return NULL;
    }
    node = juconf_tree_resolve_node(tree, path);
    if (node == NULL || node->schema->kind != JUCONF_NODE_LEAF ||
        node->value == NULL) {
        if (result != NULL) {
            *result = juconf_tree_path_failure(
                path, "path does not name an existing leaf");
        }
        return NULL;
    }
    return node->value;
}

size_t
juconf_tree_child_count(
    const juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result)
{
    juconf_tree_node *node;
    size_t count = 0;

    if (result != NULL) {
        *result = NULL;
    }
    if (tree == NULL || path == NULL) {
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INVALID_ARGUMENT,
                "tree and path are required",
                NULL);
        }
        return 0;
    }
    node = juconf_tree_resolve_node(tree, path);
    if (node == NULL ||
        (node->schema->kind != JUCONF_NODE_OBJECT &&
         node->schema->kind != JUCONF_NODE_MAP &&
         node->schema->kind != JUCONF_NODE_LIST)) {
        if (result != NULL) {
            *result = juconf_tree_path_failure(
                path, "path does not name an existing object");
        }
        return 0;
    }
    for (const juconf_tree_node *child = node->children;
         child != NULL;
         child = child->next) {
        ++count;
    }
    return count;
}

const char *
juconf_tree_child_name_at(
    const juconf_tree *tree,
    const juconf_path *path,
    size_t index)
{
    juconf_tree_node *node = juconf_tree_resolve_node(tree, path);
    if (node == NULL ||
        (node->schema->kind != JUCONF_NODE_OBJECT &&
         node->schema->kind != JUCONF_NODE_MAP &&
         node->schema->kind != JUCONF_NODE_LIST)) {
        return NULL;
    }
    for (const juconf_tree_node *child = node->children;
         child != NULL;
         child = child->next) {
        if (index == 0) {
            return child->name;
        }
        --index;
    }
    return NULL;
}

const char *
juconf_tree_identity_leaf_at(
    const juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result)
{
    juconf_tree_node *node;

    if (result != NULL) {
        *result = NULL;
    }
    if (tree == NULL || path == NULL) {
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INVALID_ARGUMENT,
                "tree and path are required",
                NULL);
        }
        return NULL;
    }
    node = juconf_tree_resolve_node(tree, path);
    if (node == NULL || node->schema->kind != JUCONF_NODE_LIST ||
        node->schema->identity_leaf == NULL) {
        if (result != NULL) {
            *result = juconf_tree_path_failure(
                path, "path does not name a named list");
        }
        return NULL;
    }
    return node->schema->identity_leaf;
}

/* Tree-owned internal interface declared above. */
bool
juconf_tree_internal_utf8_valid(const char *text, size_t length)
{
    size_t i = 0;

    while (i < length) {
        unsigned char first = (unsigned char)text[i];
        size_t remaining = length - i;

        if (first <= 0x7f) {
            ++i;
            continue;
        }
        if (first >= 0xc2 && first <= 0xdf) {
            if (remaining < 2 ||
                ((unsigned char)text[i + 1] & 0xc0) != 0x80) {
                return false;
            }
            i += 2;
            continue;
        }
        if (first >= 0xe0 && first <= 0xef) {
            unsigned char second;

            if (remaining < 3) {
                return false;
            }
            second = (unsigned char)text[i + 1];
            if ((second & 0xc0) != 0x80 ||
                ((unsigned char)text[i + 2] & 0xc0) != 0x80 ||
                (first == 0xe0 && second < 0xa0) ||
                (first == 0xed && second >= 0xa0)) {
                return false;
            }
            i += 3;
            continue;
        }
        if (first >= 0xf0 && first <= 0xf4) {
            unsigned char second;

            if (remaining < 4) {
                return false;
            }
            second = (unsigned char)text[i + 1];
            if ((second & 0xc0) != 0x80 ||
                ((unsigned char)text[i + 2] & 0xc0) != 0x80 ||
                ((unsigned char)text[i + 3] & 0xc0) != 0x80 ||
                (first == 0xf0 && second < 0x90) ||
                (first == 0xf4 && second >= 0x90)) {
                return false;
            }
            i += 4;
            continue;
        }
        return false;
    }
    return true;
}

static juconf_value *
juconf_tree_internal_value_copy(const juconf_value *source)
{
    juconf_value *copy;

    if (source == NULL) {
        return NULL;
    }
    copy = calloc(1, sizeof(*copy));
    if (copy == NULL) {
        return NULL;
    }
    copy->type = source->type;
    copy->length = source->length;
    if (source->type == JUCONF_LEAF_STRING ||
        source->type == JUCONF_LEAF_ENUM) {
        copy->text =
            juconf_string_copy(source->text, source->length);
        if (copy->text == NULL) {
            free(copy);
            return NULL;
        }
    } else {
        copy->data = source->data;
    }
    return copy;
}

static juconf_tree_node *
juconf_tree_internal_node_copy(const juconf_tree_node *source)
{
    juconf_tree_node *first = NULL;
    juconf_tree_node **tail = &first;

    while (source != NULL) {
        juconf_tree_node *copy =
            juconf_tree_node_new(source->schema, source->name);

        if (copy == NULL) {
            juconf_tree_node_destroy(first);
            return NULL;
        }
        if (source->value != NULL) {
            copy->value =
                juconf_tree_internal_value_copy(source->value);
            if (copy->value == NULL) {
                juconf_tree_node_destroy(copy);
                juconf_tree_node_destroy(first);
                return NULL;
            }
        }
        copy->children =
            juconf_tree_internal_node_copy(source->children);
        if (source->children != NULL && copy->children == NULL) {
            juconf_tree_node_destroy(copy);
            juconf_tree_node_destroy(first);
            return NULL;
        }
        *tail = copy;
        tail = &copy->next;
        copy->list_item = source->list_item;
        copy->identity_leaf = source->identity_leaf;
        source = source->next;
    }
    return first;
}

juconf_tree *
juconf_tree_internal_copy(const juconf_tree *source)
{
    juconf_tree *copy;

    if (source == NULL) {
        return NULL;
    }
    copy = calloc(1, sizeof(*copy));
    if (copy == NULL) {
        return NULL;
    }
    copy->schema = source->schema;
    copy->root = juconf_tree_internal_node_copy(source->root);
    if (copy->root == NULL) {
        free(copy);
        return NULL;
    }
    return copy;
}

void
juconf_tree_internal_commit(
    juconf_tree *destination,
    juconf_tree *working)
{
    juconf_tree_node_destroy(destination->root);
    destination->root = working->root;
    working->root = NULL;
    juconf_tree_destroy(working);
}

const juconf_node_desc *
juconf_tree_internal_node_schema(const juconf_tree_node *node)
{
    return node == NULL ? NULL : node->schema;
}

static void
juconf_tree_internal_error(
    juconf_result **result,
    juconf_status status,
    const char *message,
    const juconf_path *path)
{
    if (result != NULL) {
        *result = juconf_result_new(
            status,
            message,
            path == NULL ? NULL : path->text);
    }
}

juconf_tree_node *
juconf_tree_internal_resolve_or_create(
    juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result)
{
    juconf_tree_node *node;

    if (tree == NULL || path == NULL || tree->root == NULL) {
        juconf_tree_internal_error(
            result,
            JUCONF_STATUS_INVALID_ARGUMENT,
            "tree and path are required",
            path);
        return NULL;
    }
    node = tree->root;
    for (size_t i = 0; i < path->segment_count; ++i) {
        const char *segment = path->segments[i];
        juconf_node_kind kind = node->schema->kind;
        juconf_tree_node *child;

        if (kind == JUCONF_NODE_OBJECT) {
            const juconf_node_desc *schema =
                juconf_schema_child_named(node->schema, segment);

            if (schema == NULL) {
                juconf_tree_internal_error(
                    result,
                    JUCONF_STATUS_INVALID_PATH,
                    "path does not match an object child",
                    path);
                return NULL;
            }
            child = juconf_tree_node_child(node, segment);
            if (child == NULL) {
                child = juconf_tree_node_new(schema, segment);
                if (child == NULL) {
                    juconf_tree_internal_error(
                        result,
                        JUCONF_STATUS_INTERNAL_ERROR,
                        "out of memory",
                        path);
                    return NULL;
                }
                juconf_tree_node_attach(node, child);
            }
        } else if (kind == JUCONF_NODE_MAP) {
            size_t segment_length = strlen(segment);

            if (!juconf_tree_internal_utf8_valid(
                    segment, segment_length)) {
                juconf_tree_internal_error(
                    result,
                    JUCONF_STATUS_INVALID_VALUE,
                    "map key is not valid UTF-8",
                    path);
                return NULL;
            }
            child = juconf_tree_node_child(node, segment);
            if (child == NULL) {
                child = juconf_tree_node_new(
                    node->schema->dynamic_child, segment);
                if (child == NULL) {
                    juconf_tree_internal_error(
                        result,
                        JUCONF_STATUS_INTERNAL_ERROR,
                        "out of memory",
                        path);
                    return NULL;
                }
                juconf_tree_node_attach(node, child);
            }
        } else if (kind == JUCONF_NODE_LIST) {
            size_t segment_length = strlen(segment);

            if (!juconf_tree_internal_utf8_valid(
                    segment, segment_length)) {
                juconf_tree_internal_error(
                    result,
                    JUCONF_STATUS_INVALID_VALUE,
                    "named-list identity is not valid UTF-8",
                    path);
                return NULL;
            }
            child = juconf_tree_node_child(node, segment);
            if (child == NULL) {
                const juconf_node_desc *identity_schema =
                    juconf_schema_child_named(
                        node->schema->list_item,
                        node->schema->identity_leaf);
                juconf_tree_node *identity;

                child = juconf_tree_node_new(
                    node->schema->list_item, segment);
                if (child == NULL) {
                    juconf_tree_internal_error(
                        result,
                        JUCONF_STATUS_INTERNAL_ERROR,
                        "out of memory",
                        path);
                    return NULL;
                }
                identity = juconf_tree_node_new(
                    identity_schema, identity_schema->name);
                if (identity == NULL) {
                    juconf_tree_node_destroy(child);
                    juconf_tree_internal_error(
                        result,
                        JUCONF_STATUS_INTERNAL_ERROR,
                        "out of memory",
                        path);
                    return NULL;
                }
                child->list_item = true;
                identity->identity_leaf = true;
                if (!juconf_tree_internal_set_string(
                        identity, segment, segment_length)) {
                    juconf_tree_node_destroy(identity);
                    juconf_tree_node_destroy(child);
                    juconf_tree_internal_error(
                        result,
                        JUCONF_STATUS_INTERNAL_ERROR,
                        "out of memory",
                        path);
                    return NULL;
                }
                juconf_tree_node_attach(child, identity);
                juconf_tree_node_attach(node, child);
            }
        } else {
            juconf_tree_internal_error(
                result,
                JUCONF_STATUS_INVALID_PATH,
                "path traverses through a leaf",
                path);
            return NULL;
        }
        node = child;
    }
    return node;
}

bool
juconf_tree_internal_set_string(
    juconf_tree_node *node,
    const char *value,
    size_t length)
{
    juconf_value *replacement = calloc(1, sizeof(*replacement));

    if (replacement == NULL) {
        return false;
    }
    replacement->type = node->schema->leaf_type;
    replacement->text = juconf_string_copy(value, length);
    if (replacement->text == NULL) {
        free(replacement);
        return false;
    }
    replacement->length = length;
    if (node->value != NULL) {
        free(node->value->text);
        free(node->value);
    }
    node->value = replacement;
    return true;
}

juconf_tree_node *
juconf_tree_internal_find_list_item(
    juconf_tree_node *list,
    const char *identity,
    size_t identity_length)
{
    if (list == NULL || identity == NULL ||
        list->schema->kind != JUCONF_NODE_LIST) {
        return NULL;
    }
    for (juconf_tree_node *item = list->children;
         item != NULL;
         item = item->next) {
        if (item->name != NULL &&
            strlen(item->name) == identity_length &&
            memcmp(item->name, identity, identity_length) == 0) {
            return item;
        }
    }
    return NULL;
}

static juconf_tree_node *
juconf_tree_internal_list_item_new(
    const juconf_node_desc *schema,
    const char *name,
    size_t name_length)
{
    juconf_tree_node *node = calloc(1, sizeof(*node));

    if (node == NULL) {
        return NULL;
    }
    node->schema = schema;
    node->name = juconf_string_copy(name, name_length);
    if (node->name == NULL) {
        free(node);
        return NULL;
    }
    return node;
}

juconf_tree_node *
juconf_tree_internal_append_list_item(
    juconf_tree_node *list,
    const char *identity,
    size_t identity_length,
    juconf_result **result)
{
    const juconf_node_desc *identity_schema;
    juconf_tree_node *item;
    juconf_tree_node *identity_node;

    identity_schema = juconf_schema_child_named(
        list->schema->list_item, list->schema->identity_leaf);
    item = juconf_tree_internal_list_item_new(
        list->schema->list_item, identity, identity_length);
    if (item == NULL) {
        juconf_tree_internal_error(
            result,
            JUCONF_STATUS_INTERNAL_ERROR,
            "out of memory",
            NULL);
        return NULL;
    }
    identity_node = juconf_tree_node_new(
        identity_schema, identity_schema->name);
    if (identity_node == NULL) {
        juconf_tree_node_destroy(item);
        juconf_tree_internal_error(
            result,
            JUCONF_STATUS_INTERNAL_ERROR,
            "out of memory",
            NULL);
        return NULL;
    }
    if (!juconf_tree_internal_set_string(
            identity_node, identity, identity_length)) {
        juconf_tree_node_destroy(identity_node);
        juconf_tree_node_destroy(item);
        juconf_tree_internal_error(
            result,
            JUCONF_STATUS_INTERNAL_ERROR,
            "out of memory",
            NULL);
        return NULL;
    }
    item->list_item = true;
    identity_node->identity_leaf = true;
    juconf_tree_node_attach(item, identity_node);
    juconf_tree_node_attach(list, item);
    return item;
}

bool
juconf_tree_internal_reidentify_list_item(
    juconf_tree_node *item,
    const char *new_identity,
    size_t new_identity_length)
{
    char *new_name;
    juconf_tree_node *identity_node = NULL;

    if (item == NULL || !item->list_item ||
        new_identity == NULL) {
        return false;
    }
    for (juconf_tree_node *child = item->children;
         child != NULL;
         child = child->next) {
        if (child->identity_leaf) {
            identity_node = child;
            break;
        }
    }
    if (identity_node == NULL) {
        return false;
    }
    new_name = juconf_string_copy(
        new_identity, new_identity_length);
    if (new_name == NULL) {
        return false;
    }
    if (!juconf_tree_internal_set_string(
            identity_node, new_identity, new_identity_length)) {
        free(new_name);
        return false;
    }
    free(item->name);
    item->name = new_name;
    return true;
}

bool
juconf_tree_internal_identity_accepts_text(
    const juconf_tree_node *node,
    const char *text,
    size_t length)
{
    size_t existing_length = 0;
    const char *existing;

    if (node == NULL || !node->identity_leaf) {
        return true;
    }
    if (node->value == NULL) {
        return true;
    }
    existing = juconf_value_as_string(
        node->value, &existing_length);
    return existing != NULL &&
           existing_length == length &&
           memcmp(existing, text, length) == 0;
}

bool
juconf_tree_internal_set_int64(
    juconf_tree_node *node,
    int64_t value)
{
    juconf_value *replacement = calloc(1, sizeof(*replacement));

    if (replacement == NULL) {
        return false;
    }
    replacement->type = JUCONF_LEAF_INT64;
    replacement->data.int64_value = value;
    if (node->value != NULL) {
        free(node->value->text);
        free(node->value);
    }
    node->value = replacement;
    return true;
}

bool
juconf_tree_internal_set_uint64(
    juconf_tree_node *node,
    uint64_t value)
{
    juconf_value *replacement = calloc(1, sizeof(*replacement));

    if (replacement == NULL) {
        return false;
    }
    replacement->type = JUCONF_LEAF_UINT64;
    replacement->data.uint64_value = value;
    if (node->value != NULL) {
        free(node->value->text);
        free(node->value);
    }
    node->value = replacement;
    return true;
}

bool
juconf_tree_internal_set_double(
    juconf_tree_node *node,
    double value)
{
    juconf_value *replacement = calloc(1, sizeof(*replacement));

    if (replacement == NULL) {
        return false;
    }
    replacement->type = JUCONF_LEAF_DOUBLE;
    replacement->data.double_value = value;
    if (node->value != NULL) {
        free(node->value->text);
        free(node->value);
    }
    node->value = replacement;
    return true;
}

bool
juconf_tree_internal_set_bool(
    juconf_tree_node *node,
    bool value)
{
    juconf_value *replacement = calloc(1, sizeof(*replacement));

    if (replacement == NULL) {
        return false;
    }
    replacement->type = JUCONF_LEAF_BOOL;
    replacement->data.bool_value = value;
    if (node->value != NULL) {
        free(node->value->text);
        free(node->value);
    }
    node->value = replacement;
    return true;
}

bool
juconf_tree_internal_delete_node(
    juconf_tree *tree,
    const juconf_path *path,
    juconf_result **result)
{
    juconf_tree_node *parent = NULL;
    juconf_tree_node *node;

    if (path->segment_count == 0) {
        juconf_tree_internal_error(
            result,
            JUCONF_STATUS_INVALID_PATH,
            "cannot delete the tree root",
            path);
        return false;
    }
    node = tree->root;
    for (size_t i = 0; i < path->segment_count; ++i) {
        const char *segment = path->segments[i];
        juconf_tree_node *child = NULL;

        parent = node;
        if (parent->schema->kind == JUCONF_NODE_OBJECT ||
            parent->schema->kind == JUCONF_NODE_MAP) {
            child = juconf_tree_node_child(parent, segment);
        } else if (parent->schema->kind == JUCONF_NODE_LIST) {
            child = juconf_tree_internal_find_list_item(
                parent, segment, strlen(segment));
        }
        if (child == NULL) {
            juconf_tree_internal_error(
                result,
                JUCONF_STATUS_INVALID_PATH,
                "delete path does not exist",
                path);
            return false;
        }
        node = child;
    }
    if (node->identity_leaf) {
        juconf_tree_internal_error(
            result,
            JUCONF_STATUS_INVALID_PATH,
            "delete the named-list item instead of its identity leaf",
            path);
        return false;
    }
    {
        juconf_tree_node **position = &parent->children;

        while (*position != node) {
            position = &(*position)->next;
        }
        *position = node->next;
        node->next = NULL;
        juconf_tree_node_destroy(node);
    }
    return true;
}

#endif

#endif
