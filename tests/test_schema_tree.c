#include <juconf/tree.h>

#include <locale.h>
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
    "host",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    NULL
};

static const juconf_node_desc server_children[] = {host_desc};

static const juconf_node_desc server_desc = {
    JUCONF_ABI_VERSION,
    "server",
    JUCONF_NODE_OBJECT,
    server_children,
    sizeof(server_children) / sizeof(server_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc plugin_desc = {
    JUCONF_ABI_VERSION,
    "plugin",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    NULL
};

static const juconf_node_desc root_children[] = {
    server_desc,
    plugin_desc
};

static const juconf_node_desc root_desc = {
    JUCONF_ABI_VERSION,
    "root",
    JUCONF_NODE_OBJECT,
    root_children,
    sizeof(root_children) / sizeof(root_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_schema_desc config_schema = {
    JUCONF_ABI_VERSION,
    "test.application",
    7,
    &root_desc,
    NULL,
    0
};

static const juconf_node_desc timeout_desc = {
    JUCONF_ABI_VERSION,
    "timeout",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_INT64,
    NULL
};

static const juconf_node_desc mtu_desc = {
    JUCONF_ABI_VERSION,
    "mtu",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_UINT64,
    NULL
};

static const juconf_node_desc ratio_desc = {
    JUCONF_ABI_VERSION,
    "ratio",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_DOUBLE,
    NULL
};

static const juconf_node_desc enabled_desc = {
    JUCONF_ABI_VERSION,
    "enabled",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_BOOL,
    NULL
};

static const juconf_node_desc family_desc = {
    JUCONF_ABI_VERSION,
    "family",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_ENUM,
    NULL
};

static const juconf_node_desc typed_root_children[] = {
    timeout_desc,
    mtu_desc,
    ratio_desc,
    enabled_desc,
    family_desc
};

static const juconf_node_desc typed_root_desc = {
    JUCONF_ABI_VERSION,
    "root",
    JUCONF_NODE_OBJECT,
    typed_root_children,
    sizeof(typed_root_children) / sizeof(typed_root_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_schema_desc typed_schema = {
    JUCONF_ABI_VERSION,
    "test.typed",
    8,
    &typed_root_desc,
    NULL,
    0
};

static const juconf_node_desc port_desc = {
    JUCONF_ABI_VERSION,
    "port",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_UINT64,
    NULL
};

static const juconf_node_desc server_item_children[] = {port_desc};

static const juconf_node_desc server_item_desc = {
    JUCONF_ABI_VERSION,
    "server",
    JUCONF_NODE_OBJECT,
    server_item_children,
    sizeof(server_item_children) / sizeof(server_item_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc servers_desc = {
    JUCONF_ABI_VERSION,
    "servers",
    JUCONF_NODE_MAP,
    NULL,
    0,
    &server_item_desc,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc map_root_children[] = {servers_desc};

static const juconf_node_desc map_root_desc = {
    JUCONF_ABI_VERSION,
    "root",
    JUCONF_NODE_OBJECT,
    map_root_children,
    sizeof(map_root_children) / sizeof(map_root_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_schema_desc map_schema = {
    JUCONF_ABI_VERSION,
    "test.map",
    9,
    &map_root_desc,
    NULL,
    0
};

static const juconf_node_desc plugin_name_desc = {
    JUCONF_ABI_VERSION,
    "name",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    NULL
};

static const juconf_node_desc plugin_port_desc = {
    JUCONF_ABI_VERSION,
    "port",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_UINT64,
    NULL
};

static const juconf_node_desc plugin_item_children[] = {
    plugin_name_desc,
    plugin_port_desc
};

static const juconf_node_desc plugin_item_desc = {
    JUCONF_ABI_VERSION,
    "plugin",
    JUCONF_NODE_OBJECT,
    plugin_item_children,
    sizeof(plugin_item_children) / sizeof(plugin_item_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc plugins_desc = {
    JUCONF_ABI_VERSION,
    "plugins",
    JUCONF_NODE_LIST,
    NULL,
    0,
    NULL,
    &plugin_item_desc,
    "name",
    0,
    NULL
};

static const juconf_node_desc list_root_children[] = {plugins_desc};

static const juconf_node_desc list_root_desc = {
    JUCONF_ABI_VERSION,
    "root",
    JUCONF_NODE_OBJECT,
    list_root_children,
    sizeof(list_root_children) / sizeof(list_root_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_schema_desc list_schema = {
    JUCONF_ABI_VERSION,
    "test.list",
    10,
    &list_root_desc,
    NULL,
    0
};

static void
test_int64_leaf_decode_and_accessor(void)
{
    static const char document[] = "{\"timeout\":-42}";
    juconf_result *result = NULL;
    juconf_tree *tree =
        juconf_tree_from_json(&typed_schema, document, strlen(document), &result);
    juconf_path *path =
        juconf_path_create("/timeout", strlen("/timeout"), &result);
    const juconf_value *value;

    CHECK(tree != NULL);
    CHECK(path != NULL);
    CHECK(result == NULL);
    CHECK(juconf_tree_leaf_type_at(tree, path, &result) ==
          JUCONF_LEAF_INT64);
    CHECK(result == NULL);
    value = juconf_tree_get(tree, path, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_type(value) == JUCONF_LEAF_INT64);
    CHECK(juconf_value_as_int64(value) == -42);
    CHECK(juconf_value_as_string(value, NULL) == NULL);

    juconf_path_destroy(path);
    juconf_tree_destroy(tree);

    tree = juconf_tree_from_json(
        &typed_schema, "{\"timeout\":\"42\"}", 16, &result);
    CHECK(tree == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_VALUE);
    CHECK(juconf_result_path(result) != NULL);
    if (juconf_result_path(result) != NULL) {
        CHECK(strcmp(juconf_result_path(result), "/timeout") == 0);
    }
    juconf_result_destroy(result);
}

static void
test_scalar_leaf_types_and_accessors(void)
{
    static const char document[] =
        "{\"timeout\":-42,\"mtu\":9000,\"ratio\":1.5,"
        "\"enabled\":true,\"family\":\"inet\"}";
    juconf_result *result = NULL;
    juconf_tree *tree =
        juconf_tree_from_json(&typed_schema, document, strlen(document), &result);
    juconf_path *path = NULL;
    const juconf_value *timeout_value;
    const juconf_value *mtu_value;
    const juconf_value *ratio_value;
    const juconf_value *enabled_value;
    const juconf_value *family_value;

    CHECK(tree != NULL);
    CHECK(result == NULL);

    path = juconf_path_create("/timeout", strlen("/timeout"), &result);
    timeout_value = juconf_tree_get(tree, path, &result);
    CHECK(timeout_value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_type(timeout_value) == JUCONF_LEAF_INT64);
    CHECK(juconf_value_as_int64(timeout_value) == -42);
    juconf_path_destroy(path);

    path = juconf_path_create("/mtu", strlen("/mtu"), &result);
    mtu_value = juconf_tree_get(tree, path, &result);
    CHECK(mtu_value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_type(mtu_value) == JUCONF_LEAF_UINT64);
    CHECK(juconf_value_as_uint64(mtu_value) == 9000);
    CHECK(juconf_value_as_int64(mtu_value) == 0);
    juconf_path_destroy(path);

    path = juconf_path_create("/ratio", strlen("/ratio"), &result);
    ratio_value = juconf_tree_get(tree, path, &result);
    CHECK(ratio_value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_type(ratio_value) == JUCONF_LEAF_DOUBLE);
    CHECK(juconf_value_as_double(ratio_value) == 1.5);
    CHECK(juconf_value_as_uint64(ratio_value) == 0);
    juconf_path_destroy(path);

    path = juconf_path_create("/enabled", strlen("/enabled"), &result);
    enabled_value = juconf_tree_get(tree, path, &result);
    CHECK(enabled_value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_type(enabled_value) == JUCONF_LEAF_BOOL);
    CHECK(juconf_value_as_bool(enabled_value));
    juconf_path_destroy(path);

    path = juconf_path_create("/family", strlen("/family"), &result);
    family_value = juconf_tree_get(tree, path, &result);
    CHECK(family_value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_type(family_value) == JUCONF_LEAF_ENUM);
    CHECK(strcmp(juconf_value_as_string(family_value, NULL), "inet") == 0);
    CHECK(!juconf_value_as_bool(family_value));
    juconf_path_destroy(path);

    CHECK(juconf_value_as_int64(timeout_value) == -42);
    CHECK(juconf_value_as_uint64(mtu_value) == 9000);
    CHECK(juconf_value_as_double(ratio_value) == 1.5);
    CHECK(juconf_value_as_bool(enabled_value));
    CHECK(strcmp(juconf_value_as_string(family_value, NULL), "inet") == 0);

    path = juconf_path_create("/mtu", strlen("/mtu"), &result);
    CHECK(juconf_tree_get(tree, path, &result) == mtu_value);
    juconf_path_destroy(path);

    juconf_tree_destroy(tree);
}

static void
expect_typed_failure(
    const char *document,
    juconf_status expected_status,
    const char *expected_path)
{
    juconf_result *result = NULL;
    juconf_tree *tree =
        juconf_tree_from_json(&typed_schema, document, strlen(document), &result);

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
test_numeric_ranges_and_wrong_storage_types(void)
{
    static const char boundaries[] =
        "{\"timeout\":-9223372036854775808,\"mtu\":18446744073709551615,"
        "\"ratio\":2}";
    static const char wide_double[] =
        "{\"ratio\":100000000000000000000}";
    juconf_result *result = NULL;
    juconf_tree *tree =
        juconf_tree_from_json(&typed_schema, boundaries, strlen(boundaries),
                              &result);
    juconf_path *ratio_path;
    const juconf_value *ratio_value;

    CHECK(tree != NULL);
    CHECK(result == NULL);
    ratio_path =
        juconf_path_create("/ratio", strlen("/ratio"), &result);
    ratio_value = juconf_tree_get(tree, ratio_path, &result);
    CHECK(ratio_value != NULL);
    CHECK(juconf_value_as_double(ratio_value) == 2.0);
    juconf_path_destroy(ratio_path);
    juconf_tree_destroy(tree);

    tree = juconf_tree_from_json(
        &typed_schema, wide_double, strlen(wide_double), &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    ratio_path =
        juconf_path_create("/ratio", strlen("/ratio"), &result);
    ratio_value = juconf_tree_get(tree, ratio_path, &result);
    CHECK(ratio_value != NULL);
    CHECK(juconf_value_as_double(ratio_value) == 1e20);
    juconf_path_destroy(ratio_path);
    juconf_tree_destroy(tree);

    expect_typed_failure(
        "{\"timeout\":9223372036854775808}",
        JUCONF_STATUS_INVALID_VALUE,
        "/timeout");
    expect_typed_failure(
        "{\"timeout\":-9223372036854775809}",
        JUCONF_STATUS_INVALID_VALUE,
        "/timeout");
    expect_typed_failure(
        "{\"timeout\":1.5}", JUCONF_STATUS_INVALID_VALUE, "/timeout");
    expect_typed_failure(
        "{\"timeout\":true}", JUCONF_STATUS_INVALID_VALUE, "/timeout");
    expect_typed_failure(
        "{\"mtu\":-1}", JUCONF_STATUS_INVALID_VALUE, "/mtu");
    expect_typed_failure(
        "{\"mtu\":18446744073709551616}",
        JUCONF_STATUS_INVALID_VALUE,
        "/mtu");
    expect_typed_failure(
        "{\"mtu\":1.5}", JUCONF_STATUS_INVALID_VALUE, "/mtu");
    expect_typed_failure(
        "{\"ratio\":\"1.5\"}", JUCONF_STATUS_INVALID_VALUE, "/ratio");
    expect_typed_failure(
        "{\"ratio\":1e400}", JUCONF_STATUS_INVALID_VALUE, "/ratio");
    expect_typed_failure(
        "{\"enabled\":1}", JUCONF_STATUS_INVALID_VALUE, "/enabled");
    expect_typed_failure(
        "{\"enabled\":\"true\"}", JUCONF_STATUS_INVALID_VALUE, "/enabled");
    expect_typed_failure(
        "{\"family\":1}", JUCONF_STATUS_INVALID_VALUE, "/family");
    expect_typed_failure(
        "{\"family\":false}", JUCONF_STATUS_INVALID_VALUE, "/family");

    expect_typed_failure(
        "{\"timeout\":01}", JUCONF_STATUS_INVALID_JSON, NULL);
    expect_typed_failure(
        "{\"timeout\":1.}", JUCONF_STATUS_INVALID_JSON, NULL);
    expect_typed_failure(
        "{\"timeout\":1e}", JUCONF_STATUS_INVALID_JSON, NULL);
    expect_typed_failure(
        "{\"timeout\":+1}", JUCONF_STATUS_INVALID_JSON, NULL);
    expect_typed_failure(
        "{\"timeout\":.5}", JUCONF_STATUS_INVALID_JSON, NULL);
    expect_typed_failure(
        "{\"timeout\":NaN}", JUCONF_STATUS_INVALID_JSON, NULL);
    expect_typed_failure(
        "{\"timeout\":Infinity}", JUCONF_STATUS_INVALID_JSON, NULL);
}

static void
test_double_decoding_is_locale_independent(void)
{
    static const char document[] = "{\"ratio\":-1.5e+2}";
    static const char *const comma_decimal_locales[] = {
        "de_DE.UTF-8",
        "de_DE",
        "fr_FR.UTF-8",
        "fr_FR"
    };
    juconf_result *result = NULL;
    juconf_tree *tree = NULL;
    juconf_path *path = NULL;
    const juconf_value *value;
    bool locale_selected = false;

    for (size_t i = 0;
         i < sizeof(comma_decimal_locales) /
                 sizeof(comma_decimal_locales[0]);
         ++i) {
        const struct lconv *conventions;

        if (setlocale(LC_NUMERIC, comma_decimal_locales[i]) == NULL) {
            continue;
        }
        conventions = localeconv();
        if (conventions != NULL && conventions->decimal_point != NULL &&
            strcmp(conventions->decimal_point, ".") != 0) {
            locale_selected = true;
            break;
        }
    }
    if (!locale_selected) {
        setlocale(LC_NUMERIC, "C");
        return;
    }

    tree = juconf_tree_from_json(
        &typed_schema, document, strlen(document), &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    if (tree != NULL) {
        path = juconf_path_create("/ratio", strlen("/ratio"), &result);
        value = juconf_tree_get(tree, path, &result);
        CHECK(value != NULL);
        CHECK(result == NULL);
        if (value != NULL) {
            CHECK(juconf_value_as_double(value) == -150.0);
        }
    }
    juconf_path_destroy(path);
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
    setlocale(LC_NUMERIC, "C");
}

static void
expect_json_failure_for_schema(
    const juconf_schema_desc *schema,
    const char *document,
    juconf_status expected_status,
    const char *expected_path)
{
    juconf_result *result = NULL;
    juconf_tree *tree =
        juconf_tree_from_json(schema, document, strlen(document), &result);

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
test_map_decode_and_deterministic_navigation(void)
{
    static const char document[] =
        "{\"servers\":{\"z\":{\"port\":3},\"a\":{\"port\":1},"
        "\"m\":{\"port\":2}}}";
    juconf_result *result = NULL;
    juconf_result *validation;
    juconf_tree *tree;
    juconf_path *servers_path;
    juconf_path *item_path;
    juconf_path *port_path;
    const juconf_value *value;

    validation = juconf_schema_validate(&map_schema);
    CHECK(validation != NULL);
    CHECK(juconf_result_status(validation) == JUCONF_STATUS_OK);
    juconf_result_destroy(validation);

    tree = juconf_tree_from_json(
        &map_schema, document, strlen(document), &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    servers_path =
        juconf_path_create("/servers", strlen("/servers"), &result);
    item_path = juconf_path_create("/servers/m", strlen("/servers/m"), &result);
    port_path =
        juconf_path_create("/servers/m/port", strlen("/servers/m/port"), &result);

    if (tree == NULL) {
        juconf_path_destroy(port_path);
        juconf_path_destroy(item_path);
        juconf_path_destroy(servers_path);
        return;
    }

    CHECK(juconf_tree_kind_at(tree, servers_path, &result) ==
          JUCONF_NODE_MAP);
    CHECK(result == NULL);
    CHECK(juconf_tree_child_count(tree, servers_path, &result) == 3);
    CHECK(result == NULL);
    CHECK(strcmp(juconf_tree_child_name_at(tree, servers_path, 0), "a") == 0);
    CHECK(strcmp(juconf_tree_child_name_at(tree, servers_path, 1), "m") == 0);
    CHECK(strcmp(juconf_tree_child_name_at(tree, servers_path, 2), "z") == 0);
    CHECK(juconf_tree_child_name_at(tree, servers_path, 3) == NULL);
    CHECK(juconf_tree_kind_at(tree, item_path, &result) ==
          JUCONF_NODE_OBJECT);
    CHECK(result == NULL);
    value = juconf_tree_get(tree, port_path, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_as_uint64(value) == 2);

    juconf_path_destroy(port_path);
    juconf_path_destroy(item_path);
    juconf_path_destroy(servers_path);
    juconf_tree_destroy(tree);

    expect_json_failure_for_schema(
        &map_schema,
        "{\"servers\":[]}",
        JUCONF_STATUS_INVALID_VALUE,
        "/servers");
    expect_json_failure_for_schema(
        &map_schema,
        "{\"servers\":{\"a\":42}}",
        JUCONF_STATUS_INVALID_VALUE,
        "/servers/a");
    expect_json_failure_for_schema(
        &map_schema,
        "{\"servers\":{\"a\":{\"extra\":1}}}",
        JUCONF_STATUS_UNKNOWN_FIELD,
        "/servers/a/extra");
    expect_json_failure_for_schema(
        &map_schema,
        "{\"servers\":{\"a\":{\"port\":18446744073709551616}}}",
        JUCONF_STATUS_INVALID_VALUE,
        "/servers/a/port");
}

static void
test_map_key_path_forms(void)
{
    static const char document[] =
        "{\"servers\":{\"line\\nkey\":{\"port\":2},"
        "\"a/b\":{\"port\":1}}}";
    static const char *const raw_segments[] = {"servers", "a/b", "port"};
    juconf_result *result = NULL;
    juconf_tree *tree;
    juconf_path *slash_path;
    juconf_path *control_path;
    juconf_path *from_segments;
    const juconf_value *value;

    tree = juconf_tree_from_json(
        &map_schema, document, strlen(document), &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    slash_path = juconf_path_create(
        "/servers/a%2fb/port", strlen("/servers/a%2fb/port"), &result);
    control_path = juconf_path_create(
        "/servers/line%0akey/port",
        strlen("/servers/line%0akey/port"),
        &result);
    from_segments = juconf_path_from_segments(raw_segments, 3, &result);

    if (tree == NULL) {
        juconf_path_destroy(from_segments);
        juconf_path_destroy(control_path);
        juconf_path_destroy(slash_path);
        return;
    }

    CHECK(strcmp(juconf_path_text(slash_path), "/servers/a%2Fb/port") == 0);
    CHECK(strcmp(juconf_path_text(control_path),
                 "/servers/line%0Akey/port") == 0);
    CHECK(strcmp(juconf_path_text(from_segments),
                 "/servers/a%2Fb/port") == 0);
    value = juconf_tree_get(tree, slash_path, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_as_uint64(value) == 1);
    value = juconf_tree_get(tree, control_path, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_as_uint64(value) == 2);
    value = juconf_tree_get(tree, from_segments, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_as_uint64(value) == 1);

    juconf_path_destroy(from_segments);
    juconf_path_destroy(control_path);
    juconf_path_destroy(slash_path);
    juconf_tree_destroy(tree);

    expect_json_failure_for_schema(
        &map_schema,
        "{\"servers\":{\"\":{\"port\":1}}}",
        JUCONF_STATUS_INVALID_VALUE,
        "/servers");
    expect_json_failure_for_schema(
        &map_schema,
        "{\"servers\":{\"a\":{\"port\":1,\"port\":2}}}",
        JUCONF_STATUS_INVALID_JSON,
        NULL);
}

static void
test_named_list_decode_order_and_identity_navigation(void)
{
    static const char document[] =
        "{\"plugins\":["
        "{\"port\":2,\"name\":\"tracing\"},"
        "{\"name\":\"metrics\",\"port\":1},"
        "{\"name\":\"a/b\",\"port\":3}]}";
    juconf_result *result = NULL;
    juconf_result *validation;
    juconf_tree *tree;
    juconf_path *plugins_path;
    juconf_path *metrics_path;
    juconf_path *port_path;
    juconf_path *identity_path;
    juconf_path *escaped_path;
    const juconf_value *value;

    validation = juconf_schema_validate(&list_schema);
    CHECK(validation != NULL);
    CHECK(juconf_result_status(validation) == JUCONF_STATUS_OK);
    juconf_result_destroy(validation);

    tree = juconf_tree_from_json(
        &list_schema, document, strlen(document), &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    plugins_path =
        juconf_path_create("/plugins", strlen("/plugins"), &result);
    metrics_path = juconf_path_create(
        "/plugins/metrics", strlen("/plugins/metrics"), &result);
    port_path = juconf_path_create(
        "/plugins/metrics/port", strlen("/plugins/metrics/port"), &result);
    identity_path = juconf_path_create(
        "/plugins/metrics/name", strlen("/plugins/metrics/name"), &result);
    escaped_path = juconf_path_create(
        "/plugins/a%2Fb/port", strlen("/plugins/a%2Fb/port"), &result);

    if (tree == NULL) {
        juconf_path_destroy(escaped_path);
        juconf_path_destroy(identity_path);
        juconf_path_destroy(port_path);
        juconf_path_destroy(metrics_path);
        juconf_path_destroy(plugins_path);
        return;
    }

    CHECK(juconf_tree_kind_at(tree, plugins_path, &result) ==
          JUCONF_NODE_LIST);
    CHECK(result == NULL);
    CHECK(strcmp(juconf_tree_identity_leaf_at(tree, plugins_path, &result),
                 "name") == 0);
    CHECK(result == NULL);
    CHECK(juconf_tree_child_count(tree, plugins_path, &result) == 3);
    CHECK(result == NULL);
    CHECK(strcmp(juconf_tree_child_name_at(tree, plugins_path, 0),
                 "tracing") == 0);
    CHECK(strcmp(juconf_tree_child_name_at(tree, plugins_path, 1),
                 "metrics") == 0);
    CHECK(strcmp(juconf_tree_child_name_at(tree, plugins_path, 2), "a/b") ==
          0);
    CHECK(juconf_tree_kind_at(tree, metrics_path, &result) ==
          JUCONF_NODE_OBJECT);
    CHECK(result == NULL);
    value = juconf_tree_get(tree, port_path, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_as_uint64(value) == 1);
    value = juconf_tree_get(tree, identity_path, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(strcmp(juconf_value_as_string(value, NULL), "metrics") == 0);
    value = juconf_tree_get(tree, escaped_path, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_as_uint64(value) == 3);

    CHECK(juconf_tree_identity_leaf_at(tree, metrics_path, &result) == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_PATH);
    juconf_result_destroy(result);
    result = NULL;

    juconf_path_destroy(escaped_path);
    juconf_path_destroy(identity_path);
    juconf_path_destroy(port_path);
    juconf_path_destroy(metrics_path);
    juconf_path_destroy(plugins_path);
    juconf_tree_destroy(tree);

    expect_json_failure_for_schema(
        &list_schema,
        "{\"plugins\":{}}",
        JUCONF_STATUS_INVALID_VALUE,
        "/plugins");
    expect_json_failure_for_schema(
        &list_schema,
        "{\"plugins\":[42]}",
        JUCONF_STATUS_INVALID_VALUE,
        "/plugins");
    expect_json_failure_for_schema(
        &list_schema,
        "{\"plugins\":[{\"port\":1}]}",
        JUCONF_STATUS_INVALID_VALUE,
        "/plugins");
    expect_json_failure_for_schema(
        &list_schema,
        "{\"plugins\":[{\"name\":\"\",\"port\":1}]}",
        JUCONF_STATUS_INVALID_VALUE,
        "/plugins");
    expect_json_failure_for_schema(
        &list_schema,
        "{\"plugins\":[{\"name\":1,\"port\":1}]}",
        JUCONF_STATUS_INVALID_VALUE,
        "/plugins");
    expect_json_failure_for_schema(
        &list_schema,
        "{\"plugins\":[{\"name\":\"x\",\"port\":1},"
        "{\"name\":\"x\",\"port\":2}]}",
        JUCONF_STATUS_DUPLICATE_IDENTITY,
        "/plugins/x");
    expect_json_failure_for_schema(
        &list_schema,
        "{\"plugins\":[{\"name\":\"x\",\"port\":\"bad\"}]}",
        JUCONF_STATUS_INVALID_VALUE,
        "/plugins/x/port");
    expect_json_failure_for_schema(
        &list_schema,
        "{\"plugins\":[{\"name\":\"x\",\"extra\":1}]}",
        JUCONF_STATUS_UNKNOWN_FIELD,
        "/plugins/x/extra");
    expect_json_failure_for_schema(
        &list_schema,
        "{\"plugins\":[{\"name\":\"a\\u0000b\"}]}",
        JUCONF_STATUS_INVALID_VALUE,
        "/plugins");
    expect_json_failure_for_schema(
        &list_schema,
        "{\"plugins\":[{\"name\":\"x\",\"port\":18446744073709551616}]}",
        JUCONF_STATUS_INVALID_VALUE,
        "/plugins/x/port");
}

static void
test_enum_list_identity(void)
{
    juconf_node_desc enum_identity = plugin_name_desc;
    juconf_node_desc item_children[2];
    juconf_node_desc item = plugin_item_desc;
    juconf_node_desc list = plugins_desc;
    juconf_node_desc root_children[1];
    juconf_node_desc root = list_root_desc;
    juconf_schema_desc schema = list_schema;
    static const char document[] =
        "{\"plugins\":[{\"name\":\"inet\",\"port\":7}]}";
    juconf_result *result = NULL;
    juconf_result *validation;
    juconf_tree *tree;
    juconf_path *path;
    const juconf_value *value;

    enum_identity.leaf_type = JUCONF_LEAF_ENUM;
    item_children[0] = enum_identity;
    item_children[1] = plugin_port_desc;
    item.children = item_children;
    item.child_count = 2;
    list.list_item = &item;
    root_children[0] = list;
    root.children = root_children;
    root.child_count = 1;
    schema.root = &root;

    validation = juconf_schema_validate(&schema);
    CHECK(validation != NULL);
    CHECK(juconf_result_status(validation) == JUCONF_STATUS_OK);
    juconf_result_destroy(validation);

    tree = juconf_tree_from_json(
        &schema, document, strlen(document), &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    path = juconf_path_create(
        "/plugins/inet/name", strlen("/plugins/inet/name"), &result);
    CHECK(path != NULL);
    CHECK(result == NULL);
    CHECK(juconf_tree_leaf_type_at(tree, path, &result) ==
          JUCONF_LEAF_ENUM);
    CHECK(result == NULL);
    value = juconf_tree_get(tree, path, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(strcmp(juconf_value_as_string(value, NULL), "inet") == 0);

    juconf_path_destroy(path);
    juconf_tree_destroy(tree);
}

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
test_schema_leaf_type_lookup(void)
{
    static const char *const object_path[] = {"server", "host"};
    static const char *const unknown_path[] = {"server", "missing"};
    static const char *const container_path[] = {"server"};
    static const char *const map_path[] = {"servers", "primary", "port"};
    static const char *const list_path[] = {"plugins", "first", "port"};
    static const char *const list_identity_path[] = {
        "plugins", "first", "name"
    };
    static const char *const empty_segment_path[] = {""};
    static const char *const null_segment_path[] = {NULL};
    static const struct {
        const char *segment;
        juconf_leaf_type type;
    } typed_cases[] = {
        {"timeout", JUCONF_LEAF_INT64},
        {"mtu", JUCONF_LEAF_UINT64},
        {"ratio", JUCONF_LEAF_DOUBLE},
        {"enabled", JUCONF_LEAF_BOOL},
        {"family", JUCONF_LEAF_ENUM}
    };
    juconf_node_desc invalid_schema_root = root_desc;
    juconf_schema_desc invalid_schema = config_schema;
    juconf_result *result = NULL;
    size_t i;

    CHECK(juconf_schema_leaf_type_at(
              &config_schema,
              object_path,
              sizeof(object_path) / sizeof(object_path[0]),
              &result) == JUCONF_LEAF_STRING);
    CHECK(result == NULL);
    CHECK(juconf_schema_leaf_type_at(
              &map_schema,
              map_path,
              sizeof(map_path) / sizeof(map_path[0]),
              &result) == JUCONF_LEAF_UINT64);
    CHECK(result == NULL);
    CHECK(juconf_schema_leaf_type_at(
              &list_schema,
              list_path,
              sizeof(list_path) / sizeof(list_path[0]),
              &result) == JUCONF_LEAF_UINT64);
    CHECK(result == NULL);
    CHECK(juconf_schema_leaf_type_at(
              &list_schema,
              list_identity_path,
              sizeof(list_identity_path) /
                  sizeof(list_identity_path[0]),
              &result) == JUCONF_LEAF_STRING);
    CHECK(result == NULL);

    for (i = 0; i < sizeof(typed_cases) / sizeof(typed_cases[0]); ++i) {
        const char *const path[] = {typed_cases[i].segment};

        CHECK(juconf_schema_leaf_type_at(
                  &typed_schema,
                  path,
                  sizeof(path) / sizeof(path[0]),
                  &result) == typed_cases[i].type);
        CHECK(result == NULL);
    }

    CHECK(juconf_schema_leaf_type_at(
              &config_schema, unknown_path, 2, &result) == 0);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_PATH);
    }
    juconf_result_destroy(result);
    result = NULL;

    CHECK(juconf_schema_leaf_type_at(
              &config_schema,
              container_path,
              sizeof(container_path) / sizeof(container_path[0]),
              &result) == 0);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_PATH);
    }
    juconf_result_destroy(result);
    result = NULL;

    CHECK(juconf_schema_leaf_type_at(
              &config_schema, NULL, 0, &result) == 0);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_PATH);
    }
    juconf_result_destroy(result);
    result = NULL;

    CHECK(juconf_schema_leaf_type_at(
              &config_schema,
              empty_segment_path,
              sizeof(empty_segment_path) / sizeof(empty_segment_path[0]),
              &result) == 0);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_PATH);
    }
    juconf_result_destroy(result);
    result = NULL;

    CHECK(juconf_schema_leaf_type_at(
              &config_schema,
              null_segment_path,
              sizeof(null_segment_path) / sizeof(null_segment_path[0]),
              &result) == 0);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) ==
              JUCONF_STATUS_INVALID_ARGUMENT);
    }
    juconf_result_destroy(result);
    result = NULL;

    CHECK(juconf_schema_leaf_type_at(
              NULL, object_path, 2, &result) == 0);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) ==
              JUCONF_STATUS_INVALID_ARGUMENT);
    }
    juconf_result_destroy(result);
    result = NULL;

    CHECK(juconf_schema_leaf_type_at(
              &config_schema, NULL, 1, &result) == 0);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) ==
              JUCONF_STATUS_INVALID_ARGUMENT);
    }
    juconf_result_destroy(result);
    result = NULL;

    invalid_schema_root.children = NULL;
    invalid_schema_root.child_count = 1;
    invalid_schema.root = &invalid_schema_root;
    CHECK(juconf_schema_leaf_type_at(
              &invalid_schema, object_path, 2, &result) == 0);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) ==
              JUCONF_STATUS_INVALID_SCHEMA);
    }
    juconf_result_destroy(result);

    CHECK(juconf_schema_leaf_type_at(
              &config_schema, object_path, 2, NULL) ==
          JUCONF_LEAF_STRING);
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
expect_node_schema_status(
    const juconf_node_desc *node,
    juconf_status expected_status)
{
    juconf_node_desc root = root_desc;
    juconf_schema_desc schema = config_schema;

    root.children = node;
    root.child_count = 1;
    schema.root = &root;
    expect_schema_status(&schema, expected_status);
}

static void
test_schema_validation_covers_all_node_forms(void)
{
    static const char invalid_utf8_name[] = {
        'b', 'a', 'd', (char)0xff, '\0'
    };
    juconf_node_desc invalid = servers_desc;
    juconf_node_desc invalid_item = plugin_item_desc;
    juconf_node_desc identity_nodes[1];
    juconf_node_desc cyclic_map = servers_desc;
    juconf_node_desc cyclic_list = plugins_desc;
    juconf_node_desc cyclic_item = plugin_item_desc;
    juconf_node_desc cyclic_item_children[1];
    juconf_schema_desc schema = config_schema;
    juconf_node_desc root = root_desc;

    expect_schema_status(&map_schema, JUCONF_STATUS_OK);
    expect_schema_status(&list_schema, JUCONF_STATUS_OK);
    expect_schema_status(&typed_schema, JUCONF_STATUS_OK);

    invalid = servers_desc;
    invalid.dynamic_child = NULL;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = servers_desc;
    invalid.children = &host_desc;
    invalid.child_count = 1;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = servers_desc;
    invalid.list_item = &server_item_desc;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = servers_desc;
    invalid.identity_leaf = "name";
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = servers_desc;
    invalid.leaf_type = JUCONF_LEAF_STRING;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    cyclic_map = servers_desc;
    cyclic_map.dynamic_child = &cyclic_map;
    expect_node_schema_status(&cyclic_map, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = plugins_desc;
    invalid.list_item = NULL;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = plugins_desc;
    invalid.list_item = &host_desc;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = plugins_desc;
    invalid.identity_leaf = NULL;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = plugins_desc;
    invalid.identity_leaf = "";
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = plugins_desc;
    invalid.identity_leaf = "bad/name";
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = plugins_desc;
    invalid.identity_leaf = "missing";
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = plugins_desc;
    invalid.identity_leaf = "port";
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    identity_nodes[0] = plugin_name_desc;
    identity_nodes[0].leaf_type = JUCONF_LEAF_UINT64;
    invalid_item.children = identity_nodes;
    invalid_item.child_count = 1;
    invalid = plugins_desc;
    invalid.list_item = &invalid_item;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    identity_nodes[0] = plugin_name_desc;
    identity_nodes[0].kind = JUCONF_NODE_OBJECT;
    identity_nodes[0].leaf_type = 0;
    invalid_item = plugin_item_desc;
    invalid_item.children = identity_nodes;
    invalid_item.child_count = 1;
    invalid = plugins_desc;
    invalid.list_item = &invalid_item;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = plugins_desc;
    invalid.children = &host_desc;
    invalid.child_count = 1;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = plugins_desc;
    invalid.dynamic_child = &server_item_desc;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = plugins_desc;
    invalid.leaf_type = JUCONF_LEAF_STRING;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    cyclic_list = plugins_desc;
    cyclic_item = plugin_item_desc;
    cyclic_item_children[0] = cyclic_list;
    cyclic_item.children = cyclic_item_children;
    cyclic_item.child_count = 1;
    cyclic_list.list_item = &cyclic_item;
    expect_node_schema_status(&cyclic_list, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = host_desc;
    invalid.dynamic_child = &server_item_desc;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = host_desc;
    invalid.list_item = &server_item_desc;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = host_desc;
    invalid.identity_leaf = "name";
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = host_desc;
    invalid.leaf_type = (juconf_leaf_type)0;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = host_desc;
    invalid.leaf_type = (juconf_leaf_type)7;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = host_desc;
    invalid.name = invalid_utf8_name;
    expect_node_schema_status(&invalid, JUCONF_STATUS_INVALID_SCHEMA);

    invalid = host_desc;
    invalid.name = "caf\xc3\xa9";
    expect_node_schema_status(&invalid, JUCONF_STATUS_OK);

    root = root_desc;
    root.kind = JUCONF_NODE_MAP;
    root.children = NULL;
    root.child_count = 0;
    root.dynamic_child = &server_item_desc;
    schema = config_schema;
    schema.root = &root;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_SCHEMA);

    root = root_desc;
    root.kind = JUCONF_NODE_LIST;
    root.children = NULL;
    root.child_count = 0;
    root.list_item = &plugin_item_desc;
    root.identity_leaf = "name";
    schema = config_schema;
    schema.root = &root;
    expect_schema_status(&schema, JUCONF_STATUS_INVALID_SCHEMA);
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
    leaf.leaf_type = (juconf_leaf_type)99;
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
    test_int64_leaf_decode_and_accessor();
    test_scalar_leaf_types_and_accessors();
    test_numeric_ranges_and_wrong_storage_types();
    test_double_decoding_is_locale_independent();
    test_map_decode_and_deterministic_navigation();
    test_map_key_path_forms();
    test_named_list_decode_order_and_identity_navigation();
    test_enum_list_identity();
    test_declare_decode_and_inspect();
    test_strict_json_decoding();
    test_path_normalization_and_errors();
    test_tree_traversal_errors_and_borrowed_values();
    test_schema_leaf_type_lookup();
    test_schema_validation_covers_all_node_forms();
    test_schema_validation_rejects_invalid_descriptors();
    if (failures != 0) {
        fprintf(stderr, "%d test check(s) failed\n", failures);
        return 1;
    }
    return 0;
}
