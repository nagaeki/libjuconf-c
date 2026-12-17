#include <juconf/juconf.h>

#include <float.h>
#include <locale.h>
#include <math.h>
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
    JUCONF_LEAF_STRING,
    NULL
};

static const juconf_node_desc timeout_desc = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_node_desc),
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

static const juconf_node_desc port_desc = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_node_desc),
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

static const juconf_node_desc ratio_desc = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_node_desc),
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
    sizeof(juconf_node_desc),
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
    sizeof(juconf_node_desc),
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

static const juconf_node_desc server_children[] = {
    host_desc,
    port_desc,
    timeout_desc,
    ratio_desc,
    enabled_desc,
    family_desc
};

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
    0,
    NULL
};

static const juconf_node_desc server_entry_desc = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_node_desc),
    "server-entry",
    JUCONF_NODE_OBJECT,
    &port_desc,
    1,
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc servers_desc = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_node_desc),
    "servers",
    JUCONF_NODE_MAP,
    NULL,
    0,
    &server_entry_desc,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc plugin_name_desc = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_node_desc),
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
    sizeof(juconf_node_desc),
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

static const juconf_node_desc plugin_enabled_desc = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_node_desc),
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

static const juconf_node_desc plugin_item_children[] = {
    plugin_name_desc,
    plugin_port_desc,
    plugin_enabled_desc
};

static const juconf_node_desc plugin_item_desc = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_node_desc),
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
    sizeof(juconf_node_desc),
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

static const juconf_node_desc description_desc = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_node_desc),
    "description",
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
    servers_desc,
    plugins_desc,
    description_desc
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
    0,
    NULL
};

static const juconf_schema_desc config_schema = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_schema_desc),
    "test.edit",
    11,
    &root_desc
};

static juconf_path *
make_path(const char *text)
{
    juconf_result *result = NULL;
    juconf_path *path = juconf_path_create(text, strlen(text), &result);

    CHECK(path != NULL);
    CHECK(result == NULL);
    juconf_result_destroy(result);
    return path;
}

static juconf_path *
make_path_segments(
    const char *const *segments,
    size_t segment_count)
{
    juconf_result *result = NULL;
    juconf_path *path = juconf_path_from_segments(
        segments, segment_count, &result);

    CHECK(path != NULL);
    CHECK(result == NULL);
    juconf_result_destroy(result);
    return path;
}

static juconf_tree *
make_tree(const char *json)
{
    juconf_result *result = NULL;
    juconf_tree *tree =
        juconf_tree_from_json(
            &config_schema, json, strlen(json), &result);

    CHECK(tree != NULL);
    CHECK(result == NULL);
    juconf_result_destroy(result);
    return tree;
}

static void
expect_mutation_failure(
    juconf_result *result,
    juconf_status expected_status,
    const char *expected_path)
{
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == expected_status);
    CHECK(juconf_result_message(result) != NULL);
    if (expected_path != NULL) {
        CHECK(juconf_result_path(result) != NULL);
        if (juconf_result_path(result) != NULL) {
            CHECK(strcmp(juconf_result_path(result), expected_path) == 0);
        }
    }
    juconf_result_destroy(result);
}

