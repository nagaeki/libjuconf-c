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

#if defined(JUCONF_TREE_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)
#include <json-c/json.h>
#include <limits.h>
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
};

typedef struct juconf_tree_node {
    const juconf_node_desc *schema;
    char *name;
    juconf_value *value;
    struct juconf_tree_node *children;
    struct juconf_tree_node *next;
} juconf_tree_node;

struct juconf_tree {
    const juconf_schema_desc *schema;
    juconf_tree_node *root;
};

typedef struct juconf_path_builder {
    const char **segments;
    size_t count;
    size_t capacity;
} juconf_path_builder;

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
    if (value == NULL || value->type != JUCONF_LEAF_STRING) {
        return NULL;
    }
    if (length != NULL) {
        *length = value->length;
    }
    return value->text;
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
juconf_tree_node_append(
    juconf_tree_node *parent,
    juconf_tree_node *child)
{
    juconf_tree_node **position = &parent->children;
    while (*position != NULL) {
        position = &(*position)->next;
    }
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
    juconf_result **result);

static bool
juconf_tree_restore_object(
    juconf_tree_node *node,
    json_object *object,
    juconf_path_builder *builder,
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
        juconf_tree_node_append(node, child_node);
        if (!juconf_tree_restore_node(
                child_node, child_object, builder, result)) {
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
    juconf_result **result)
{
    if (node->schema->kind == JUCONF_NODE_OBJECT) {
        return juconf_tree_restore_object(
            node, object, builder, result);
    }
    if (node->schema->kind == JUCONF_NODE_LEAF) {
        const char *text;
        int text_length;
        juconf_value *value;

        if (object == NULL || !json_object_is_type(object, json_type_string)) {
            return juconf_tree_decode_error(
                JUCONF_STATUS_INVALID_VALUE,
                "configuration leaf has the wrong storage type",
                builder,
                result);
        }
        text = json_object_get_string(object);
        text_length = json_object_get_string_len(object);
        if (text == NULL || text_length < 0) {
            return juconf_tree_decode_error(
                JUCONF_STATUS_INVALID_VALUE,
                "configuration leaf string is invalid",
                builder,
                result);
        }
        value = calloc(1, sizeof(*value));
        if (value == NULL) {
            return juconf_tree_decode_error(
                JUCONF_STATUS_INTERNAL_ERROR,
                "out of memory",
                builder,
                result);
        }
        value->type = node->schema->leaf_type;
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

static juconf_json_scan_status
juconf_json_scan_value(
    const char **cursor,
    const char *end);

static juconf_json_scan_status
juconf_json_scan_object(
    const char **cursor,
    const char *end)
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

        juconf_json_skip_whitespace(&current, end);
        if (current >= end || *current != ':') {
            status = JUCONF_JSON_SCAN_INVALID_SYNTAX;
            break;
        }
        ++current;
        juconf_json_skip_whitespace(&current, end);
        status = juconf_json_scan_value(&current, end);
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
    const char *end)
{
    const char *current = *cursor + 1;

    juconf_json_skip_whitespace(&current, end);
    if (current < end && *current == ']') {
        *cursor = current + 1;
        return JUCONF_JSON_SCAN_OK;
    }
    for (;;) {
        juconf_json_scan_status status =
            juconf_json_scan_value(&current, end);
        if (status != JUCONF_JSON_SCAN_OK) {
            return status;
        }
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
    const char *end)
{
    const char *current = *cursor;
    if (current >= end) {
        return JUCONF_JSON_SCAN_INVALID_SYNTAX;
    }
    if (*current == '{') {
        return juconf_json_scan_object(cursor, end);
    }
    if (*current == '[') {
        return juconf_json_scan_array(cursor, end);
    }
    if (*current == '"') {
        return juconf_json_skip_string(cursor, end)
                   ? JUCONF_JSON_SCAN_OK
                   : JUCONF_JSON_SCAN_INVALID_SYNTAX;
    }
    while (current < end && *current != ' ' && *current != '\t' &&
           *current != '\r' && *current != '\n' &&
           *current != ',' && *current != ']' && *current != '}') {
        ++current;
    }
    if (current == *cursor) {
        return JUCONF_JSON_SCAN_INVALID_SYNTAX;
    }
    *cursor = current;
    return JUCONF_JSON_SCAN_OK;
}

static juconf_json_scan_status
juconf_json_check_duplicate_object_keys(
    const char *json,
    size_t length)
{
    const char *cursor;
    const char *end;
    juconf_json_scan_status status;

    if (json == NULL || length == 0) {
        return JUCONF_JSON_SCAN_INVALID_SYNTAX;
    }
    end = json + length;
    cursor = json;
    juconf_json_skip_whitespace(&cursor, end);
    status = juconf_json_scan_value(&cursor, end);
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
    json_tokener_set_flags(
        tokener, JSON_TOKENER_STRICT | JSON_TOKENER_VALIDATE_UTF8);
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
    scan_status = juconf_json_check_duplicate_object_keys(bytes, length);
    if (scan_status != JUCONF_JSON_SCAN_OK) {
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

    tree = calloc(1, sizeof(*tree));
    if (tree == NULL) {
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
        free(tree);
        json_object_put(parsed);
        if (result != NULL) {
            *result = juconf_result_new(
                JUCONF_STATUS_INTERNAL_ERROR, "out of memory", NULL);
        }
        return NULL;
    }
    tree->root = root;

    if (!juconf_tree_restore_node(root, parsed, &builder, result)) {
        free(builder.segments);
        juconf_tree_destroy(tree);
        json_object_put(parsed);
        return NULL;
    }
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
        if (node->schema->kind != JUCONF_NODE_OBJECT ||
            juconf_schema_child_named(node->schema, path->segments[i]) ==
                NULL) {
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
    if (node == NULL || node->schema->kind != JUCONF_NODE_OBJECT) {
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
    if (node == NULL || node->schema->kind != JUCONF_NODE_OBJECT) {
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
#endif

#endif
