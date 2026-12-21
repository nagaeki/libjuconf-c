#include <juconf/validate.h>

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

static const juconf_node_validation_desc required_validation = {
    JUCONF_ABI_VERSION,
    true,
    NULL,
    0,
    NULL,
    0,
    NULL
};

static const juconf_constraint_desc port_constraints[] = {
    {
        JUCONF_ABI_VERSION,
        JUCONF_CONSTRAINT_UINT64_MIN,
        {.uint64_value = 1}
    }
};

static const juconf_node_validation_desc port_validation = {
    JUCONF_ABI_VERSION,
    true,
    port_constraints,
    1,
    NULL,
    0,
    NULL
};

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
    &required_validation
};

static const juconf_node_desc root_children[] = {host_desc};

static const juconf_node_desc root_desc = {
    JUCONF_ABI_VERSION,
    "root",
    JUCONF_NODE_OBJECT,
    root_children,
    1,
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_schema_desc config_schema = {
    JUCONF_ABI_VERSION,
    "test.validate",
    1,
    &root_desc,
    NULL,
    0
};

static const juconf_node_desc server_children[] = {host_desc};

static const juconf_node_desc server_desc = {
    JUCONF_ABI_VERSION,
    "server",
    JUCONF_NODE_OBJECT,
    server_children,
    1,
    NULL,
    NULL,
    NULL,
    0,
    NULL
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
    &port_validation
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
    2,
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

static const juconf_node_desc server_entry_children[] = {plugin_port_desc};

static const juconf_node_desc server_entry_desc = {
    JUCONF_ABI_VERSION,
    "server",
    JUCONF_NODE_OBJECT,
    server_entry_children,
    1,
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
    &server_entry_desc,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc nested_root_children[] = {
    server_desc,
    plugins_desc,
    servers_desc
};

static const juconf_node_desc nested_root_desc = {
    JUCONF_ABI_VERSION,
    "root",
    JUCONF_NODE_OBJECT,
    nested_root_children,
    3,
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_schema_desc nested_schema = {
    JUCONF_ABI_VERSION,
    "test.nested",
    2,
    &nested_root_desc,
    NULL,
    0
};

static juconf_tree *
make_tree(const juconf_schema_desc *schema, const char *json)
{
    juconf_result *result = NULL;
    juconf_tree *tree =
        juconf_tree_from_json(schema, json, strlen(json), &result);

    CHECK(tree != NULL);
    CHECK(result == NULL);
    juconf_result_destroy(result);
    return tree;
}

static void
test_missing_required_leaf_is_reported(void)
{
    juconf_tree *tree = make_tree(&config_schema, "{}");
    juconf_result *result = juconf_tree_validate(tree);

    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_MISSING_REQUIRED);
    CHECK(juconf_result_path(result) != NULL);
    if (juconf_result_path(result) != NULL) {
        CHECK(strcmp(juconf_result_path(result), "/host") == 0);
    }
    CHECK(juconf_result_message(result) != NULL);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    tree = make_tree(&config_schema, "{\"host\":\"api.local\"}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
}

static void
test_completeness_visits_nested_nodes_and_skips_missing_optional_nodes(void)
{
    juconf_tree *tree = make_tree(&nested_schema, "{}");
    juconf_result *result = juconf_tree_validate_completeness(tree);

    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    tree = make_tree(&nested_schema, "{\"server\":{}}");
    result = juconf_tree_validate_completeness(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_MISSING_REQUIRED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(juconf_result_path(result), "/server/host") == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    tree = make_tree(
        &nested_schema,
        "{\"plugins\":[{\"name\":\"first\"}]}");
    result = juconf_tree_validate_completeness(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_MISSING_REQUIRED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(juconf_result_path(result), "/plugins/first/port") == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    tree = make_tree(
        &nested_schema,
        "{\"servers\":{\"alpha\":{}}}");
    result = juconf_tree_validate_completeness(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_MISSING_REQUIRED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(juconf_result_path(result), "/servers/alpha/port") == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
}

static juconf_constraint_desc
make_enum_constraint(
    const char *const *values,
    size_t count)
{
    juconf_constraint_desc constraint = {0};

    constraint.abi_version = JUCONF_ABI_VERSION;
    constraint.kind = JUCONF_CONSTRAINT_ENUM_VALUES;
    constraint.value.enum_values.values = values;
    constraint.value.enum_values.count = count;
    return constraint;
}

static juconf_constraint_desc
make_length_constraint(
    juconf_constraint_kind kind,
    size_t length)
{
    juconf_constraint_desc constraint = {0};

    constraint.abi_version = JUCONF_ABI_VERSION;
    constraint.kind = kind;
    constraint.value.length = length;
    return constraint;
}

static juconf_constraint_desc
make_int64_constraint(
    juconf_constraint_kind kind,
    int64_t value)
{
    juconf_constraint_desc constraint = {0};

    constraint.abi_version = JUCONF_ABI_VERSION;
    constraint.kind = kind;
    constraint.value.int64_value = value;
    return constraint;
}

static juconf_constraint_desc
make_uint64_constraint(
    juconf_constraint_kind kind,
    uint64_t value)
{
    juconf_constraint_desc constraint = {0};

    constraint.abi_version = JUCONF_ABI_VERSION;
    constraint.kind = kind;
    constraint.value.uint64_value = value;
    return constraint;
}

static juconf_constraint_desc
make_double_constraint(
    juconf_constraint_kind kind,
    double value)
{
    juconf_constraint_desc constraint = {0};

    constraint.abi_version = JUCONF_ABI_VERSION;
    constraint.kind = kind;
    constraint.value.double_value = value;
    return constraint;
}

static juconf_constraint_desc
make_count_constraint(
    juconf_constraint_kind kind,
    size_t count)
{
    juconf_constraint_desc constraint = {0};

    constraint.abi_version = JUCONF_ABI_VERSION;
    constraint.kind = kind;
    constraint.value.count = count;
    return constraint;
}

static void
expect_leaf_validation_status(
    juconf_node_kind node_kind,
    juconf_leaf_type leaf_type,
    const juconf_constraint_desc *constraints,
    size_t constraint_count,
    const char *json,
    juconf_status expected_status)
{
    juconf_node_desc leaf = {
        JUCONF_ABI_VERSION,
        "value",
        node_kind,
        NULL,
        0,
        NULL,
        NULL,
        NULL,
        leaf_type,
        NULL
    };
    juconf_node_validation_desc validation = {
        JUCONF_ABI_VERSION,
        false,
        constraints,
        constraint_count,
        NULL,
        0,
        NULL
    };
    juconf_node_desc root = {
        JUCONF_ABI_VERSION,
        "root",
        JUCONF_NODE_OBJECT,
        &leaf,
        1,
        NULL,
        NULL,
        NULL,
        0,
        NULL
    };
    juconf_schema_desc schema = {
        JUCONF_ABI_VERSION,
        "test.constraint",
        3,
        &root,
        NULL,
        0
    };
    juconf_tree *tree;
    juconf_result *result;

    leaf.validation = &validation;
    tree = make_tree(&schema, json);
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == expected_status);
    CHECK(juconf_result_message(result) != NULL);
    if (expected_status == JUCONF_STATUS_VALIDATION_FAILED) {
        CHECK(juconf_result_path(result) != NULL &&
              strcmp(juconf_result_path(result), "/value") == 0);
    }
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
}

static void
expect_container_validation_status(
    juconf_node_kind node_kind,
    const juconf_constraint_desc *constraints,
    size_t constraint_count,
    const char *json,
    juconf_status expected_status)
{
    juconf_node_desc name_leaf = {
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
    juconf_node_desc list_item = {
        JUCONF_ABI_VERSION,
        "item",
        JUCONF_NODE_OBJECT,
        &name_leaf,
        1,
        NULL,
        NULL,
        NULL,
        0,
        NULL
    };
    juconf_node_desc map_value = {
        JUCONF_ABI_VERSION,
        "entry",
        JUCONF_NODE_LEAF,
        NULL,
        0,
        NULL,
        NULL,
        NULL,
        JUCONF_LEAF_STRING,
        NULL
    };
    juconf_node_desc values = {
        JUCONF_ABI_VERSION,
        "values",
        node_kind,
        NULL,
        0,
        node_kind == JUCONF_NODE_MAP ? &map_value : NULL,
        node_kind == JUCONF_NODE_LIST ? &list_item : NULL,
        node_kind == JUCONF_NODE_LIST ? "name" : NULL,
        0,
        NULL
    };
    juconf_node_validation_desc validation = {
        JUCONF_ABI_VERSION,
        false,
        constraints,
        constraint_count,
        NULL,
        0,
        NULL
    };
    juconf_node_desc root = {
        JUCONF_ABI_VERSION,
        "root",
        JUCONF_NODE_OBJECT,
        &values,
        1,
        NULL,
        NULL,
        NULL,
        0,
        NULL
    };
    juconf_schema_desc schema = {
        JUCONF_ABI_VERSION,
        "test.container-constraint",
        4,
        &root,
        NULL,
        0
    };
    juconf_tree *tree;
    juconf_result *result;

    values.validation = &validation;
    tree = make_tree(&schema, json);
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == expected_status);
    CHECK(juconf_result_message(result) != NULL);
    if (expected_status == JUCONF_STATUS_VALIDATION_FAILED) {
        CHECK(juconf_result_path(result) != NULL &&
              strcmp(juconf_result_path(result), "/values") == 0);
    }
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
}

static void
test_builtin_constraints_cover_all_initial_rule_kinds(void)
{
    static const char *const families[] = {"inet", "inet6"};
    juconf_constraint_desc constraints[2];
    size_t constraint_count;

    constraints[0] = make_enum_constraint(families, 2);
    expect_leaf_validation_status(
        JUCONF_NODE_LEAF,
        JUCONF_LEAF_ENUM,
        constraints,
        1,
        "{\"value\":\"inet6\"}",
        JUCONF_STATUS_OK);
    expect_leaf_validation_status(
        JUCONF_NODE_LEAF,
        JUCONF_LEAF_ENUM,
        constraints,
        1,
        "{\"value\":\"other\"}",
        JUCONF_STATUS_VALIDATION_FAILED);

    constraints[0] = make_length_constraint(
        JUCONF_CONSTRAINT_STRING_MIN_LENGTH, 3);
    constraints[1] = make_length_constraint(
        JUCONF_CONSTRAINT_STRING_MAX_LENGTH, 5);
    constraint_count = 2;
    expect_leaf_validation_status(
        JUCONF_NODE_LEAF,
        JUCONF_LEAF_STRING,
        constraints,
        constraint_count,
        "{\"value\":\"abc\"}",
        JUCONF_STATUS_OK);
    expect_leaf_validation_status(
        JUCONF_NODE_LEAF,
        JUCONF_LEAF_STRING,
        constraints,
        constraint_count,
        "{\"value\":\"ab\"}",
        JUCONF_STATUS_VALIDATION_FAILED);
    expect_leaf_validation_status(
        JUCONF_NODE_LEAF,
        JUCONF_LEAF_STRING,
        constraints,
        constraint_count,
        "{\"value\":\"abcdef\"}",
        JUCONF_STATUS_VALIDATION_FAILED);

    constraints[0] = make_int64_constraint(
        JUCONF_CONSTRAINT_INT64_MIN, -2);
    constraints[1] = make_int64_constraint(
        JUCONF_CONSTRAINT_INT64_MAX, 2);
    expect_leaf_validation_status(
        JUCONF_NODE_LEAF,
        JUCONF_LEAF_INT64,
        constraints,
        constraint_count,
        "{\"value\":-2}",
        JUCONF_STATUS_OK);
    expect_leaf_validation_status(
        JUCONF_NODE_LEAF,
        JUCONF_LEAF_INT64,
        constraints,
        constraint_count,
        "{\"value\":-3}",
        JUCONF_STATUS_VALIDATION_FAILED);
    expect_leaf_validation_status(
        JUCONF_NODE_LEAF,
        JUCONF_LEAF_INT64,
        constraints,
        constraint_count,
        "{\"value\":3}",
        JUCONF_STATUS_VALIDATION_FAILED);

    constraints[0] = make_uint64_constraint(
        JUCONF_CONSTRAINT_UINT64_MIN, 1);
    constraints[1] = make_uint64_constraint(
        JUCONF_CONSTRAINT_UINT64_MAX, 9);
    expect_leaf_validation_status(
        JUCONF_NODE_LEAF,
        JUCONF_LEAF_UINT64,
        constraints,
        constraint_count,
        "{\"value\":9}",
        JUCONF_STATUS_OK);
    expect_leaf_validation_status(
        JUCONF_NODE_LEAF,
        JUCONF_LEAF_UINT64,
        constraints,
        constraint_count,
        "{\"value\":0}",
        JUCONF_STATUS_VALIDATION_FAILED);
    expect_leaf_validation_status(
        JUCONF_NODE_LEAF,
        JUCONF_LEAF_UINT64,
        constraints,
        constraint_count,
        "{\"value\":10}",
        JUCONF_STATUS_VALIDATION_FAILED);

    constraints[0] = make_double_constraint(
        JUCONF_CONSTRAINT_DOUBLE_MIN, 0.5);
    constraints[1] = make_double_constraint(
        JUCONF_CONSTRAINT_DOUBLE_MAX, 1.5);
    expect_leaf_validation_status(
        JUCONF_NODE_LEAF,
        JUCONF_LEAF_DOUBLE,
        constraints,
        constraint_count,
        "{\"value\":1.25}",
        JUCONF_STATUS_OK);
    expect_leaf_validation_status(
        JUCONF_NODE_LEAF,
        JUCONF_LEAF_DOUBLE,
        constraints,
        constraint_count,
        "{\"value\":0.4}",
        JUCONF_STATUS_VALIDATION_FAILED);
    expect_leaf_validation_status(
        JUCONF_NODE_LEAF,
        JUCONF_LEAF_DOUBLE,
        constraints,
        constraint_count,
        "{\"value\":1.6}",
        JUCONF_STATUS_VALIDATION_FAILED);

    constraints[0] = make_count_constraint(
        JUCONF_CONSTRAINT_LIST_MIN_ITEMS, 1);
    constraints[1] = make_count_constraint(
        JUCONF_CONSTRAINT_LIST_MAX_ITEMS, 2);
    expect_container_validation_status(
        JUCONF_NODE_LIST,
        constraints,
        2,
        "{\"values\":[{\"name\":\"one\"}]}",
        JUCONF_STATUS_OK);
    expect_container_validation_status(
        JUCONF_NODE_LIST,
        constraints,
        2,
        "{\"values\":[]}",
        JUCONF_STATUS_VALIDATION_FAILED);
    expect_container_validation_status(
        JUCONF_NODE_LIST,
        constraints,
        2,
        "{\"values\":[{\"name\":\"one\"},{\"name\":\"two\"},"
        "{\"name\":\"three\"}]}",
        JUCONF_STATUS_VALIDATION_FAILED);

    constraints[0] = make_count_constraint(
        JUCONF_CONSTRAINT_MAP_MIN_ENTRIES, 1);
    constraints[1] = make_count_constraint(
        JUCONF_CONSTRAINT_MAP_MAX_ENTRIES, 2);
    expect_container_validation_status(
        JUCONF_NODE_MAP,
        constraints,
        2,
        "{\"values\":{\"a\":\"x\",\"b\":\"y\"}}",
        JUCONF_STATUS_OK);
    expect_container_validation_status(
        JUCONF_NODE_MAP,
        constraints,
        2,
        "{\"values\":{}}",
        JUCONF_STATUS_VALIDATION_FAILED);
    expect_container_validation_status(
        JUCONF_NODE_MAP,
        constraints,
        2,
        "{\"values\":{\"a\":\"x\",\"b\":\"y\",\"c\":\"z\"}}",
        JUCONF_STATUS_VALIDATION_FAILED);
}

typedef struct callback_probe {
    const char *expected_path;
    juconf_node_kind expected_kind;
    const char *visible_path;
    int *call_count;
} callback_probe;

static juconf_result *
checking_callback(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    const callback_probe *probe = context;
    juconf_path *visible_path;

    CHECK(tree != NULL);
    CHECK(path != NULL);
    CHECK(probe != NULL);
    if (probe == NULL) {
        return NULL;
    }
    ++*probe->call_count;
    CHECK(juconf_path_text(path) != NULL &&
          strcmp(juconf_path_text(path), probe->expected_path) == 0);
    CHECK(juconf_tree_kind_at(tree, path, NULL) == probe->expected_kind);
    visible_path = juconf_path_create(
        probe->visible_path, strlen(probe->visible_path), NULL);
    CHECK(visible_path != NULL);
    if (visible_path != NULL) {
        CHECK(juconf_tree_contains(tree, visible_path));
        juconf_path_destroy(visible_path);
    }
    return NULL;
}

static void
test_callbacks_receive_context_tree_and_path_for_every_node_kind(void)
{
    int leaf_calls = 0;
    int object_calls = 0;
    int list_calls = 0;
    int map_calls = 0;
    callback_probe leaf_probe = {
        "/host", JUCONF_NODE_LEAF, "/plugins/one/port", &leaf_calls
    };
    callback_probe object_probe = {
        "/server", JUCONF_NODE_OBJECT, "/servers/alpha/port",
        &object_calls
    };
    callback_probe list_probe = {
        "/plugins", JUCONF_NODE_LIST, "/host", &list_calls
    };
    callback_probe map_probe = {
        "/servers", JUCONF_NODE_MAP, "/server/host", &map_calls
    };
    juconf_validator_desc leaf_validator = {
        JUCONF_ABI_VERSION,
        checking_callback,
        &leaf_probe
    };
    juconf_validator_desc object_validator = {
        JUCONF_ABI_VERSION,
        checking_callback,
        &object_probe
    };
    juconf_validator_desc list_validator = {
        JUCONF_ABI_VERSION,
        checking_callback,
        &list_probe
    };
    juconf_validator_desc map_validator = {
        JUCONF_ABI_VERSION,
        checking_callback,
        &map_probe
    };
    juconf_node_validation_desc leaf_validation = {
        JUCONF_ABI_VERSION,
        true,
        NULL,
        0,
        &leaf_validator,
        1,
        NULL
    };
    juconf_node_validation_desc object_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &object_validator,
        1,
        NULL
    };
    juconf_node_validation_desc list_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &list_validator,
        1,
        NULL
    };
    juconf_node_validation_desc map_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &map_validator,
        1,
        NULL
    };
    juconf_node_desc host = host_desc;
    juconf_node_desc server = server_desc;
    juconf_node_desc plugins = plugins_desc;
    juconf_node_desc servers = servers_desc;
    juconf_node_desc root_children[4];
    juconf_node_desc root;
    juconf_schema_desc schema;
    juconf_tree *tree;
    juconf_result *result;

    host.validation = &leaf_validation;
    server.validation = &object_validation;
    plugins.validation = &list_validation;
    servers.validation = &map_validation;
    root_children[0] = host;
    root_children[1] = server;
    root_children[2] = plugins;
    root_children[3] = servers;
    root = nested_root_desc;
    root.children = root_children;
    root.child_count = 4;
    schema = nested_schema;
    schema.root = &root;

    tree = make_tree(
        &schema,
        "{\"host\":\"api.local\","
        "\"server\":{\"host\":\"srv.local\"},"
        "\"plugins\":[{\"name\":\"one\",\"port\":1}],"
        "\"servers\":{\"alpha\":{\"port\":2}}}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    CHECK(leaf_calls == 1);
    CHECK(object_calls == 1);
    CHECK(list_calls == 1);
    CHECK(map_calls == 1);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
}

static char recorded_order[16];
static size_t recorded_order_count;

static juconf_result *
recording_callback(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    const char *marker = context;

    CHECK(tree != NULL);
    CHECK(path != NULL);
    CHECK(marker != NULL);
    if (marker != NULL &&
        recorded_order_count < sizeof(recorded_order)) {
        recorded_order[recorded_order_count++] = *marker;
    }
    return NULL;
}

static juconf_result *
descendant_failure_callback(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    int *calls = (int *)context;
    juconf_path *descendant =
        juconf_path_create("/server/host", sizeof("/server/host") - 1, NULL);
    juconf_result *failure;

    CHECK(tree != NULL);
    CHECK(path != NULL);
    (void)path;
    ++*calls;
    CHECK(descendant != NULL);
    failure = juconf_validation_failure("host rejected", descendant);
    juconf_path_destroy(descendant);
    return failure;
}

static juconf_result *
counting_callback(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    int *calls = (int *)context;

    CHECK(tree != NULL);
    CHECK(path != NULL);
    ++*calls;
    return NULL;
}

typedef struct section_reference_probe {
    int *calls;
    const char *reference_path;
    const char *expected_value;
} section_reference_probe;

static juconf_result *
section_reference_callback(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    const section_reference_probe *probe = context;
    juconf_path *reference_path;
    const juconf_value *value;
    const char *actual;
    size_t actual_length = 0;

    CHECK(tree != NULL);
    CHECK(path != NULL);
    CHECK(probe != NULL);
    ++*probe->calls;
    reference_path = juconf_path_create(
        probe->reference_path,
        strlen(probe->reference_path),
        NULL);
    CHECK(reference_path != NULL);
    value = juconf_tree_get(tree, reference_path, NULL);
    juconf_path_destroy(reference_path);
    CHECK(value != NULL);
    actual = juconf_value_as_string(value, &actual_length);
    CHECK(actual != NULL);
    if (actual != NULL &&
        actual_length == strlen(probe->expected_value) &&
        memcmp(actual, probe->expected_value, actual_length) == 0) {
        return NULL;
    }
    return juconf_validation_failure(
        "referenced firewall value is not accepted",
        path);
}

static juconf_result *
blank_failure_callback(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    int *calls = (int *)context;

    CHECK(tree != NULL);
    CHECK(path != NULL);
    ++*calls;
    return juconf_validation_failure(NULL, NULL);
}

typedef struct message_failure_probe {
    int *calls;
    const char *message;
} message_failure_probe;

static juconf_result *
message_failure_callback(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    const message_failure_probe *probe = context;

    CHECK(tree != NULL);
    CHECK(path != NULL);
    ++*probe->calls;
    return juconf_validation_failure(probe->message, path);
}

static void
test_completeness_before_semantics_and_semantic_order(void)
{
    static const char *const safe_values[] = {"safe"};
    static const char leaf_marker[] = "L";
    static const char root_marker[] = "R";
    juconf_constraint_desc mode_constraints[1];
    int mode_callback_calls = 0;
    juconf_validator_desc mode_validators[1];
    juconf_validator_desc value_validators[1];
    juconf_validator_desc root_validators[1];
    juconf_node_validation_desc mode_validation;
    juconf_node_validation_desc token_validation = required_validation;
    juconf_node_validation_desc value_validation;
    juconf_node_validation_desc root_validation;
    juconf_node_desc mode = host_desc;
    juconf_node_desc token = host_desc;
    juconf_node_desc value = plugin_port_desc;
    juconf_node_desc first_root_children[2];
    juconf_node_desc semantic_root_children[1];
    juconf_node_desc first_root = nested_root_desc;
    juconf_node_desc semantic_root = nested_root_desc;
    juconf_schema_desc first_schema = nested_schema;
    juconf_schema_desc semantic_schema = nested_schema;
    juconf_tree *tree;
    juconf_result *result;

    mode.name = "mode";
    mode.leaf_type = JUCONF_LEAF_ENUM;
    mode_constraints[0] = make_enum_constraint(safe_values, 1);
    mode_validators[0].abi_version = JUCONF_ABI_VERSION;
    mode_validators[0].callback = counting_callback;
    mode_validators[0].context = &mode_callback_calls;
    mode_validation.abi_version = JUCONF_ABI_VERSION;
    mode_validation.required = false;
    mode_validation.constraints = mode_constraints;
    mode_validation.constraint_count = 1;
    mode_validation.validators = mode_validators;
    mode_validation.validator_count = 1;
    mode_validation.section = NULL;
    mode.validation = &mode_validation;

    token.name = "token";
    token.leaf_type = JUCONF_LEAF_STRING;
    token.validation = &token_validation;
    first_root_children[0] = mode;
    first_root_children[1] = token;
    first_root.children = first_root_children;
    first_root.child_count = 2;
    first_schema.root = &first_root;

    tree = make_tree(&first_schema, "{\"mode\":\"unsafe\"}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_MISSING_REQUIRED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(juconf_result_path(result), "/token") == 0);
    CHECK(mode_callback_calls == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    value.name = "value";
    value.leaf_type = JUCONF_LEAF_INT64;
    mode_constraints[0] = make_int64_constraint(
        JUCONF_CONSTRAINT_INT64_MIN, 1);
    value_validators[0].abi_version = JUCONF_ABI_VERSION;
    value_validators[0].callback = recording_callback;
    value_validators[0].context = leaf_marker;
    value_validation.abi_version = JUCONF_ABI_VERSION;
    value_validation.required = false;
    value_validation.constraints = mode_constraints;
    value_validation.constraint_count = 1;
    value_validation.validators = value_validators;
    value_validation.validator_count = 1;
    value_validation.section = NULL;
    value.validation = &value_validation;

    root_validators[0].abi_version = JUCONF_ABI_VERSION;
    root_validators[0].callback = recording_callback;
    root_validators[0].context = root_marker;
    root_validation.abi_version = JUCONF_ABI_VERSION;
    root_validation.required = false;
    root_validation.constraints = NULL;
    root_validation.constraint_count = 0;
    root_validation.validators = root_validators;
    root_validation.validator_count = 1;
    root_validation.section = NULL;
    semantic_root_children[0] = value;
    semantic_root.children = semantic_root_children;
    semantic_root.child_count = 1;
    semantic_root.validation = &root_validation;
    semantic_schema.root = &semantic_root;

    recorded_order_count = 0;
    tree = make_tree(&semantic_schema, "{\"value\":2}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    CHECK(recorded_order_count == 2);
    CHECK(recorded_order_count == 2 &&
          recorded_order[0] == 'L' && recorded_order[1] == 'R');
    juconf_result_destroy(result);

    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    CHECK(recorded_order_count == 4);
    if (recorded_order_count == 4) {
        CHECK(memcmp(recorded_order, "LRLR", 4) == 0);
    }
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    recorded_order_count = 0;
    tree = make_tree(&semantic_schema, "{\"value\":0}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(recorded_order_count == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
}

static void
test_callback_path_override_and_first_failure_are_returned(void)
{
    int override_calls = 0;
    int later_calls = 0;
    int root_calls = 0;
    juconf_validator_desc server_validators[2];
    juconf_validator_desc root_validators[1];
    juconf_node_validation_desc server_validation;
    juconf_node_validation_desc root_validation;
    juconf_node_desc server = server_desc;
    juconf_node_desc root_children[1];
    juconf_node_desc root = nested_root_desc;
    juconf_schema_desc schema = nested_schema;
    juconf_tree *tree;
    juconf_result *result;

    server_validators[0].abi_version = JUCONF_ABI_VERSION;
    server_validators[0].callback = descendant_failure_callback;
    server_validators[0].context = &override_calls;
    server_validators[1].abi_version = JUCONF_ABI_VERSION;
    server_validators[1].callback = counting_callback;
    server_validators[1].context = &later_calls;
    server_validation.abi_version = JUCONF_ABI_VERSION;
    server_validation.required = false;
    server_validation.constraints = NULL;
    server_validation.constraint_count = 0;
    server_validation.validators = server_validators;
    server_validation.validator_count = 2;
    server_validation.section = NULL;
    server.validation = &server_validation;

    root_validators[0].abi_version = JUCONF_ABI_VERSION;
    root_validators[0].callback = counting_callback;
    root_validators[0].context = &root_calls;
    root_validation = required_validation;
    root_validation.required = false;
    root_validation.validators = root_validators;
    root_validation.validator_count = 1;
    root_children[0] = server;
    root.children = root_children;
    root.child_count = 1;
    root.validation = &root_validation;
    schema.root = &root;

    tree = make_tree(&schema, "{\"server\":{\"host\":\"bad.local\"}}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(juconf_result_path(result), "/server/host") == 0);
    CHECK(juconf_result_message(result) != NULL &&
          strcmp(juconf_result_message(result), "host rejected") == 0);
    CHECK(override_calls == 1);
    CHECK(later_calls == 0);
    CHECK(root_calls == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
}

static void
test_deterministic_traversal_and_json_key_order_independence(void)
{
    static const char *const accepted[] = {"ok"};
    juconf_constraint_desc constraints[1];
    juconf_node_validation_desc validation = {
        JUCONF_ABI_VERSION,
        false,
        constraints,
        1,
        NULL,
        0,
        NULL
    };
    juconf_node_desc second = host_desc;
    juconf_node_desc first = host_desc;
    juconf_node_desc object_children[2];
    juconf_node_desc object_root = nested_root_desc;
    juconf_schema_desc object_schema = nested_schema;
    juconf_node_desc map_root = nested_root_desc;
    juconf_node_desc map_children[1];
    juconf_node_desc entries = servers_desc;
    juconf_node_desc entry = plugin_port_desc;
    juconf_schema_desc schema;
    juconf_tree *tree;
    juconf_result *result;

    constraints[0] = make_enum_constraint(accepted, 1);
    second.name = "second";
    second.leaf_type = JUCONF_LEAF_ENUM;
    second.validation = &validation;
    first.name = "first";
    first.leaf_type = JUCONF_LEAF_ENUM;
    first.validation = &validation;
    object_children[0] = second;
    object_children[1] = first;
    object_root.children = object_children;
    object_root.child_count = 2;
    object_schema.root = &object_root;

    tree = make_tree(
        &object_schema,
        "{\"first\":\"bad-first\",\"second\":\"bad-second\"}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(juconf_result_path(result), "/second") == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    tree = make_tree(
        &nested_schema,
        "{\"plugins\":["
        "{\"name\":\"zeta\",\"port\":0},"
        "{\"name\":\"alpha\",\"port\":0}]}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(juconf_result_path(result), "/plugins/zeta/port") == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    tree = make_tree(
        &nested_schema,
        "{\"plugins\":["
        "{\"name\":\"one\",\"port\":1},"
        "{\"name\":\"two\",\"port\":0}]}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(juconf_result_path(result), "/plugins/two/port") == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    constraints[0] = make_uint64_constraint(
        JUCONF_CONSTRAINT_UINT64_MIN, 1);
    entry.validation = &validation;
    entries.name = "entries";
    entries.dynamic_child = &entry;
    map_children[0] = entries;
    map_root.children = map_children;
    map_root.child_count = 1;
    schema = nested_schema;
    schema.root = &map_root;

    tree = make_tree(
        &schema,
        "{\"entries\":{\"zeta\":0,\"alpha\":0}}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(juconf_result_path(result), "/entries/alpha") == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    tree = make_tree(
        &schema,
        "{\"entries\":{\"alpha\":0,\"zeta\":0}}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(juconf_result_path(result), "/entries/alpha") == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
}

static void
expect_validation_declaration_status(
    const juconf_node_validation_desc *validation,
    juconf_status expected_status)
{
    juconf_node_desc leaf = host_desc;
    juconf_node_desc root = nested_root_desc;
    juconf_schema_desc schema = nested_schema;
    juconf_tree *tree;
    juconf_result *result;

    leaf.validation = validation;
    root.children = &leaf;
    root.child_count = 1;
    root.validation = NULL;
    schema.root = &root;
    tree = make_tree(&schema, "{}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == expected_status);
    CHECK(juconf_result_message(result) != NULL);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
}

static void
test_validation_declarations_are_checked_before_instances(void)
{
    static const char *const duplicate_values[] = {"same", "same"};
    static const char *const null_value[] = {NULL};
    juconf_constraint_desc constraint;
    juconf_constraint_desc constraints[2];
    juconf_validator_desc validator = {
        JUCONF_ABI_VERSION,
        checking_callback,
        NULL
    };
    juconf_node_validation_desc validation = {
        JUCONF_ABI_VERSION,
        false,
        &constraint,
        1,
        NULL,
        0,
        NULL
    };

    constraint = make_int64_constraint(
        (juconf_constraint_kind)99, 1);
    expect_validation_declaration_status(
        &validation, JUCONF_STATUS_INVALID_SCHEMA);

    constraint = make_enum_constraint(duplicate_values, 2);
    expect_validation_declaration_status(
        &validation, JUCONF_STATUS_INVALID_SCHEMA);

    constraint = make_enum_constraint(null_value, 1);
    expect_validation_declaration_status(
        &validation, JUCONF_STATUS_INVALID_SCHEMA);

    constraint = make_length_constraint(
        JUCONF_CONSTRAINT_STRING_MIN_LENGTH, 1);
    /* host_desc is a string leaf, so this rule is compatible. */
    expect_validation_declaration_status(
        &validation, JUCONF_STATUS_OK);

    constraint = make_int64_constraint(
        JUCONF_CONSTRAINT_INT64_MIN, 1);
    expect_validation_declaration_status(
        &validation, JUCONF_STATUS_INVALID_SCHEMA);

    constraints[0] = make_length_constraint(
        JUCONF_CONSTRAINT_STRING_MIN_LENGTH, 5);
    constraints[1] = make_length_constraint(
        JUCONF_CONSTRAINT_STRING_MAX_LENGTH, 3);
    validation.constraints = constraints;
    validation.constraint_count = 2;
    expect_validation_declaration_status(
        &validation, JUCONF_STATUS_INVALID_SCHEMA);

    validation.constraints = NULL;
    validation.constraint_count = 1;
    expect_validation_declaration_status(
        &validation, JUCONF_STATUS_INVALID_SCHEMA);

    constraint = make_enum_constraint(duplicate_values, 1);
    constraint.abi_version = 99;
    validation.constraints = &constraint;
    validation.constraint_count = 1;
    expect_validation_declaration_status(
        &validation, JUCONF_STATUS_INVALID_SCHEMA);

    constraint = make_length_constraint(
        JUCONF_CONSTRAINT_STRING_MIN_LENGTH, 1);
    validation.validators = &validator;
    validation.validator_count = 1;
    expect_validation_declaration_status(
        &validation, JUCONF_STATUS_OK);

    validator.callback = NULL;
    expect_validation_declaration_status(
        &validation, JUCONF_STATUS_INVALID_SCHEMA);

    validator.callback = checking_callback;
    validator.abi_version = 99;
    expect_validation_declaration_status(
        &validation, JUCONF_STATUS_INVALID_SCHEMA);

    validation.validators = NULL;
    validation.validator_count = 1;
    expect_validation_declaration_status(
        &validation, JUCONF_STATUS_INVALID_SCHEMA);

    validation.validators = NULL;
    validation.validator_count = 0;
    validation.abi_version = 99;
    expect_validation_declaration_status(
        &validation, JUCONF_STATUS_INVALID_SCHEMA);

    validation.abi_version = JUCONF_ABI_VERSION;
    validation.required = true;
    validation.validators = NULL;
    validation.validator_count = 0;
    validation.constraints = NULL;
    validation.constraint_count = 0;
    expect_validation_declaration_status(
        &validation, JUCONF_STATUS_MISSING_REQUIRED);
}

static void
test_required_containers_and_absent_optional_rules(void)
{
    static const char *const accepted[] = {"ok"};
    juconf_constraint_desc optional_constraints[1];
    int optional_calls = 0;
    juconf_validator_desc optional_validators[1];
    juconf_node_validation_desc optional_validation;
    juconf_node_desc optional = host_desc;
    juconf_node_desc empty_object = {
        JUCONF_ABI_VERSION,
        "object",
        JUCONF_NODE_OBJECT,
        NULL,
        0,
        NULL,
        NULL,
        NULL,
        0,
        &required_validation
    };
    juconf_node_desc list_name = {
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
    juconf_node_desc list_item = {
        JUCONF_ABI_VERSION,
        "item",
        JUCONF_NODE_OBJECT,
        &list_name,
        1,
        NULL,
        NULL,
        NULL,
        0,
        NULL
    };
    juconf_node_desc required_list = {
        JUCONF_ABI_VERSION,
        "list",
        JUCONF_NODE_LIST,
        NULL,
        0,
        NULL,
        &list_item,
        "name",
        0,
        &required_validation
    };
    juconf_node_desc map_value = {
        JUCONF_ABI_VERSION,
        "entry",
        JUCONF_NODE_LEAF,
        NULL,
        0,
        NULL,
        NULL,
        NULL,
        JUCONF_LEAF_STRING,
        NULL
    };
    juconf_node_desc required_map = {
        JUCONF_ABI_VERSION,
        "map",
        JUCONF_NODE_MAP,
        NULL,
        0,
        &map_value,
        NULL,
        NULL,
        0,
        &required_validation
    };
    juconf_node_desc root_children[3];
    juconf_node_desc root = nested_root_desc;
    juconf_schema_desc schema = nested_schema;
    juconf_tree *tree;
    juconf_result *result;

    root_children[0] = empty_object;
    root_children[1] = required_list;
    root_children[2] = required_map;
    root.children = root_children;
    root.child_count = 3;
    schema.root = &root;

    tree = make_tree(&schema, "{}");
    result = juconf_tree_validate_completeness(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_MISSING_REQUIRED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(juconf_result_path(result), "/object") == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    tree = make_tree(&schema, "{\"object\":{}}");
    result = juconf_tree_validate_completeness(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_MISSING_REQUIRED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(juconf_result_path(result), "/list") == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    tree = make_tree(&schema, "{\"object\":{},\"list\":[]}");
    result = juconf_tree_validate_completeness(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_MISSING_REQUIRED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(juconf_result_path(result), "/map") == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    tree = make_tree(
        &schema,
        "{\"object\":{},\"list\":[],\"map\":{}}");
    result = juconf_tree_validate_completeness(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    optional.name = "optional";
    optional.leaf_type = JUCONF_LEAF_ENUM;
    optional_constraints[0] = make_enum_constraint(accepted, 1);
    optional_validators[0].abi_version = JUCONF_ABI_VERSION;
    optional_validators[0].callback = counting_callback;
    optional_validators[0].context = &optional_calls;
    optional_validation.abi_version = JUCONF_ABI_VERSION;
    optional_validation.required = false;
    optional_validation.constraints = optional_constraints;
    optional_validation.constraint_count = 1;
    optional_validation.validators = optional_validators;
    optional_validation.validator_count = 1;
    optional_validation.section = NULL;
    optional.validation = &optional_validation;
    root.children = &optional;
    root.child_count = 1;

    tree = make_tree(&schema, "{}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    CHECK(optional_calls == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
}

static void
test_builtin_constraints_use_declared_order(void)
{
    static const char *const accepted[] = {"ok"};
    juconf_constraint_desc constraints[2];
    juconf_node_desc leaf = host_desc;
    juconf_node_validation_desc validation = {
        JUCONF_ABI_VERSION,
        false,
        constraints,
        2,
        NULL,
        0,
        NULL
    };
    juconf_node_desc root = nested_root_desc;
    juconf_schema_desc schema = nested_schema;
    juconf_tree *tree;
    juconf_result *result;

    leaf.name = "value";
    leaf.leaf_type = JUCONF_LEAF_ENUM;
    leaf.validation = &validation;
    root.children = &leaf;
    root.child_count = 1;
    schema.root = &root;

    constraints[0] = make_enum_constraint(accepted, 1);
    constraints[1] = make_length_constraint(
        JUCONF_CONSTRAINT_STRING_MAX_LENGTH, 2);
    tree = make_tree(&schema, "{\"value\":\"bad\"}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_message(result) != NULL &&
          strcmp(juconf_result_message(result),
                 "value is not one of the allowed enum values") == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    constraints[0] = make_length_constraint(
        JUCONF_CONSTRAINT_STRING_MAX_LENGTH, 2);
    constraints[1] = make_enum_constraint(accepted, 1);
    tree = make_tree(&schema, "{\"value\":\"bad\"}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_message(result) != NULL &&
          strcmp(juconf_result_message(result),
                 "string length is above the maximum") == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
}

static void
test_callback_failure_defaults_message_and_current_path(void)
{
    int calls = 0;
    juconf_validator_desc validator = {
        JUCONF_ABI_VERSION,
        blank_failure_callback,
        &calls
    };
    juconf_node_validation_desc validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &validator,
        1,
        NULL
    };
    juconf_node_desc leaf = host_desc;
    juconf_node_desc root = nested_root_desc;
    juconf_schema_desc schema = nested_schema;
    juconf_tree *tree;
    juconf_result *result;

    leaf.validation = &validation;
    root.children = &leaf;
    root.child_count = 1;
    schema.root = &root;

    tree = make_tree(&schema, "{\"host\":\"api.local\"}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(juconf_result_path(result), "/host") == 0);
    CHECK(juconf_result_message(result) != NULL &&
          juconf_result_message(result)[0] != '\0');
    CHECK(calls == 1);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
}

static void
test_json_validation_returns_owned_tree_on_success(void)
{
    static const char document[] = "{\"host\":\"api.local\"}";
    juconf_result *result = NULL;
    juconf_tree *tree = juconf_tree_validate_json(
        &config_schema, document, strlen(document), &result);
    juconf_path *path = NULL;
    const juconf_value *value;
    size_t length = 0;
    juconf_result *tree_result;

    CHECK(tree != NULL);
    CHECK(result == NULL);
    CHECK(juconf_tree_schema(tree) == &config_schema);
    tree_result = juconf_tree_validate(tree);
    CHECK(tree_result != NULL);
    CHECK(juconf_result_status(tree_result) == JUCONF_STATUS_OK);
    juconf_result_destroy(tree_result);
    path = juconf_path_create("/host", strlen("/host"), NULL);
    value = juconf_tree_get(tree, path, NULL);
    CHECK(value != NULL);
    if (value != NULL) {
        CHECK(juconf_value_type(value) == JUCONF_LEAF_STRING);
        CHECK(juconf_value_as_string(value, &length) != NULL);
        CHECK(length == strlen("api.local"));
        CHECK(strncmp(
                  juconf_value_as_string(value, NULL),
                  "api.local",
                  length) == 0);
    }
    juconf_path_destroy(path);
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
}

static void
expect_json_validation_failure(
    const juconf_schema_desc *schema,
    const char *document,
    juconf_status expected_status,
    const char *expected_path)
{
    juconf_result *result = NULL;
    juconf_tree *tree = juconf_tree_validate_json(
        schema, document, strlen(document), &result);

    CHECK(tree == NULL);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) == expected_status);
        CHECK(juconf_result_message(result) != NULL);
        if (expected_path != NULL) {
            CHECK(juconf_result_path(result) != NULL);
            if (juconf_result_path(result) != NULL) {
                CHECK(strcmp(juconf_result_path(result), expected_path) == 0);
            }
        }
    }
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
}

static void
test_json_validation_retains_decoding_failures(void)
{
    expect_json_validation_failure(
        &config_schema, "{", JUCONF_STATUS_INVALID_JSON, NULL);
    expect_json_validation_failure(
        &config_schema,
        "{\"unexpected\":true}",
        JUCONF_STATUS_UNKNOWN_FIELD,
        "/unexpected");
    expect_json_validation_failure(
        &config_schema,
        "[]",
        JUCONF_STATUS_INVALID_VALUE,
        "/");
    expect_json_validation_failure(
        &config_schema,
        "{\"host\":42}",
        JUCONF_STATUS_INVALID_VALUE,
        "/host");

    CHECK(juconf_tree_validate_json(
              &config_schema, "{", 1, NULL) == NULL);
}

static void
expect_json_validation_matches_tree_failure(
    const juconf_schema_desc *schema,
    const char *document)
{
    juconf_tree *decoded = make_tree(schema, document);
    juconf_result *tree_result = juconf_tree_validate(decoded);
    juconf_result *json_result = NULL;
    juconf_tree *json_tree = juconf_tree_validate_json(
        schema, document, strlen(document), &json_result);

    CHECK(tree_result != NULL);
    CHECK(json_tree == NULL);
    CHECK(json_result != NULL);
    if (tree_result != NULL && json_result != NULL) {
        CHECK(juconf_result_status(json_result) ==
              juconf_result_status(tree_result));
        CHECK(juconf_result_status(json_result) != JUCONF_STATUS_OK);
        CHECK(juconf_result_message(tree_result) != NULL);
        CHECK(juconf_result_message(json_result) != NULL);
        if (juconf_result_message(tree_result) != NULL &&
            juconf_result_message(json_result) != NULL) {
            CHECK(strcmp(
                      juconf_result_message(json_result),
                      juconf_result_message(tree_result)) == 0);
        }
        CHECK(juconf_result_path(tree_result) != NULL);
        CHECK(juconf_result_path(json_result) != NULL);
        if (juconf_result_path(tree_result) != NULL &&
            juconf_result_path(json_result) != NULL) {
            CHECK(strcmp(
                      juconf_result_path(json_result),
                      juconf_result_path(tree_result)) == 0);
        }
    }

    juconf_tree_destroy(json_tree);
    juconf_result_destroy(json_result);
    juconf_result_destroy(tree_result);
    juconf_tree_destroy(decoded);
}

static void
test_json_validation_returns_no_tree_for_validation_failures(void)
{
    expect_json_validation_matches_tree_failure(&config_schema, "{}");
    expect_json_validation_matches_tree_failure(
        &nested_schema,
        "{\"plugins\":[{\"name\":\"bad\",\"port\":0}]}");

    CHECK(juconf_tree_validate_json(
              &config_schema, "{}", 2, NULL) == NULL);
}

static void
test_json_validation_checks_declarations_before_decoding(void)
{
    juconf_node_validation_desc invalid_validation = {
        JUCONF_ABI_VERSION + 1,
        false,
        NULL,
        0,
        NULL,
        0,
        NULL
    };
    juconf_node_desc host = host_desc;
    juconf_node_desc root = root_desc;
    juconf_schema_desc schema = config_schema;
    juconf_tree *tree;
    juconf_result *result = NULL;

    host.validation = &invalid_validation;
    root.children = &host;
    schema.root = &root;

    tree = juconf_tree_validate_json(&schema, "{", 1, &result);
    CHECK(tree == NULL);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_SCHEMA);
        CHECK(juconf_result_path(result) == NULL);
    }
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
}

static void
test_named_section_validation_is_isolated_from_other_sections(void)
{
    static const juconf_validation_section_desc interfaces_section = {
        JUCONF_ABI_VERSION,
        "interfaces"
    };
    static const juconf_validation_section_desc firewall_section = {
        JUCONF_ABI_VERSION,
        "firewall"
    };
    static const juconf_node_validation_desc interface_host_validation = {
        JUCONF_ABI_VERSION,
        true,
        NULL,
        0,
        NULL,
        0,
        &interfaces_section
    };
    static const juconf_node_validation_desc firewall_name_validation = {
        JUCONF_ABI_VERSION,
        true,
        NULL,
        0,
        NULL,
        0,
        &firewall_section
    };
    static const juconf_node_desc interface_host = {
        JUCONF_ABI_VERSION,
        "host",
        JUCONF_NODE_LEAF,
        NULL,
        0,
        NULL,
        NULL,
        NULL,
        JUCONF_LEAF_STRING,
        &interface_host_validation
    };
    static const juconf_node_desc firewall_name = {
        JUCONF_ABI_VERSION,
        "name",
        JUCONF_NODE_LEAF,
        NULL,
        0,
        NULL,
        NULL,
        NULL,
        JUCONF_LEAF_STRING,
        &firewall_name_validation
    };
    static const juconf_node_desc interfaces = {
        JUCONF_ABI_VERSION,
        "interfaces",
        JUCONF_NODE_OBJECT,
        &interface_host,
        1,
        NULL,
        NULL,
        NULL,
        0,
        NULL
    };
    static const juconf_node_desc firewall = {
        JUCONF_ABI_VERSION,
        "firewall",
        JUCONF_NODE_OBJECT,
        &firewall_name,
        1,
        NULL,
        NULL,
        NULL,
        0,
        NULL
    };
    static const juconf_node_desc root_children[] = {
        interfaces,
        firewall
    };
    static const juconf_node_desc root = {
        JUCONF_ABI_VERSION,
        "root",
        JUCONF_NODE_OBJECT,
        root_children,
        2,
        NULL,
        NULL,
        NULL,
        0,
        NULL
    };
    static const juconf_validation_section_desc sections[] = {
        interfaces_section,
        firewall_section
    };
    static const juconf_schema_desc schema = {
        JUCONF_ABI_VERSION,
        "test.sections",
        1,
        &root,
        sections,
        2
    };
    juconf_tree *tree = make_tree(
        &schema,
        "{\"interfaces\":{},\"firewall\":{}}");
    juconf_result *result =
        juconf_tree_validate_section(tree, "interfaces");

    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_MISSING_REQUIRED);
    CHECK(juconf_result_path(result) != NULL);
    if (juconf_result_path(result) != NULL) {
        CHECK(strcmp(juconf_result_path(result), "/interfaces/host") == 0);
    }
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    tree = make_tree(
        &schema,
        "{\"interfaces\":{\"host\":\"ge-0/0/0\"},\"firewall\":{}}");
    result = juconf_tree_validate_section(tree, "interfaces");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);

    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_MISSING_REQUIRED);
    CHECK(juconf_result_path(result) != NULL);
    if (juconf_result_path(result) != NULL) {
        CHECK(strcmp(juconf_result_path(result), "/firewall/name") == 0);
    }
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
}

static void
test_section_callback_can_read_another_section_without_running_its_rules(
    void)
{
    static const juconf_validation_section_desc interfaces_section =
        JUCONF_VALIDATION_SECTION("interfaces");
    static const juconf_validation_section_desc firewall_section =
        JUCONF_VALIDATION_SECTION("firewall");
    int interface_calls = 0;
    int firewall_calls = 0;
    section_reference_probe probe = {
        &interface_calls,
        "/firewall/name",
        "trusted"
    };
    juconf_validator_desc interface_validator = {
        JUCONF_ABI_VERSION,
        section_reference_callback,
        &probe
    };
    juconf_validator_desc firewall_validator = {
        JUCONF_ABI_VERSION,
        blank_failure_callback,
        &firewall_calls
    };
    juconf_node_validation_desc interface_validation = {
        JUCONF_ABI_VERSION,
        true,
        NULL,
        0,
        &interface_validator,
        1,
        &interfaces_section
    };
    juconf_node_validation_desc firewall_validation = {
        JUCONF_ABI_VERSION,
        true,
        NULL,
        0,
        &firewall_validator,
        1,
        &firewall_section
    };
    juconf_node_desc interface_host = host_desc;
    juconf_node_desc firewall_name = host_desc;
    juconf_node_desc interfaces = server_desc;
    juconf_node_desc firewall = server_desc;
    juconf_node_desc root_children[2];
    juconf_node_desc root = nested_root_desc;
    juconf_validation_section_desc sections[2];
    juconf_schema_desc schema = nested_schema;
    juconf_tree *tree;
    juconf_result *result;

    interface_host.name = "host";
    interface_host.validation = &interface_validation;
    firewall_name.name = "name";
    firewall_name.validation = &firewall_validation;
    interfaces.name = "interfaces";
    interfaces.children = &interface_host;
    interfaces.child_count = 1;
    interfaces.validation = NULL;
    firewall.name = "firewall";
    firewall.children = &firewall_name;
    firewall.child_count = 1;
    firewall.validation = NULL;
    root_children[0] = interfaces;
    root_children[1] = firewall;
    root.children = root_children;
    root.child_count = 2;
    root.validation = NULL;
    sections[0] = interfaces_section;
    sections[1] = firewall_section;
    schema.root = &root;
    schema.validation_sections = sections;
    schema.validation_section_count = 2;

    tree = make_tree(
        &schema,
        "{\"interfaces\":{\"host\":\"ge-0/0/0\"},"
        "\"firewall\":{\"name\":\"trusted\"}}");
    result = juconf_tree_validate_section(tree, "interfaces");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    CHECK(interface_calls == 1);
    CHECK(firewall_calls == 0);
    juconf_result_destroy(result);

    result = juconf_tree_validate_completeness_section(
        tree, "interfaces");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    CHECK(interface_calls == 1);
    CHECK(firewall_calls == 0);
    juconf_result_destroy(result);

    result = juconf_tree_validate_section(tree, "firewall");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) ==
          JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_path(result) != NULL);
    if (juconf_result_path(result) != NULL) {
        CHECK(strcmp(juconf_result_path(result), "/firewall/name") == 0);
    }
    CHECK(interface_calls == 1);
    CHECK(firewall_calls == 1);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    tree = make_tree(
        &schema,
        "{\"interfaces\":{\"host\":\"ge-0/0/0\"},"
        "\"firewall\":{\"name\":\"untrusted\"}}");
    result = juconf_tree_validate_section(tree, "interfaces");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) ==
          JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_message(result) != NULL);
    if (juconf_result_message(result) != NULL) {
        CHECK(strcmp(
                  juconf_result_message(result),
                  "referenced firewall value is not accepted") == 0);
    }
    CHECK(juconf_result_path(result) != NULL);
    if (juconf_result_path(result) != NULL) {
        CHECK(strcmp(juconf_result_path(result), "/interfaces/host") == 0);
    }
    CHECK(interface_calls == 2);
    CHECK(firewall_calls == 1);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
}

static void
test_whole_validation_uses_section_order_and_first_failure(void)
{
    static const juconf_validation_section_desc interfaces_section =
        JUCONF_VALIDATION_SECTION("interfaces");
    static const juconf_validation_section_desc firewall_section =
        JUCONF_VALIDATION_SECTION("firewall");
    const juconf_validation_section_desc forward_sections[] = {
        interfaces_section,
        firewall_section
    };
    const juconf_validation_section_desc reversed_sections[] = {
        firewall_section,
        interfaces_section
    };
    int interface_calls = 0;
    message_failure_probe interface_probe = {
        &interface_calls,
        "interfaces rejected"
    };
    juconf_validator_desc interface_validator = {
        JUCONF_ABI_VERSION,
        message_failure_callback,
        &interface_probe
    };
    juconf_node_validation_desc interface_validation = {
        JUCONF_ABI_VERSION,
        true,
        NULL,
        0,
        &interface_validator,
        1,
        &interfaces_section
    };
    juconf_node_validation_desc firewall_validation = {
        JUCONF_ABI_VERSION,
        true,
        NULL,
        0,
        NULL,
        0,
        &firewall_section
    };
    juconf_node_desc interface_host = host_desc;
    juconf_node_desc firewall_name = host_desc;
    juconf_node_desc interfaces = server_desc;
    juconf_node_desc firewall = server_desc;
    juconf_node_desc root_children[2];
    juconf_node_desc root = nested_root_desc;
    juconf_schema_desc schema = nested_schema;
    juconf_schema_desc reversed_schema = nested_schema;
    juconf_tree *tree;
    juconf_result *result;

    interface_host.name = "host";
    interface_host.validation = &interface_validation;
    firewall_name.name = "name";
    firewall_name.validation = &firewall_validation;
    interfaces.name = "interfaces";
    interfaces.children = &interface_host;
    interfaces.child_count = 1;
    interfaces.validation = NULL;
    firewall.name = "firewall";
    firewall.children = &firewall_name;
    firewall.child_count = 1;
    firewall.validation = NULL;
    root_children[0] = interfaces;
    root_children[1] = firewall;
    root.children = root_children;
    root.child_count = 2;
    root.validation = NULL;
    schema.root = &root;
    schema.validation_sections = forward_sections;
    schema.validation_section_count = 2;
    reversed_schema.root = &root;
    reversed_schema.validation_sections = reversed_sections;
    reversed_schema.validation_section_count = 2;
    tree = make_tree(
        &schema,
        "{\"interfaces\":{\"host\":\"ge-0/0/0\"},\"firewall\":{}}");

    result = juconf_tree_validate_section(tree, "firewall");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_MISSING_REQUIRED);
    CHECK(juconf_result_path(result) != NULL);
    if (juconf_result_path(result) != NULL) {
        CHECK(strcmp(juconf_result_path(result), "/firewall/name") == 0);
    }
    CHECK(interface_calls == 0);
    juconf_result_destroy(result);

    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) ==
          JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_message(result) != NULL);
    if (juconf_result_message(result) != NULL) {
        CHECK(strcmp(
                  juconf_result_message(result),
                  "interfaces rejected") == 0);
    }
    CHECK(juconf_result_path(result) != NULL);
    if (juconf_result_path(result) != NULL) {
        CHECK(strcmp(juconf_result_path(result), "/interfaces/host") == 0);
    }
    CHECK(interface_calls == 1);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    interface_calls = 0;
    tree = make_tree(
        &reversed_schema,
        "{\"interfaces\":{\"host\":\"ge-0/0/0\"},\"firewall\":{}}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_MISSING_REQUIRED);
    CHECK(juconf_result_path(result) != NULL);
    if (juconf_result_path(result) != NULL) {
        CHECK(strcmp(juconf_result_path(result), "/firewall/name") == 0);
    }
    CHECK(interface_calls == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
}

static void
test_section_declarations_and_selection_are_checked(void)
{
    static const char invalid_utf8_name[] = {(char)0xff, '\0'};
    juconf_validation_section_desc section =
        JUCONF_VALIDATION_SECTION("interfaces");
    juconf_validation_section_desc duplicate_sections[2];
    juconf_node_validation_desc validation = required_validation;
    juconf_node_desc host = host_desc;
    juconf_node_desc root = nested_root_desc;
    juconf_schema_desc schema = nested_schema;
    juconf_tree *tree;
    juconf_result *result = NULL;

    host.validation = &validation;
    root.children = &host;
    root.child_count = 1;
    root.validation = NULL;
    schema.root = &root;

    validation.section = &section;
    tree = make_tree(&schema, "{\"host\":\"api.local\"}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_SCHEMA);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    validation.section = NULL;
    schema.validation_sections = &section;
    schema.validation_section_count = 0;
    tree = make_tree(&schema, "{\"host\":\"api.local\"}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_SCHEMA);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    schema.validation_sections = NULL;
    schema.validation_section_count = 1;
    tree = make_tree(&schema, "{\"host\":\"api.local\"}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_SCHEMA);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    schema.validation_sections = &section;
    schema.validation_section_count = 1;
    section.abi_version = JUCONF_ABI_VERSION + 1;
    tree = make_tree(&schema, "{\"host\":\"api.local\"}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_SCHEMA);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    section = (juconf_validation_section_desc)
        JUCONF_VALIDATION_SECTION(NULL);
    tree = make_tree(&schema, "{\"host\":\"api.local\"}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_SCHEMA);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    section = (juconf_validation_section_desc)
        JUCONF_VALIDATION_SECTION("");
    tree = make_tree(&schema, "{\"host\":\"api.local\"}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_SCHEMA);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    section = (juconf_validation_section_desc)
        JUCONF_VALIDATION_SECTION("interfaces/edge");
    tree = make_tree(&schema, "{\"host\":\"api.local\"}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_SCHEMA);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    section = (juconf_validation_section_desc)
        JUCONF_VALIDATION_SECTION(invalid_utf8_name);
    tree = make_tree(&schema, "{\"host\":\"api.local\"}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_SCHEMA);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    section = (juconf_validation_section_desc)
        JUCONF_VALIDATION_SECTION("interfaces");
    duplicate_sections[0] = section;
    duplicate_sections[1] = section;
    schema.validation_sections = duplicate_sections;
    schema.validation_section_count = 2;
    tree = make_tree(&schema, "{\"host\":\"api.local\"}");
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_SCHEMA);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    schema.validation_sections = &section;
    schema.validation_section_count = 1;
    validation.section = &section;
    tree = make_tree(&schema, "{\"host\":\"api.local\"}");
    result = juconf_tree_validate_section(tree, "interfaces");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);

    result = juconf_tree_validate_section(tree, "firewall");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_ARGUMENT);
    juconf_result_destroy(result);

    result = juconf_tree_validate_section(tree, "");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_ARGUMENT);
    juconf_result_destroy(result);

    result = juconf_tree_validate_section(tree, NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_ARGUMENT);
    juconf_result_destroy(result);

    result = juconf_tree_validate_completeness_section(tree, "firewall");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_ARGUMENT);
    juconf_result_destroy(result);

    result = juconf_tree_validate_section(NULL, "interfaces");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_ARGUMENT);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    section.abi_version = JUCONF_ABI_VERSION + 1;
    tree = juconf_tree_validate_json(&schema, "{", 1, &result);
    CHECK(tree == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_SCHEMA);
    juconf_result_destroy(result);
}

static void
test_section_constraints_and_json_whole_validation(void)
{
    static const char *const allowed_states[] = {"up", "down"};
    static const juconf_validation_section_desc interfaces_section =
        JUCONF_VALIDATION_SECTION("interfaces");
    static const juconf_validation_section_desc firewall_section =
        JUCONF_VALIDATION_SECTION("firewall");
    const char document[] =
        "{\"interfaces\":{\"state\":\"broken\"},\"firewall\":{}}";
    juconf_constraint_desc state_constraint =
        make_enum_constraint(allowed_states, 2);
    juconf_node_validation_desc state_validation = {
        JUCONF_ABI_VERSION,
        true,
        &state_constraint,
        1,
        NULL,
        0,
        &interfaces_section
    };
    juconf_node_validation_desc firewall_validation = {
        JUCONF_ABI_VERSION,
        true,
        NULL,
        0,
        NULL,
        0,
        &firewall_section
    };
    juconf_node_desc interface_state = host_desc;
    juconf_node_desc firewall_name = host_desc;
    juconf_node_desc interfaces = server_desc;
    juconf_node_desc firewall = server_desc;
    juconf_node_desc root_children[2];
    juconf_node_desc root = nested_root_desc;
    juconf_validation_section_desc sections[2];
    juconf_schema_desc schema = nested_schema;
    juconf_tree *tree;
    juconf_result *result = NULL;

    interface_state.name = "state";
    interface_state.leaf_type = JUCONF_LEAF_ENUM;
    interface_state.validation = &state_validation;
    firewall_name.name = "name";
    firewall_name.validation = &firewall_validation;
    interfaces.name = "interfaces";
    interfaces.children = &interface_state;
    interfaces.child_count = 1;
    interfaces.validation = NULL;
    firewall.name = "firewall";
    firewall.children = &firewall_name;
    firewall.child_count = 1;
    firewall.validation = NULL;
    root_children[0] = interfaces;
    root_children[1] = firewall;
    root.children = root_children;
    root.child_count = 2;
    root.validation = NULL;
    sections[0] = interfaces_section;
    sections[1] = firewall_section;
    schema.root = &root;
    schema.validation_sections = sections;
    schema.validation_section_count = 2;

    tree = make_tree(&schema, document);
    result = juconf_tree_validate_completeness_section(
        tree, "interfaces");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);

    result = juconf_tree_validate_section(tree, "interfaces");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) ==
          JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_path(result) != NULL);
    if (juconf_result_path(result) != NULL) {
        CHECK(strcmp(
                  juconf_result_path(result),
                  "/interfaces/state") == 0);
    }
    juconf_result_destroy(result);

    result = juconf_tree_validate_section(tree, "firewall");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_MISSING_REQUIRED);
    CHECK(juconf_result_path(result) != NULL);
    if (juconf_result_path(result) != NULL) {
        CHECK(strcmp(juconf_result_path(result), "/firewall/name") == 0);
    }
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    tree = juconf_tree_validate_json(
        &schema, document, sizeof(document) - 1, &result);
    CHECK(tree == NULL);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) ==
              JUCONF_STATUS_VALIDATION_FAILED);
        CHECK(juconf_result_path(result) != NULL);
        if (juconf_result_path(result) != NULL) {
            CHECK(strcmp(
                      juconf_result_path(result),
                      "/interfaces/state") == 0);
        }
    }
    juconf_result_destroy(result);
}

int
main(void)
{
    test_missing_required_leaf_is_reported();
    test_completeness_visits_nested_nodes_and_skips_missing_optional_nodes();
    test_builtin_constraints_cover_all_initial_rule_kinds();
    test_callbacks_receive_context_tree_and_path_for_every_node_kind();
    test_completeness_before_semantics_and_semantic_order();
    test_callback_path_override_and_first_failure_are_returned();
    test_deterministic_traversal_and_json_key_order_independence();
    test_validation_declarations_are_checked_before_instances();
    test_required_containers_and_absent_optional_rules();
    test_builtin_constraints_use_declared_order();
    test_callback_failure_defaults_message_and_current_path();
    test_json_validation_returns_owned_tree_on_success();
    test_json_validation_retains_decoding_failures();
    test_json_validation_returns_no_tree_for_validation_failures();
    test_json_validation_checks_declarations_before_decoding();
    test_named_section_validation_is_isolated_from_other_sections();
    test_section_callback_can_read_another_section_without_running_its_rules();
    test_whole_validation_uses_section_order_and_first_failure();
    test_section_declarations_and_selection_are_checked();
    test_section_constraints_and_json_whole_validation();
    if (failures != 0) {
        fprintf(stderr, "%d test check(s) failed\n", failures);
        return 1;
    }
    return 0;
}