static void
test_create_and_set_leaf_transactionally(void)
{
    juconf_tree *tree = make_tree("{}");
    juconf_path *server = make_path("/server");
    juconf_path *timeout = make_path("/server/timeout");
    juconf_path *description = make_path("/description");
    juconf_path *missing = make_path("/missing/leaf");
    juconf_result *result = NULL;
    const juconf_value *value;

    CHECK(!juconf_tree_contains(tree, server));
    result = NULL;
    CHECK(juconf_tree_create(tree, server, &result));
    CHECK(result == NULL);
    CHECK(juconf_tree_contains(tree, server));
    CHECK(juconf_tree_kind_at(tree, server, NULL) == JUCONF_NODE_OBJECT);

    result = NULL;
    CHECK(juconf_tree_set_int64(tree, timeout, -42, &result));
    CHECK(result == NULL);
    value = juconf_tree_get(tree, timeout, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_as_int64(value) == -42);

    result = NULL;
    CHECK(juconf_tree_set_string(
        tree, description, "edge", strlen("edge"), &result));
    CHECK(result == NULL);
    value = juconf_tree_get(tree, description, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(strcmp(juconf_value_as_string(value, NULL), "edge") == 0);

    result = NULL;
    CHECK(!juconf_tree_set_uint64(tree, timeout, 7, &result));
    expect_mutation_failure(
        result, JUCONF_STATUS_INVALID_VALUE, "/server/timeout");
    value = juconf_tree_get(tree, timeout, NULL);
    CHECK(value != NULL);
    CHECK(juconf_value_as_int64(value) == -42);

    result = NULL;
    CHECK(!juconf_tree_set_string(
        tree, server, "not-an-object", strlen("not-an-object"), &result));
    expect_mutation_failure(
        result, JUCONF_STATUS_INVALID_VALUE, "/server");
    CHECK(juconf_tree_kind_at(tree, server, NULL) == JUCONF_NODE_OBJECT);

    result = NULL;
    CHECK(!juconf_tree_set_uint64(tree, missing, 1, &result));
    expect_mutation_failure(
        result, JUCONF_STATUS_INVALID_PATH, "/missing/leaf");
    CHECK(!juconf_tree_contains(tree, missing));

    juconf_path_destroy(missing);
    juconf_path_destroy(description);
    juconf_path_destroy(timeout);
    juconf_path_destroy(server);
    juconf_tree_destroy(tree);
}

static void
test_typed_leaves_allow_validation_invalid_values(void)
{
    juconf_tree *tree = make_tree("{}");
    juconf_path *ratio = make_path("/server/ratio");
    juconf_path *enabled = make_path("/server/enabled");
    juconf_path *family = make_path("/server/family");
    juconf_result *result = NULL;
    const juconf_value *value;

    result = NULL;
    CHECK(juconf_tree_set_double(tree, ratio, 1.5, &result));
    CHECK(result == NULL);
    value = juconf_tree_get(tree, ratio, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_as_double(value) == 1.5);

    result = NULL;
    CHECK(juconf_tree_set_bool(tree, enabled, true, &result));
    CHECK(result == NULL);
    value = juconf_tree_get(tree, enabled, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_as_bool(value));

    result = NULL;
    CHECK(juconf_tree_set_string(
        tree, family, "ipx", strlen("ipx"), &result));
    CHECK(result == NULL);
    value = juconf_tree_get(tree, family, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_type(value) == JUCONF_LEAF_ENUM);
    CHECK(strcmp(juconf_value_as_string(value, NULL), "ipx") == 0);

    result = NULL;
    CHECK(!juconf_tree_set_double(tree, ratio, NAN, &result));
    expect_mutation_failure(
        result, JUCONF_STATUS_INVALID_VALUE, "/server/ratio");
    value = juconf_tree_get(tree, ratio, NULL);
    CHECK(value != NULL);
    CHECK(juconf_value_as_double(value) == 1.5);

    juconf_path_destroy(family);
    juconf_path_destroy(enabled);
    juconf_path_destroy(ratio);
    juconf_tree_destroy(tree);
}

static void
test_named_list_operations_preserve_order_and_identity(void)
{
    juconf_tree *tree = make_tree(
        "{\"plugins\":["
        "{\"name\":\"first\",\"port\":80},"
        "{\"name\":\"second\",\"port\":81}"
        "]}");
    juconf_path *plugins = make_path("/plugins");
    juconf_path *second_port = make_path("/plugins/second/port");
    juconf_path *middle_name = make_path("/plugins/middle/name");
    juconf_path *middle_port = make_path("/plugins/middle/port");
    juconf_result *result = NULL;
    const juconf_value *value;

    result = NULL;
    CHECK(juconf_tree_list_append(
        tree, plugins, "third", strlen("third"), &result));
    CHECK(result == NULL);
    CHECK(juconf_tree_child_count(tree, plugins, NULL) == 3);
    CHECK(strcmp(juconf_tree_child_name_at(tree, plugins, 0), "first") == 0);
    CHECK(strcmp(juconf_tree_child_name_at(tree, plugins, 1), "second") == 0);
    CHECK(strcmp(juconf_tree_child_name_at(tree, plugins, 2), "third") == 0);

    result = NULL;
    CHECK(!juconf_tree_list_append(
        tree, plugins, "second", strlen("second"), &result));
    expect_mutation_failure(
        result, JUCONF_STATUS_DUPLICATE_IDENTITY, "/plugins/second");
    CHECK(juconf_tree_child_count(tree, plugins, NULL) == 3);

    result = NULL;
    CHECK(!juconf_tree_list_append(tree, plugins, "", 0, &result));
    expect_mutation_failure(
        result, JUCONF_STATUS_INVALID_VALUE, "/plugins");
    CHECK(juconf_tree_child_count(tree, plugins, NULL) == 3);

    result = NULL;
    CHECK(juconf_tree_list_update(
        tree, plugins, "second", strlen("second"),
        "middle", strlen("middle"), &result));
    CHECK(result == NULL);
    CHECK(juconf_tree_child_count(tree, plugins, NULL) == 3);
    CHECK(strcmp(juconf_tree_child_name_at(tree, plugins, 0), "first") == 0);
    CHECK(strcmp(juconf_tree_child_name_at(tree, plugins, 1), "middle") == 0);
    CHECK(strcmp(juconf_tree_child_name_at(tree, plugins, 2), "third") == 0);
    CHECK(!juconf_tree_contains(tree, second_port));
    value = juconf_tree_get(tree, middle_port, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_as_uint64(value) == 81);

    result = NULL;
    CHECK(!juconf_tree_list_update(
        tree, plugins, "middle", strlen("middle"),
        "third", strlen("third"), &result));
    expect_mutation_failure(
        result, JUCONF_STATUS_DUPLICATE_IDENTITY, "/plugins/third");
    CHECK(strcmp(juconf_tree_child_name_at(tree, plugins, 1), "middle") == 0);

    result = NULL;
    CHECK(!juconf_tree_list_update(
        tree, plugins, "missing", strlen("missing"),
        "renamed", strlen("renamed"), &result));
    expect_mutation_failure(
        result, JUCONF_STATUS_INVALID_PATH, "/plugins/missing");
    CHECK(juconf_tree_child_count(tree, plugins, NULL) == 3);

    result = NULL;
    CHECK(!juconf_tree_set_string(
        tree, middle_name, "changed", strlen("changed"), &result));
    expect_mutation_failure(
        result, JUCONF_STATUS_INVALID_VALUE, "/plugins/middle/name");
    CHECK(!juconf_tree_contains(tree, second_port));
    CHECK(strcmp(juconf_tree_child_name_at(tree, plugins, 1), "middle") == 0);

    juconf_path_destroy(middle_port);
    juconf_path_destroy(middle_name);
    juconf_path_destroy(second_port);
    juconf_path_destroy(plugins);
    juconf_tree_destroy(tree);
}

static void
test_delete_nodes_without_partial_changes(void)
{
    juconf_tree *tree = make_tree(
        "{"
        "\"server\":{\"host\":\"edge\",\"timeout\":5},"
        "\"servers\":{\"alpha\":{\"port\":80},\"beta\":{\"port\":81}},"
        "\"plugins\":[{\"name\":\"first\"},{\"name\":\"second\"}],"
        "\"description\":\"test\""
        "}");
    juconf_path *root = make_path("/");
    juconf_path *timeout = make_path("/server/timeout");
    juconf_path *server = make_path("/server");
    juconf_path *alpha = make_path("/servers/alpha");
    juconf_path *beta_port = make_path("/servers/beta/port");
    juconf_path *plugins = make_path("/plugins");
    juconf_path *first = make_path("/plugins/first");
    juconf_path *second = make_path("/plugins/second");
    juconf_path *second_name = make_path("/plugins/second/name");
    juconf_path *missing_item = make_path("/plugins/missing");
    juconf_path *description = make_path("/description");
    juconf_result *result = NULL;
    const juconf_value *value;

    result = NULL;
    CHECK(juconf_tree_delete(tree, timeout, &result));
    CHECK(result == NULL);
    CHECK(!juconf_tree_contains(tree, timeout));
    CHECK(juconf_tree_contains(tree, server));

    result = NULL;
    CHECK(juconf_tree_delete(tree, alpha, &result));
    CHECK(result == NULL);
    CHECK(!juconf_tree_contains(tree, alpha));
    value = juconf_tree_get(tree, beta_port, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_as_uint64(value) == 81);

    result = NULL;
    CHECK(juconf_tree_delete(tree, first, &result));
    CHECK(result == NULL);
    CHECK(strcmp(
              juconf_tree_child_name_at(tree, plugins, 0),
              "second") == 0);

    result = NULL;
    CHECK(!juconf_tree_delete(tree, root, &result));
    expect_mutation_failure(
        result, JUCONF_STATUS_INVALID_PATH, "/");
    CHECK(juconf_tree_contains(tree, server));

    result = NULL;
    CHECK(!juconf_tree_delete(tree, second_name, &result));
    expect_mutation_failure(
        result, JUCONF_STATUS_INVALID_PATH, "/plugins/second/name");
    CHECK(juconf_tree_contains(tree, second));

    result = NULL;
    CHECK(!juconf_tree_delete(tree, missing_item, &result));
    expect_mutation_failure(
        result, JUCONF_STATUS_INVALID_PATH, "/plugins/missing");
    CHECK(juconf_tree_contains(tree, second));

    result = NULL;
    CHECK(juconf_tree_delete(tree, server, &result));
    CHECK(result == NULL);
    CHECK(!juconf_tree_contains(tree, server));

    result = NULL;
    CHECK(juconf_tree_delete(tree, second, &result));
    CHECK(result == NULL);
    CHECK(!juconf_tree_contains(tree, second));

    result = NULL;
    CHECK(juconf_tree_delete(tree, description, &result));
    CHECK(result == NULL);
    CHECK(!juconf_tree_contains(tree, description));

    juconf_path_destroy(description);
    juconf_path_destroy(missing_item);
    juconf_path_destroy(second_name);
    juconf_path_destroy(second);
    juconf_path_destroy(first);
    juconf_path_destroy(plugins);
    juconf_path_destroy(beta_port);
    juconf_path_destroy(alpha);
    juconf_path_destroy(server);
    juconf_path_destroy(timeout);
    juconf_path_destroy(root);
    juconf_tree_destroy(tree);
}

static void
test_copy_is_independent_from_the_original(void)
{
    juconf_tree *tree = make_tree(
        "{\"server\":{\"timeout\":10},"
        "\"plugins\":[{\"name\":\"first\"}]}");
    juconf_tree *copy;
    juconf_path *timeout = make_path("/server/timeout");
    juconf_path *plugins = make_path("/plugins");
    juconf_result *result = NULL;
    const juconf_value *value;

    copy = juconf_tree_copy(tree, &result);
    CHECK(copy != NULL);
    CHECK(result == NULL);
    CHECK(juconf_tree_schema(copy) == juconf_tree_schema(tree));

    result = NULL;
    CHECK(juconf_tree_set_int64(copy, timeout, 20, &result));
    CHECK(result == NULL);
    CHECK(juconf_tree_list_append(
        copy, plugins, "second", strlen("second"), &result));
    CHECK(result == NULL);

    value = juconf_tree_get(tree, timeout, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_as_int64(value) == 10);
    CHECK(juconf_tree_child_count(tree, plugins, NULL) == 1);

    result = NULL;
    CHECK(juconf_tree_delete(tree, timeout, &result));
    CHECK(result == NULL);
    value = juconf_tree_get(copy, timeout, &result);
    CHECK(value != NULL);
    CHECK(result == NULL);
    CHECK(juconf_value_as_int64(value) == 20);
    CHECK(juconf_tree_child_count(copy, plugins, NULL) == 2);

    result = NULL;
    CHECK(juconf_tree_copy(NULL, &result) == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) ==
          JUCONF_STATUS_INVALID_ARGUMENT);
    juconf_result_destroy(result);

    juconf_path_destroy(plugins);
    juconf_path_destroy(timeout);
    juconf_tree_destroy(copy);
    juconf_tree_destroy(tree);
}

