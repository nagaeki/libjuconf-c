#include <juconf/juconf.h>

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(condition)                                                   \
    do {                                                                   \
        if (!(condition)) {                                                \
            fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__,        \
                    __LINE__, #condition);                                 \
            ++failures;                                                    \
        }                                                                  \
    } while (0)

static const juconf_node_desc host_desc = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_node_desc),
    "host",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING
};

static const juconf_node_desc server_children[] = {host_desc};

static const juconf_node_desc server_desc = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_node_desc),
    "server",
    JUCONF_NODE_OBJECT,
    server_children,
    sizeof(server_children) / sizeof(server_children[0]),
    NULL,
    NULL,
    NULL,
    0
};

static const juconf_node_desc plugin_desc = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_node_desc),
    "plugin",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING
};

static const juconf_node_desc root_children[] = {
    server_desc,
    plugin_desc
};

static const juconf_node_desc root_desc = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_node_desc),
    "root",
    JUCONF_NODE_OBJECT,
    root_children,
    sizeof(root_children) / sizeof(root_children[0]),
    NULL,
    NULL,
    NULL,
    0
};

static const juconf_schema_desc config_schema = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_schema_desc),
    "test.application",
    7,
    &root_desc
};

static void
test_declare_decode_and_inspect(void)
{
    static const char document[] =
        "{\n"
        "  \"plugin\": \"enabled\",\n"
        "  \"server\": {\"host\": \"api.local\"}\n"
        "}\n";
    juconf_schema_desc schema_before = config_schema;
    juconf_result *result = NULL;
    juconf_result *validation;
    juconf_tree *tree;
    juconf_path *root_path;
    juconf_path *host_path;
    const juconf_value *value;
    size_t value_length = 0;

    validation = juconf_schema_validate(&config_schema);
    CHECK(validation != NULL);
    CHECK(juconf_result_status(validation) == JUCONF_STATUS_OK);
    juconf_result_destroy(validation);

    tree = juconf_tree_from_json(
        &config_schema, document, strlen(document), &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    CHECK(juconf_tree_schema(tree) == &config_schema);
    CHECK(strcmp(juconf_tree_schema(tree)->identifier, "test.application") ==
          0);
    CHECK(juconf_tree_schema(tree)->configuration_schema_version == 7);

    root_path = juconf_path_create("", 0, &result);
    CHECK(root_path != NULL);
    CHECK(result == NULL);
    CHECK(strcmp(juconf_path_text(root_path), "/") == 0);
    CHECK(juconf_tree_kind_at(tree, root_path, &result) ==
          JUCONF_NODE_OBJECT);
    CHECK(result == NULL);
    CHECK(juconf_tree_child_count(tree, root_path, &result) == 2);
    CHECK(result == NULL);
    CHECK(strcmp(juconf_tree_child_name_at(tree, root_path, 0), "server") ==
          0);
    CHECK(strcmp(juconf_tree_child_name_at(tree, root_path, 1), "plugin") ==
          0);
    CHECK(juconf_tree_child_name_at(tree, root_path, 2) == NULL);

    host_path =
        juconf_path_create("/server/host", strlen("/server/host"), &result);
    CHECK(host_path != NULL);
    CHECK(result == NULL);
    CHECK(juconf_tree_contains(tree, host_path));
    CHECK(juconf_tree_kind_at(tree, host_path, &result) ==
          JUCONF_NODE_LEAF);
    CHECK(result == NULL);
    CHECK(juconf_tree_leaf_type_at(tree, host_path, &result) ==
          JUCONF_LEAF_STRING);
    CHECK(result == NULL);
    value = juconf_tree_get(tree, host_path, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_type(value) == JUCONF_LEAF_STRING);
    CHECK(strcmp(juconf_value_as_string(value, &value_length),
                 "api.local") == 0);
    CHECK(value_length == strlen("api.local"));
    CHECK(memcmp(&config_schema, &schema_before, sizeof(config_schema)) == 0);

    juconf_path_destroy(host_path);
    juconf_path_destroy(root_path);
    juconf_tree_destroy(tree);
}

static void
expect_json_failure(
    const char *document,
    size_t length,
    juconf_status expected_status,
    const char *expected_path)
{
    juconf_result *result = NULL;
    juconf_tree *tree =
        juconf_tree_from_json(&config_schema, document, length, &result);

    CHECK(tree == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == expected_status);
    CHECK(juconf_result_message(result) != NULL);
    if (expected_path != NULL) {
        CHECK(juconf_result_path(result) != NULL);
        if (juconf_result_path(result) != NULL) {
            CHECK(strcmp(juconf_result_path(result), expected_path) == 0);
        }
    }
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
}

static void
test_strict_json_decoding(void)
{
    static const char invalid_utf8[] = {
        '{', '"', 'p', 'l', 'u', 'g', 'i', 'n', '"', ':',
        '"', (char)0xff, '"', '}'
    };
    static const char trailing_whitespace[] = "{}\n\t ";
    juconf_result *result = NULL;
    juconf_tree *tree;

    expect_json_failure(
        "{", 1, JUCONF_STATUS_INVALID_JSON, NULL);
    expect_json_failure(
        "{\"server\":}", strlen("{\"server\":}"),
        JUCONF_STATUS_INVALID_JSON, NULL);
    expect_json_failure(
        "{} {}", strlen("{} {}"),
        JUCONF_STATUS_INVALID_JSON, NULL);
    expect_json_failure(
        invalid_utf8, sizeof(invalid_utf8),
        JUCONF_STATUS_INVALID_JSON, NULL);
    expect_json_failure(
        "{\"plugin\":\"one\",\"plugin\":\"two\"}",
        strlen("{\"plugin\":\"one\",\"plugin\":\"two\"}"),
        JUCONF_STATUS_INVALID_JSON,
        NULL);
    expect_json_failure(
        "{\"server\":{\"host\":\"first\",\"host\":\"second\"}}",
        strlen("{\"server\":{\"host\":\"first\",\"host\":\"second\"}}"),
        JUCONF_STATUS_INVALID_JSON,
        NULL);
    expect_json_failure(
        "{\"server\":{\"host\":\"first\",\"h\\u006fst\":\"second\"}}",
        strlen(
            "{\"server\":{\"host\":\"first\",\"h\\u006fst\":\"second\"}}"),
        JUCONF_STATUS_INVALID_JSON,
        NULL);
    expect_json_failure(
        "{\"plugin\":[{\"field\":\"first\",\"field\":\"second\"}]}",
        strlen(
            "{\"plugin\":[{\"field\":\"first\",\"field\":\"second\"}]}"),
        JUCONF_STATUS_INVALID_JSON,
        NULL);
    expect_json_failure(
        "{\"bad\\u0000key\":\"value\"}",
        strlen("{\"bad\\u0000key\":\"value\"}"),
        JUCONF_STATUS_INVALID_VALUE,
        NULL);

    expect_json_failure(
        "{\"unexpected\":\"value\"}",
        strlen("{\"unexpected\":\"value\"}"),
        JUCONF_STATUS_UNKNOWN_FIELD,
        "/unexpected");
    expect_json_failure(
        "{\"server\":{\"host\":\"ok\",\"extra\":\"value\"}}",
        strlen("{\"server\":{\"host\":\"ok\",\"extra\":\"value\"}}"),
        JUCONF_STATUS_UNKNOWN_FIELD,
        "/server/extra");
    expect_json_failure(
        "{\"bad/key%\":\"value\"}",
        strlen("{\"bad/key%\":\"value\"}"),
        JUCONF_STATUS_UNKNOWN_FIELD,
        "/bad%2Fkey%25");
    expect_json_failure(
        "{\"bad\\nkey\":\"value\"}",
        strlen("{\"bad\\nkey\":\"value\"}"),
        JUCONF_STATUS_UNKNOWN_FIELD,
        "/bad%0Akey");

    expect_json_failure(
        "[]", strlen("[]"), JUCONF_STATUS_INVALID_VALUE, "/");
    expect_json_failure(
        "{\"server\":\"not-an-object\"}",
        strlen("{\"server\":\"not-an-object\"}"),
        JUCONF_STATUS_INVALID_VALUE,
        "/server");
    expect_json_failure(
        "{\"plugin\":[\"not-a-string\"]}",
        strlen("{\"plugin\":[\"not-a-string\"]}"),
        JUCONF_STATUS_INVALID_VALUE,
        "/plugin");
    expect_json_failure(
        "{\"server\":{\"host\":42}}",
        strlen("{\"server\":{\"host\":42}}"),
        JUCONF_STATUS_INVALID_VALUE,
        "/server/host");
    expect_json_failure(
        "{\"server\":{\"host\":true}}",
        strlen("{\"server\":{\"host\":true}}"),
        JUCONF_STATUS_INVALID_VALUE,
        "/server/host");
    expect_json_failure(
        "{\"server\":{\"host\":null}}",
        strlen("{\"server\":{\"host\":null}}"),
        JUCONF_STATUS_INVALID_VALUE,
        "/server/host");
    expect_json_failure(
        "{\"server\":{\"host\":{\"value\":\"x\"}}}",
        strlen("{\"server\":{\"host\":{\"value\":\"x\"}}}"),
        JUCONF_STATUS_INVALID_VALUE,
        "/server/host");

    tree = juconf_tree_from_json(
        &config_schema,
        trailing_whitespace,
        sizeof(trailing_whitespace) - 1,
        &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
}

static void
test_path_normalization_and_errors(void)
{
    static const char *const normalized_segments[] = {
        "odd/name%\n"
    };
    static const char raw_control_path[] = "/line\nbreak";
    juconf_result *result = NULL;
    juconf_path *path;

    path = juconf_path_create("/", 1, &result);
    CHECK(path != NULL);
    CHECK(result == NULL);
    CHECK(strcmp(juconf_path_text(path), "/") == 0);
    CHECK(juconf_path_segment_count(path) == 0);
    CHECK(juconf_path_segment(path, 0) == NULL);
    juconf_path_destroy(path);

    path = juconf_path_from_segments(NULL, 0, &result);
    CHECK(path != NULL);
    CHECK(result == NULL);
    CHECK(strcmp(juconf_path_text(path), "/") == 0);
    juconf_path_destroy(path);

    path = juconf_path_create(
        "/odd%2fname%25%0a",
        strlen("/odd%2fname%25%0a"),
        &result);
    CHECK(path != NULL);
    CHECK(result == NULL);
    CHECK(strcmp(juconf_path_text(path), "/odd%2Fname%25%0A") == 0);
    CHECK(juconf_path_segment_count(path) == 1);
    CHECK(strcmp(juconf_path_segment(path, 0), "odd/name%\n") == 0);
    juconf_path_destroy(path);

    path = juconf_path_from_segments(
        normalized_segments, 1, &result);
    CHECK(path != NULL);
    CHECK(result == NULL);
    CHECK(strcmp(juconf_path_text(path), "/odd%2Fname%25%0A") == 0);
    juconf_path_destroy(path);

    path = juconf_path_create(
        raw_control_path,
        sizeof(raw_control_path) - 1,
        &result);
    CHECK(path != NULL);
    CHECK(result == NULL);
    CHECK(strcmp(juconf_path_text(path), "/line%0Abreak") == 0);
    juconf_path_destroy(path);

    path = juconf_path_create(
        "server/host", strlen("server/host"), &result);
    CHECK(path == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_PATH);
    juconf_result_destroy(result);

    result = NULL;
    path = juconf_path_create(
        "/server/", strlen("/server/"), &result);
    CHECK(path == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_PATH);
    juconf_result_destroy(result);

    result = NULL;
    path = juconf_path_create(
        "/server//host", strlen("/server//host"), &result);
    CHECK(path == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_PATH);
    juconf_result_destroy(result);

    result = NULL;
    path = juconf_path_create(
        "/bad%2", strlen("/bad%2"), &result);
    CHECK(path == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_PATH);
    juconf_result_destroy(result);

    result = NULL;
    path = juconf_path_create(
        "/bad%zz", strlen("/bad%zz"), &result);
    CHECK(path == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_PATH);
    juconf_result_destroy(result);

    result = NULL;
    path = juconf_path_create(
        "/bad%00", strlen("/bad%00"), &result);
    CHECK(path == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_PATH);
    juconf_result_destroy(result);

    result = NULL;
    path = juconf_path_create(NULL, 0, &result);
    CHECK(path == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_ARGUMENT);
    juconf_result_destroy(result);
}

static void
test_tree_traversal_errors_and_borrowed_values(void)
{
    static const char document[] =
        "{\"plugin\":\"caf\\u00e9\\u0000x\","
        "\"server\":{\"host\":\"api.local\"}}";
    juconf_result *result = NULL;
    juconf_tree *tree = juconf_tree_from_json(
        &config_schema, document, strlen(document), &result);
    juconf_path *server_path;
    juconf_path *missing_path;
    juconf_path *plugin_path;
    const juconf_value *borrowed;
    const char *text;
    size_t length = 0;

    CHECK(tree != NULL);
    CHECK(result == NULL);
    server_path =
        juconf_path_create("/server", strlen("/server"), &result);
    missing_path = juconf_path_create(
        "/server/missing", strlen("/server/missing"), &result);
    plugin_path =
        juconf_path_create("/plugin", strlen("/plugin"), &result);
    CHECK(server_path != NULL);
    CHECK(missing_path != NULL);
    CHECK(plugin_path != NULL);
    CHECK(result == NULL);

    CHECK(!juconf_tree_contains(tree, missing_path));
    CHECK(juconf_tree_kind_at(tree, missing_path, &result) == 0);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_PATH);
    CHECK(strcmp(juconf_result_path(result), "/server/missing") == 0);
    juconf_result_destroy(result);

    result = NULL;
    CHECK(juconf_tree_get(tree, server_path, &result) == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_PATH);
    CHECK(strcmp(juconf_result_path(result), "/server") == 0);
    juconf_result_destroy(result);

    result = NULL;
    CHECK(juconf_tree_leaf_type_at(tree, server_path, &result) == 0);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_PATH);
    juconf_result_destroy(result);

    result = NULL;
    CHECK(juconf_tree_child_count(tree, plugin_path, &result) == 0);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_PATH);
    juconf_result_destroy(result);

    CHECK(juconf_tree_child_count(tree, missing_path, NULL) == 0);
    CHECK(juconf_tree_child_name_at(tree, missing_path, 0) == NULL);
    CHECK(juconf_tree_child_name_at(tree, server_path, 5) == NULL);
    CHECK(juconf_tree_child_name_at(NULL, NULL, 0) == NULL);

    borrowed = juconf_tree_get(tree, plugin_path, &result);
    CHECK(borrowed != NULL);
    CHECK(result == NULL);
    text = juconf_value_as_string(borrowed, &length);
    CHECK(text != NULL);
    CHECK(length == 7);
    if (text != NULL) {
        CHECK(memcmp(text, "caf\xc3\xa9\0x", 7) == 0);
    }

    juconf_path_destroy(plugin_path);
    juconf_path_destroy(missing_path);
    juconf_path_destroy(server_path);
    juconf_tree_destroy(tree);
}