static void
test_canonical_json_is_deterministic_and_round_trips(void)
{
    static const char document[] =
        "{"
        "\"description\":\"line\\n\\\"quoted\\\" \\\\ path\","
        "\"plugins\":["
        "{\"name\":\"second\",\"port\":81},"
        "{\"name\":\"first\"}"
        "],"
        "\"servers\":{\"zulu\":{\"port\":2},\"alpha\":{\"port\":1}},"
        "\"server\":{"
        "\"family\":\"ipx\","
        "\"enabled\":false,"
        "\"ratio\":1.25,"
        "\"timeout\":-7,"
        "\"port\":8080,"
        "\"host\":\"edge\""
        "}"
        "}";
    static const char expected[] =
        "{"
        "\"server\":{"
        "\"host\":\"edge\","
        "\"port\":8080,"
        "\"timeout\":-7,"
        "\"ratio\":1.25,"
        "\"enabled\":false,"
        "\"family\":\"ipx\""
        "},"
        "\"servers\":{"
        "\"alpha\":{\"port\":1},"
        "\"zulu\":{\"port\":2}"
        "},"
        "\"plugins\":["
        "{\"name\":\"second\",\"port\":81},"
        "{\"name\":\"first\"}"
        "],"
        "\"description\":\"line\\n\\\"quoted\\\" \\\\ path\""
        "}";
    juconf_tree *tree = make_tree(document);
    juconf_tree *round_trip;
    juconf_result *result = NULL;
    char *first;
    char *second;
    char *round_trip_json;
    size_t first_length = 0;
    size_t second_length = 0;
    size_t round_trip_length = 0;

    first = juconf_tree_to_json(tree, &first_length, &result);
    CHECK(first != NULL);
    CHECK(result == NULL);
    CHECK(first_length == strlen(expected));
    if (first != NULL) {
        CHECK(strcmp(first, expected) == 0);
    }

    second = juconf_tree_to_json(tree, &second_length, &result);
    CHECK(second != NULL);
    CHECK(result == NULL);
    CHECK(second_length == first_length);
    if (first != NULL && second != NULL) {
        CHECK(strcmp(first, second) == 0);
    }

    round_trip = juconf_tree_from_json(
        &config_schema, first, first_length, &result);
    CHECK(round_trip != NULL);
    CHECK(result == NULL);
    round_trip_json = juconf_tree_to_json(
        round_trip, &round_trip_length, &result);
    CHECK(round_trip_json != NULL);
    CHECK(result == NULL);
    CHECK(round_trip_length == first_length);
    if (round_trip_json != NULL) {
        CHECK(strcmp(round_trip_json, expected) == 0);
    }

    juconf_tree_json_destroy(round_trip_json);
    juconf_tree_destroy(round_trip);
    juconf_tree_json_destroy(second);
    juconf_tree_json_destroy(first);
    juconf_tree_destroy(tree);
}

static void
test_canonical_json_is_independent_of_numeric_locale(void)
{
    static const char *const comma_decimal_locales[] = {
        "de_DE.UTF-8",
        "de_DE",
        "fr_FR.UTF-8",
        "fr_FR"
    };
    juconf_tree *tree = make_tree("{}");
    juconf_tree *round_trip;
    juconf_path *ratio = make_path("/server/ratio");
    juconf_result *result = NULL;
    char *json;
    size_t length = 0;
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
        if (conventions != NULL &&
            conventions->decimal_point != NULL &&
            strcmp(conventions->decimal_point, ".") != 0) {
            locale_selected = true;
            break;
        }
    }
    if (!locale_selected) {
        setlocale(LC_NUMERIC, "C");
        juconf_path_destroy(ratio);
        juconf_tree_destroy(tree);
        return;
    }

    CHECK(juconf_tree_set_double(tree, ratio, -150.0, &result));
    CHECK(result == NULL);
    json = juconf_tree_to_json(tree, &length, &result);
    CHECK(json != NULL);
    CHECK(result == NULL);
    if (json != NULL) {
        CHECK(strstr(json, ",") == NULL);
        CHECK(strstr(json, "\"ratio\":-150") != NULL);
        round_trip = juconf_tree_from_json(
            &config_schema, json, length, &result);
        CHECK(round_trip != NULL);
        CHECK(result == NULL);
        if (round_trip != NULL) {
            const juconf_value *value =
                juconf_tree_get(round_trip, ratio, &result);

            CHECK(value != NULL);
            CHECK(result == NULL);
            CHECK(juconf_value_as_double(value) == -150.0);
            juconf_tree_destroy(round_trip);
        }
        juconf_tree_json_destroy(json);
    }
    juconf_path_destroy(ratio);
    juconf_tree_destroy(tree);
    setlocale(LC_NUMERIC, "C");
}