static void
expect_schema_status(
    const juconf_schema_desc *schema,
    juconf_status expected_status)
{
    juconf_result *result = juconf_schema_validate(schema);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == expected_status);
    CHECK(juconf_result_message(result) != NULL);
    juconf_result_destroy(result);
}

static void
test_schema_validation_rejects_invalid_descriptors(void)
{
    juconf_node_desc child = host_desc;
    juconf_node_desc leaf = host_desc;
    juconf_node_desc root = root_desc;
    juconf_schema_desc schema = config_schema;
    juconf_node_desc duplicate_children[2];
    juconf_node_desc nodes[2];
    juconf_node_desc parent;
    juconf_tree *tree;
    juconf_result *result = NULL;

    expect_schema_status(NULL, JUCONF_STATUS_INVALID_ARGUMENT);

    schema = config_schema;
    schema.abi_version = 99;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_ARGUMENT);

    schema = config_schema;
    schema.struct_size = sizeof(juconf_schema_desc) - 1;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_ARGUMENT);

    schema = config_schema;
    schema.root = NULL;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_ARGUMENT);

    schema = config_schema;
    schema.identifier = "";
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_SCHEMA);

    leaf = host_desc;
    leaf.abi_version = 99;
    root = root_desc;
    root.children = &leaf;
    root.child_count = 1;
    schema = config_schema;
    schema.root = &root;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_ARGUMENT);

    leaf = host_desc;
    leaf.struct_size = sizeof(juconf_node_desc) - 1;
    root = root_desc;
    root.children = &leaf;
    root.child_count = 1;
    schema.root = &root;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_ARGUMENT);

    leaf = host_desc;
    leaf.name = "";
    root = root_desc;
    root.children = &leaf;
    root.child_count = 1;
    schema.root = &root;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_SCHEMA);

    leaf = host_desc;
    leaf.name = "bad/name";
    root.children = &leaf;
    root.child_count = 1;
    schema.root = &root;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_SCHEMA);

    leaf = host_desc;
    leaf.name = NULL;
    root.children = &leaf;
    root.child_count = 1;
    schema.root = &root;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_SCHEMA);

    duplicate_children[0] = host_desc;
    duplicate_children[1] = host_desc;
    root = root_desc;
    root.children = duplicate_children;
    root.child_count = 2;
    schema.root = &root;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_SCHEMA);

    duplicate_children[1].name = NULL;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_SCHEMA);

    leaf = host_desc;
    leaf.kind = JUCONF_NODE_MAP;
    root.children = &leaf;
    root.child_count = 1;
    schema.root = &root;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_SCHEMA);

    leaf = host_desc;
    leaf.leaf_type = JUCONF_LEAF_INT64;
    root.children = &leaf;
    root.child_count = 1;
    schema.root = &root;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_SCHEMA);

    leaf = host_desc;
    leaf.children = &host_desc;
    leaf.child_count = 1;
    root.children = &leaf;
    root.child_count = 1;
    schema.root = &root;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_SCHEMA);

    child = server_desc;
    child.leaf_type = JUCONF_LEAF_STRING;
    root.children = &child;
    root.child_count = 1;
    schema.root = &root;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_SCHEMA);

    root = host_desc;
    schema.root = &root;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_SCHEMA);

    nodes[0] = host_desc;
    nodes[0].children = &nodes[0];
    nodes[0].child_count = 1;
    nodes[1] = root_desc;
    nodes[1].children = nodes;
    nodes[1].child_count = 1;
    schema.root = &nodes[1];
    {
        juconf_node_desc before = nodes[0];
        expect_schema_status(&schema, JUCONF_STATUS_INVALID_SCHEMA);
        CHECK(memcmp(&nodes[0], &before, sizeof(before)) == 0);
    }

    parent = root_desc;
    parent.kind = JUCONF_NODE_LIST;
    schema.root = &parent;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_SCHEMA);

    schema = config_schema;
    schema.root = &parent;
    tree = juconf_tree_from_json(&schema, "{}", 2, &result);
    CHECK(tree == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_SCHEMA);
    juconf_result_destroy(result);

    result = NULL;
    tree = juconf_tree_from_json(NULL, "{}", 2, &result);
    CHECK(tree == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_ARGUMENT);
    juconf_result_destroy(result);

    result = NULL;
    tree = juconf_tree_from_json(&config_schema, NULL, 0, &result);
    CHECK(tree == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_ARGUMENT);
    juconf_result_destroy(result);

    schema = config_schema;
    tree = juconf_tree_from_json(&schema, "{}", 2, NULL);
    CHECK(tree != NULL);
    juconf_tree_destroy(tree);
}

int
main(void)
{
    test_declare_decode_and_inspect();
    test_strict_json_decoding();
    test_path_normalization_and_errors();
    test_tree_traversal_errors_and_borrowed_values();
    test_schema_validation_rejects_invalid_descriptors();
    if (failures != 0) {
        fprintf(stderr, "%d test check(s) failed\n", failures);
        return 1;
    }
    return 0;
}