static void
test_structural_rejections_roll_back_the_whole_mutation(void)
{
    static const char invalid_utf8[] = {
        'b', 'a', 'd', (char)0xc3, (char)0x28
    };
    static const char invalid_key[] = {
        (char)0xff, '\0'
    };
    const char *const invalid_map_segments[] = {
        "servers", invalid_key, "port"
    };
    juconf_tree *tree = make_tree("{}");
    juconf_path *servers = make_path("/servers");
    juconf_path *plugins = make_path("/plugins");
    juconf_path *server = make_path("/server");
    juconf_path *host = make_path("/server/host");
    juconf_path *timeout = make_path("/server/timeout");
    juconf_path *description = make_path("/description");
    juconf_path *invalid_map_entry = make_path_segments(
        invalid_map_segments, 3);
    juconf_result *result = NULL;

    result = NULL;
    CHECK(juconf_tree_create(tree, servers, &result));
    CHECK(result == NULL);
    CHECK(juconf_tree_kind_at(tree, servers, NULL) ==
          JUCONF_NODE_MAP);
    CHECK(juconf_tree_create(tree, plugins, &result));
    CHECK(result == NULL);
    CHECK(juconf_tree_kind_at(tree, plugins, NULL) ==
          JUCONF_NODE_LIST);

    result = NULL;
    CHECK(!juconf_tree_create(tree, host, &result));
    expect_mutation_failure(
        result, JUCONF_STATUS_INVALID_VALUE, "/server/host");
    CHECK(!juconf_tree_contains(tree, server));

    result = NULL;
    CHECK(!juconf_tree_set_uint64(tree, timeout, 7, &result));
    expect_mutation_failure(
        result, JUCONF_STATUS_INVALID_VALUE, "/server/timeout");
    CHECK(!juconf_tree_contains(tree, server));

    result = NULL;
    CHECK(!juconf_tree_set_string(
        tree, description, invalid_utf8, sizeof(invalid_utf8), &result));
    expect_mutation_failure(
        result, JUCONF_STATUS_INVALID_VALUE, "/description");
    CHECK(!juconf_tree_contains(tree, description));

    result = NULL;
    CHECK(!juconf_tree_list_append(
        tree, plugins, invalid_utf8, sizeof(invalid_utf8), &result));
    expect_mutation_failure(
        result, JUCONF_STATUS_INVALID_VALUE, "/plugins");
    CHECK(juconf_tree_child_count(tree, plugins, NULL) == 0);

    result = NULL;
    CHECK(!juconf_tree_set_uint64(
        tree, invalid_map_entry, 1, &result));
    expect_mutation_failure(
        result,
        JUCONF_STATUS_INVALID_VALUE,
        juconf_path_text(invalid_map_entry));
    CHECK(juconf_tree_child_count(tree, servers, NULL) == 0);

    juconf_path_destroy(invalid_map_entry);
    juconf_path_destroy(description);
    juconf_path_destroy(timeout);
    juconf_path_destroy(host);
    juconf_path_destroy(server);
    juconf_path_destroy(plugins);
    juconf_path_destroy(servers);
    juconf_tree_destroy(tree);
}

static void
test_edited_tree_serializes_in_canonical_order(void)
{
    static const char expected[] =
        "{"
        "\"server\":{"
        "\"host\":\"edge\","
        "\"port\":8080,"
        "\"timeout\":-7,"
        "\"ratio\":1.25,"
        "\"enabled\":false,"
        "\"family\":\"ipx\""
        "},"
        "\"servers\":{"
        "\"alpha\":{\"port\":1},"
        "\"zulu\":{\"port\":2}"
        "},"
        "\"plugins\":["
        "{\"name\":\"second\",\"port\":81},"
        "{\"name\":\"first\"}"
        "],"
        "\"description\":\"line\\n\\\"quoted\\\" \\\\ path\""
        "}";
    juconf_tree *tree = make_tree("{}");
    juconf_path *host = make_path("/server/host");
    juconf_path *port = make_path("/server/port");
    juconf_path *timeout = make_path("/server/timeout");
    juconf_path *ratio = make_path("/server/ratio");
    juconf_path *enabled = make_path("/server/enabled");
    juconf_path *family = make_path("/server/family");
    juconf_path *plugins = make_path("/plugins");
    juconf_path *second_port = make_path("/plugins/second/port");
    juconf_path *zulu_port = make_path("/servers/zulu/port");
    juconf_path *alpha_port = make_path("/servers/alpha/port");
    juconf_path *description = make_path("/description");
    juconf_result *result = NULL;
    char *json;
    size_t length = 0;

    CHECK(juconf_tree_set_string(
        tree, family, "ipx", strlen("ipx"), &result));
    CHECK(juconf_tree_set_bool(tree, enabled, false, &result));
    CHECK(juconf_tree_set_double(tree, ratio, 1.25, &result));
    CHECK(juconf_tree_set_int64(tree, timeout, -7, &result));
    CHECK(juconf_tree_set_uint64(tree, port, 8080, &result));
    CHECK(juconf_tree_set_string(
        tree, host, "edge", strlen("edge"), &result));
    CHECK(juconf_tree_list_append(
        tree, plugins, "second", strlen("second"), &result));
    CHECK(juconf_tree_list_append(
        tree, plugins, "first", strlen("first"), &result));
    CHECK(juconf_tree_set_uint64(tree, second_port, 81, &result));
    CHECK(juconf_tree_set_uint64(tree, zulu_port, 2, &result));
    CHECK(juconf_tree_set_uint64(tree, alpha_port, 1, &result));
    CHECK(juconf_tree_set_string(
        tree, description,
        "line\n\"quoted\" \\ path",
        strlen("line\n\"quoted\" \\ path"), &result));
    CHECK(result == NULL);

    json = juconf_tree_to_json(tree, &length, &result);
    CHECK(json != NULL);
    CHECK(result == NULL);
    CHECK(length == strlen(expected));
    if (json != NULL) {
        CHECK(strcmp(json, expected) == 0);
    }

    juconf_tree_json_destroy(json);
    juconf_path_destroy(description);
    juconf_path_destroy(alpha_port);
    juconf_path_destroy(zulu_port);
    juconf_path_destroy(second_port);
    juconf_path_destroy(plugins);
    juconf_path_destroy(family);
    juconf_path_destroy(enabled);
    juconf_path_destroy(ratio);
    juconf_path_destroy(timeout);
    juconf_path_destroy(port);
    juconf_path_destroy(host);
    juconf_tree_destroy(tree);
}

static void
test_json_escapes_nul_and_round_trips_utf8(void)
{
    static const char text[] = "a\"\\\n\0\xc3\xa9";
    juconf_tree *tree = make_tree("{}");
    juconf_tree *round_trip;
    juconf_path *description = make_path("/description");
    juconf_result *result = NULL;
    char *json;
    size_t json_length = 0;
    const juconf_value *value;
    size_t value_length = 0;
    const char *value_text;

    CHECK(juconf_tree_set_string(
        tree, description, text, sizeof(text) - 1, &result));
    CHECK(result == NULL);
    json = juconf_tree_to_json(tree, &json_length, &result);
    CHECK(json != NULL);
    CHECK(result == NULL);
    if (json != NULL) {
        CHECK(strstr(json, "\\u0000") != NULL);
        round_trip = juconf_tree_from_json(
            &config_schema, json, json_length, &result);
        CHECK(round_trip != NULL);
        CHECK(result == NULL);
        if (round_trip != NULL) {
            value = juconf_tree_get(
                round_trip, description, &result);
            CHECK(value != NULL);
            CHECK(result == NULL);
            value_text =
                juconf_value_as_string(value, &value_length);
            CHECK(value_text != NULL);
            CHECK(value_length == sizeof(text) - 1);
            if (value_text != NULL) {
                CHECK(memcmp(
                          value_text, text, sizeof(text) - 1) == 0);
            }
            juconf_tree_destroy(round_trip);
        }
    }
    juconf_tree_json_destroy(json);
    juconf_path_destroy(description);
    juconf_tree_destroy(tree);
}

static void
test_canonical_json_round_trips_double_values_exactly(void)
{
    static const double values[] = {
        0.1, 1.0, -0.0, DBL_MIN, -DBL_MAX, DBL_MAX
    };
    juconf_path *ratio = make_path("/server/ratio");

    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
        juconf_tree *tree = make_tree("{}");
        juconf_tree *round_trip;
        juconf_result *result = NULL;
        char *json;
        size_t json_length = 0;
        const juconf_value *value;
        double decoded;

        CHECK(juconf_tree_set_double(tree, ratio, values[i], &result));
        CHECK(result == NULL);
        json = juconf_tree_to_json(tree, &json_length, &result);
        CHECK(json != NULL);
        CHECK(result == NULL);
        round_trip = juconf_tree_from_json(
            &config_schema, json, json_length, &result);
        CHECK(round_trip != NULL);
        CHECK(result == NULL);
        value = juconf_tree_get(round_trip, ratio, &result);
        CHECK(value != NULL);
        CHECK(result == NULL);
        decoded = juconf_value_as_double(value);
        CHECK(memcmp(&decoded, &values[i], sizeof(decoded)) == 0);

        juconf_tree_destroy(round_trip);
        juconf_tree_json_destroy(json);
        juconf_tree_destroy(tree);
    }
    juconf_path_destroy(ratio);
}

static void
test_canonical_json_round_trips_utf8_schema_names(void)
{
    static const char name[] = "caf\xc3\xa9";
    static const char document[] = "{\"caf\xc3\xa9\":\"value\"}";
    juconf_node_desc fields[1];
    juconf_node_desc root = root_desc;
    juconf_schema_desc schema = config_schema;
    juconf_tree *tree;
    juconf_tree *round_trip;
    juconf_result *result = NULL;
    char *json;
    char *round_trip_json;
    size_t json_length = 0;
    size_t round_trip_length = 0;

    fields[0] = description_desc;
    fields[0].name = name;
    root.children = fields;
    root.child_count = 1;
    schema.root = &root;

    tree = juconf_tree_from_json(
        &schema, document, strlen(document), &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    json = juconf_tree_to_json(tree, &json_length, &result);
    CHECK(json != NULL);
    CHECK(result == NULL);
    round_trip = juconf_tree_from_json(
        &schema, json, json_length, &result);
    CHECK(round_trip != NULL);
    CHECK(result == NULL);
    round_trip_json = juconf_tree_to_json(
        round_trip, &round_trip_length, &result);
    CHECK(round_trip_json != NULL);
    CHECK(result == NULL);
    CHECK(round_trip_length == json_length);
    if (round_trip_json != NULL) {
        CHECK(strcmp(round_trip_json, json) == 0);
    }

    juconf_tree_json_destroy(round_trip_json);
    juconf_tree_destroy(round_trip);
    juconf_tree_json_destroy(json);
    juconf_tree_destroy(tree);
}

int
main(void)
{
    test_create_and_set_leaf_transactionally();
    test_typed_leaves_allow_validation_invalid_values();
    test_named_list_operations_preserve_order_and_identity();
    test_delete_nodes_without_partial_changes();
    test_copy_is_independent_from_the_original();
    test_canonical_json_is_deterministic_and_round_trips();
    test_canonical_json_is_independent_of_numeric_locale();
    test_structural_rejections_roll_back_the_whole_mutation();
    test_edited_tree_serializes_in_canonical_order();
    test_json_escapes_nul_and_round_trips_utf8();
    test_canonical_json_round_trips_double_values_exactly();
    test_canonical_json_round_trips_utf8_schema_names();
    if (failures != 0) {
        fprintf(stderr, "%d test check(s) failed\n", failures);
        return 1;
    }
    return 0;
}
