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

static int base_mode_callback_calls;
static char recorded_validator_order[16];
static size_t recorded_validator_count;

static void
record_validator(char marker)
{
    if (recorded_validator_count < sizeof(recorded_validator_order)) {
        recorded_validator_order[recorded_validator_count++] = marker;
    }
}

static bool
mode_value_is(
    const juconf_tree *tree,
    const juconf_path *path,
    const char *expected)
{
    const juconf_value *value = juconf_tree_get(tree, path, NULL);
    const char *text;
    size_t length = 0;
    size_t expected_length = strlen(expected);

    if (value == NULL) {
        return false;
    }
    text = juconf_value_as_string(value, &length);
    return text != NULL && length == expected_length &&
           memcmp(text, expected, length) == 0;
}

static juconf_result *
base_mode_validator(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    int *calls = (int *)context;

    record_validator('B');
    CHECK(calls != NULL);
    if (calls != NULL) {
        ++*calls;
    }
    if (mode_value_is(tree, path, "callback-bad")) {
        return juconf_validation_failure(
            "base mode rule rejected the value", path);
    }
    return NULL;
}

static juconf_result *
extension_mode_validator(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    (void)context;
    record_validator('E');
    if (mode_value_is(tree, path, "extension-bad")) {
        return juconf_validation_failure(
            "extension mode rule rejected the value", path);
    }
    return NULL;
}

static const juconf_validator_desc base_mode_validators[] = {
    {
        JUCONF_ABI_VERSION,
        base_mode_validator,
        &base_mode_callback_calls
    }
};

static const char *const base_allowed_modes[] = {
    "ok",
    "callback-bad",
    "extension-bad"
};

static const juconf_constraint_desc base_mode_constraints[] = {
    {
        JUCONF_ABI_VERSION,
        JUCONF_CONSTRAINT_ENUM_VALUES,
        {
            .enum_values = {
                .values = base_allowed_modes,
                .count = sizeof(base_allowed_modes) /
                         sizeof(base_allowed_modes[0])
            }
        }
    }
};

static const juconf_node_validation_desc base_mode_validation = {
    JUCONF_ABI_VERSION,
    true,
    base_mode_constraints,
    sizeof(base_mode_constraints) / sizeof(base_mode_constraints[0]),
    base_mode_validators,
    sizeof(base_mode_validators) / sizeof(base_mode_validators[0]),
    NULL
};

static const juconf_node_desc mode_desc = {
    JUCONF_ABI_VERSION,
    "mode",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_ENUM,
    &base_mode_validation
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
    NULL
};

static const juconf_node_desc backend_desc = {
    JUCONF_ABI_VERSION,
    "backend",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    NULL
};

static const juconf_node_desc account_name_desc = {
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

static const juconf_node_desc account_children[] = {account_name_desc};

static const juconf_node_desc account_desc = {
    JUCONF_ABI_VERSION,
    "account",
    JUCONF_NODE_OBJECT,
    account_children,
    sizeof(account_children) / sizeof(account_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc base_system_children[] = {
    mode_desc,
    host_desc
};

static const juconf_node_desc base_system_desc = {
    JUCONF_ABI_VERSION,
    "system",
    JUCONF_NODE_OBJECT,
    base_system_children,
    sizeof(base_system_children) / sizeof(base_system_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc base_root_children[] = {
    account_desc,
    base_system_desc
};

static const juconf_node_desc base_root_desc = {
    JUCONF_ABI_VERSION,
    "root",
    JUCONF_NODE_OBJECT,
    base_root_children,
    sizeof(base_root_children) / sizeof(base_root_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_schema_desc base_schema = {
    JUCONF_ABI_VERSION,
    "test.application.base",
    7,
    &base_root_desc,
    NULL,
    0
};

static const juconf_node_desc extension_children[] = {backend_desc};

static const juconf_node_desc derived_system_children[] = {
    JUCONF_CHILDREN_FRAGMENT(
        base_system_desc.children, base_system_desc.child_count),
    JUCONF_CHILDREN_FRAGMENT(
        extension_children,
        sizeof(extension_children) / sizeof(extension_children[0]))
};

static const juconf_node_desc derived_system_desc = {
    JUCONF_ABI_VERSION,
    "system",
    JUCONF_NODE_OBJECT,
    derived_system_children,
    sizeof(derived_system_children) / sizeof(derived_system_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc derived_root_children[] = {
    account_desc,
    derived_system_desc
};

static const juconf_node_desc derived_root_desc = {
    JUCONF_ABI_VERSION,
    "root",
    JUCONF_NODE_OBJECT,
    derived_root_children,
    sizeof(derived_root_children) / sizeof(derived_root_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_schema_desc derived_schema = {
    JUCONF_ABI_VERSION,
    "test.application.derived",
    8,
    &derived_root_desc,
    NULL,
    0
};

static const juconf_validator_fragment_desc base_mode_validator_fragment =
    JUCONF_VALIDATORS_FRAGMENT(
        base_mode_validators,
        sizeof(base_mode_validators) / sizeof(base_mode_validators[0]));

static const juconf_validator_desc appended_mode_validators[] = {
    JUCONF_VALIDATORS_INCLUDE(base_mode_validator_fragment),
    {
        JUCONF_ABI_VERSION,
        extension_mode_validator,
        NULL
    }
};

static const char *const composed_allowed_modes[] = {
    "ok",
    "callback-bad",
    "extension-bad"
};

static const juconf_constraint_desc composed_mode_constraints[] = {
    {
        JUCONF_ABI_VERSION,
        JUCONF_CONSTRAINT_ENUM_VALUES,
        {
            .enum_values = {
                .values = composed_allowed_modes,
                .count = sizeof(composed_allowed_modes) /
                         sizeof(composed_allowed_modes[0])
            }
        }
    },
    {
        JUCONF_ABI_VERSION,
        JUCONF_CONSTRAINT_STRING_MAX_LENGTH,
        {.length = 32}
    }
};

static const juconf_node_validation_desc composed_mode_validation = {
    JUCONF_ABI_VERSION,
    false,
    composed_mode_constraints,
    sizeof(composed_mode_constraints) /
        sizeof(composed_mode_constraints[0]),
    appended_mode_validators,
    sizeof(appended_mode_validators) /
        sizeof(appended_mode_validators[0]),
    NULL
};

static const juconf_node_desc composed_mode_desc = {
    JUCONF_ABI_VERSION,
    "mode",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_ENUM,
    &composed_mode_validation
};

static const juconf_node_desc composed_system_children[] = {
    composed_mode_desc,
    host_desc
};

static const juconf_node_desc composed_system_desc = {
    JUCONF_ABI_VERSION,
    "system",
    JUCONF_NODE_OBJECT,
    composed_system_children,
    sizeof(composed_system_children) /
        sizeof(composed_system_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc composed_root_children[] = {
    account_desc,
    composed_system_desc
};

static const juconf_node_desc composed_root_desc = {
    JUCONF_ABI_VERSION,
    "root",
    JUCONF_NODE_OBJECT,
    composed_root_children,
    sizeof(composed_root_children) /
        sizeof(composed_root_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_schema_desc composed_validator_schema = {
    JUCONF_ABI_VERSION,
    "test.application.composed-validators",
    7,
    &composed_root_desc,
    NULL,
    0
};

static const juconf_validator_desc replacement_mode_validators[] = {
    {
        JUCONF_ABI_VERSION,
        extension_mode_validator,
        NULL
    }
};

static const juconf_node_validation_desc replacement_mode_validation = {
    JUCONF_ABI_VERSION,
    true,
    NULL,
    0,
    replacement_mode_validators,
    sizeof(replacement_mode_validators) /
        sizeof(replacement_mode_validators[0]),
    NULL
};

static const juconf_node_desc replacement_mode_desc = {
    JUCONF_ABI_VERSION,
    "mode",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_ENUM,
    &replacement_mode_validation
};

static const juconf_node_desc replacement_system_children[] = {
    replacement_mode_desc,
    host_desc
};

static const juconf_node_desc replacement_system_desc = {
    JUCONF_ABI_VERSION,
    "system",
    JUCONF_NODE_OBJECT,
    replacement_system_children,
    sizeof(replacement_system_children) /
        sizeof(replacement_system_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_node_desc replacement_root_children[] = {
    account_desc,
    replacement_system_desc
};

static const juconf_node_desc replacement_root_desc = {
    JUCONF_ABI_VERSION,
    "root",
    JUCONF_NODE_OBJECT,
    replacement_root_children,
    sizeof(replacement_root_children) /
        sizeof(replacement_root_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_schema_desc replacement_validator_schema = {
    JUCONF_ABI_VERSION,
    "test.application.replaced-validators",
    7,
    &replacement_root_desc,
    NULL,
    0
};

static const juconf_node_desc duplicate_children[] = {
    host_desc,
    JUCONF_CHILDREN_FRAGMENT(
        base_system_desc.children, base_system_desc.child_count)
};

static const juconf_node_desc duplicate_root_desc = {
    JUCONF_ABI_VERSION,
    "root",
    JUCONF_NODE_OBJECT,
    duplicate_children,
    sizeof(duplicate_children) / sizeof(duplicate_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_schema_desc duplicate_fragment_schema = {
    JUCONF_ABI_VERSION,
    "test.application.duplicate-fragment",
    1,
    &duplicate_root_desc,
    NULL,
    0
};

static const juconf_node_desc root_fragment_desc =
    JUCONF_CHILDREN_FRAGMENT(
        base_system_desc.children, base_system_desc.child_count);

static const juconf_schema_desc root_fragment_schema = {
    JUCONF_ABI_VERSION,
    "test.application.root-fragment",
    1,
    &root_fragment_desc,
    NULL,
    0
};

static const juconf_node_desc cyclic_children[1];

static const juconf_node_desc cyclic_children[1] = {
    JUCONF_CHILDREN_FRAGMENT(cyclic_children, 1)
};

static const juconf_node_desc cyclic_fragment_root_desc = {
    JUCONF_ABI_VERSION,
    "root",
    JUCONF_NODE_OBJECT,
    cyclic_children,
    1,
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_schema_desc cyclic_fragment_schema = {
    JUCONF_ABI_VERSION,
    "test.application.cyclic-fragment",
    1,
    &cyclic_fragment_root_desc,
    NULL,
    0
};

static const juconf_validator_desc cyclic_validators[1];

static const juconf_validator_fragment_desc cyclic_validator_fragment =
    JUCONF_VALIDATORS_FRAGMENT(cyclic_validators, 1);

static const juconf_validator_desc cyclic_validators[1] = {
    JUCONF_VALIDATORS_INCLUDE(cyclic_validator_fragment)
};

static const juconf_node_validation_desc cyclic_validator_validation = {
    JUCONF_ABI_VERSION,
    false,
    NULL,
    0,
    cyclic_validators,
    1,
    NULL
};

static const juconf_node_desc cyclic_validator_mode_desc = {
    JUCONF_ABI_VERSION,
    "mode",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_STRING,
    &cyclic_validator_validation
};

static const juconf_node_desc cyclic_validator_root_desc = {
    JUCONF_ABI_VERSION,
    "root",
    JUCONF_NODE_OBJECT,
    &cyclic_validator_mode_desc,
    1,
    NULL,
    NULL,
    NULL,
    0,
    NULL
};

static const juconf_schema_desc cyclic_validator_schema = {
    JUCONF_ABI_VERSION,
    "test.application.cyclic-validator",
    1,
    &cyclic_validator_root_desc,
    NULL,
    0
};

static void
expect_schema_valid(const juconf_schema_desc *schema)
{
    juconf_result *result = juconf_schema_validate(schema);

    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);
}

static void
test_derived_model_adds_system_extension_without_changing_base(void)
{
    static const char derived_document[] =
        "{\"account\":{\"name\":\"primary\"},"
        "\"system\":{\"mode\":\"ok\",\"host\":\"api.local\","
        "\"backend\":\"nftables\"}}";
    static const char invalid_document[] =
        "{\"account\":{\"name\":\"primary\"},"
        "\"system\":{\"mode\":\"callback-bad\",\"host\":\"api.local\","
        "\"backend\":\"nftables\"}}";
    const juconf_node_desc *original_children = base_system_desc.children;
    const juconf_node_desc *derived_children = derived_system_desc.children;
    juconf_result *result = NULL;
    juconf_tree *tree;
    juconf_path *path;
    const juconf_value *value;
    size_t length = 0;

    expect_schema_valid(&base_schema);
    expect_schema_valid(&derived_schema);

    tree = juconf_tree_from_json(
        &base_schema,
        derived_document,
        strlen(derived_document),
        &result);
    CHECK(tree == NULL);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) == JUCONF_STATUS_UNKNOWN_FIELD);
        CHECK(juconf_result_path(result) != NULL &&
              strcmp(juconf_result_path(result), "/system/backend") == 0);
    }
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
    result = NULL;

    tree = juconf_tree_validate_json(
        &derived_schema,
        derived_document,
        strlen(derived_document),
        &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    CHECK(juconf_tree_schema(tree) == &derived_schema);
    if (tree != NULL) {
        CHECK(juconf_tree_schema(tree)->configuration_schema_version == 8);
        CHECK(juconf_tree_schema(tree) != &base_schema);
    }

    path = juconf_path_create("/account/name", strlen("/account/name"), NULL);
    value = juconf_tree_get(tree, path, NULL);
    CHECK(value != NULL);
    if (value != NULL) {
        CHECK(juconf_value_as_string(value, &length) != NULL);
        CHECK(length == strlen("primary"));
    }
    juconf_path_destroy(path);
    path = juconf_path_create(
        "/system/backend", strlen("/system/backend"), NULL);
    value = juconf_tree_get(tree, path, NULL);
    CHECK(value != NULL);
    if (value != NULL) {
        CHECK(juconf_value_as_string(value, &length) != NULL);
        CHECK(length == strlen("nftables"));
    }
    juconf_path_destroy(path);
    path = juconf_path_create("/system", strlen("/system"), NULL);
    CHECK(juconf_tree_child_count(tree, path, NULL) == 3);
    CHECK(strcmp(juconf_tree_child_name_at(tree, path, 0), "mode") == 0);
    CHECK(strcmp(juconf_tree_child_name_at(tree, path, 1), "host") == 0);
    CHECK(strcmp(juconf_tree_child_name_at(tree, path, 2), "backend") == 0);
    juconf_path_destroy(path);
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
    result = NULL;

    base_mode_callback_calls = 0;
    tree = juconf_tree_from_json(
        &derived_schema,
        invalid_document,
        strlen(invalid_document),
        &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) ==
              JUCONF_STATUS_VALIDATION_FAILED);
        CHECK(juconf_result_path(result) != NULL &&
              strcmp(juconf_result_path(result), "/system/mode") == 0);
        CHECK(juconf_result_message(result) != NULL &&
              strcmp(
                  juconf_result_message(result),
                  "base mode rule rejected the value") == 0);
    }
    CHECK(base_mode_callback_calls == 1);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
    result = NULL;

    base_mode_callback_calls = 0;
    tree = juconf_tree_from_json(
        &base_schema,
        "{\"system\":{\"mode\":\"ok\",\"host\":\"api.local\"}}",
        strlen("{\"system\":{\"mode\":\"ok\",\"host\":\"api.local\"}}"),
        &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    CHECK(base_mode_callback_calls == 1);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
    result = NULL;

    CHECK(base_schema.root == &base_root_desc);
    CHECK(base_schema.configuration_schema_version == 7);
    CHECK(base_system_desc.children == original_children);
    CHECK(derived_system_desc.children == derived_children);
    CHECK(original_children == base_system_children);
    CHECK(derived_children != original_children);
}

static void
expect_validator_failure(
    const juconf_schema_desc *schema,
    const char *mode,
    const char *expected_message)
{
    static const char prefix[] = "{\"system\":{\"mode\":\"";
    static const char suffix[] = "\",\"host\":\"api.local\"}}";
    char document[160];
    int written;
    juconf_result *result = NULL;
    juconf_tree *tree;

    written = snprintf(
        document,
        sizeof(document),
        "%s%s%s",
        prefix,
        mode,
        suffix);
    CHECK(written > 0 && (size_t)written < sizeof(document));
    tree = juconf_tree_from_json(
        schema, document, (size_t)written, &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) ==
              JUCONF_STATUS_VALIDATION_FAILED);
        CHECK(juconf_result_path(result) != NULL &&
              strcmp(juconf_result_path(result), "/system/mode") == 0);
        CHECK(juconf_result_message(result) != NULL &&
              strcmp(juconf_result_message(result), expected_message) == 0);
    }
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
}

static void
test_validator_fragments_preserve_order_and_replace_explicitly(void)
{
    static const char valid_document[] =
        "{\"system\":{\"mode\":\"ok\",\"host\":\"api.local\"}}";
    static const char incomplete_document[] =
        "{\"system\":{\"host\":\"api.local\"}}";
    juconf_result *result = NULL;
    juconf_tree *tree;

    expect_schema_valid(&composed_validator_schema);
    expect_schema_valid(&replacement_validator_schema);

    recorded_validator_count = 0;
    base_mode_callback_calls = 0;
    tree = juconf_tree_validate_json(
        &composed_validator_schema,
        valid_document,
        strlen(valid_document),
        &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    CHECK(base_mode_callback_calls == 1);
    CHECK(recorded_validator_count == 2);
    CHECK(memcmp(recorded_validator_order, "BE", 2) == 0);
    CHECK(juconf_tree_schema(tree) == &composed_validator_schema);
    CHECK(juconf_tree_schema(tree)->configuration_schema_version == 7);
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
    result = NULL;

    recorded_validator_count = 0;
    base_mode_callback_calls = 0;
    expect_validator_failure(
        &composed_validator_schema,
        "callback-bad",
        "base mode rule rejected the value");
    CHECK(base_mode_callback_calls == 1);
    CHECK(recorded_validator_count == 1);
    CHECK(memcmp(recorded_validator_order, "B", 1) == 0);

    recorded_validator_count = 0;
    base_mode_callback_calls = 0;
    expect_validator_failure(
        &composed_validator_schema,
        "blocked",
        "value is not one of the allowed enum values");
    CHECK(base_mode_callback_calls == 0);
    CHECK(recorded_validator_count == 0);

    recorded_validator_count = 0;
    base_mode_callback_calls = 0;
    expect_validator_failure(
        &composed_validator_schema,
        "extension-bad",
        "extension mode rule rejected the value");
    CHECK(base_mode_callback_calls == 1);
    CHECK(recorded_validator_count == 2);
    CHECK(memcmp(recorded_validator_order, "BE", 2) == 0);

    recorded_validator_count = 0;
    tree = juconf_tree_from_json(
        &composed_validator_schema,
        incomplete_document,
        strlen(incomplete_document),
        &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
    result = NULL;

    tree = juconf_tree_from_json(
        &base_schema,
        incomplete_document,
        strlen(incomplete_document),
        &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) ==
              JUCONF_STATUS_MISSING_REQUIRED);
        CHECK(juconf_result_path(result) != NULL &&
              strcmp(juconf_result_path(result), "/system/mode") == 0);
    }
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
    result = NULL;

    recorded_validator_count = 0;
    base_mode_callback_calls = 0;
    tree = juconf_tree_from_json(
        &replacement_validator_schema,
        "{\"system\":{\"mode\":\"blocked\",\"host\":\"api.local\"}}",
        strlen("{\"system\":{\"mode\":\"blocked\",\"host\":\"api.local\"}}"),
        &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    CHECK(base_mode_callback_calls == 0);
    CHECK(recorded_validator_count == 1);
    CHECK(memcmp(recorded_validator_order, "E", 1) == 0);
    CHECK(juconf_tree_schema(tree) == &replacement_validator_schema);
    CHECK(juconf_tree_schema(tree)->configuration_schema_version == 7);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);

    CHECK(sizeof(base_mode_validators) / sizeof(base_mode_validators[0]) ==
          1);
    CHECK(strcmp(base_schema.identifier, derived_schema.identifier) != 0);
    CHECK(strcmp(
              composed_validator_schema.identifier,
              replacement_validator_schema.identifier) != 0);
    CHECK(composed_validator_schema.configuration_schema_version ==
          base_schema.configuration_schema_version);
    CHECK(replacement_validator_schema.configuration_schema_version ==
          base_schema.configuration_schema_version);
}

static void
test_invalid_fragments_are_rejected_before_use(void)
{
    juconf_result *result = juconf_schema_validate(
        &duplicate_fragment_schema);
    juconf_tree *tree;

    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_SCHEMA);
    juconf_result_destroy(result);

    result = juconf_schema_validate(&root_fragment_schema);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_SCHEMA);
    juconf_result_destroy(result);

    result = juconf_schema_validate(&cyclic_fragment_schema);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_SCHEMA);
    juconf_result_destroy(result);

    tree = juconf_tree_validate_json(
        &cyclic_validator_schema,
        "{\"mode\":\"ok\"}",
        strlen("{\"mode\":\"ok\"}"),
        &result);
    CHECK(tree == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_SCHEMA);
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
}

static void
test_schema_leaf_type_lookup_expands_fragments(void)
{
    static const char *const base_path[] = {"system", "host"};
    static const char *const extension_path[] = {"system", "backend"};
    static const char *const missing_path[] = {"system", "missing"};
    juconf_result *result = NULL;

    CHECK(juconf_schema_leaf_type_at(
              &derived_schema,
              base_path,
              sizeof(base_path) / sizeof(base_path[0]),
              &result) == JUCONF_LEAF_STRING);
    CHECK(result == NULL);
    CHECK(juconf_schema_leaf_type_at(
              &derived_schema,
              extension_path,
              sizeof(extension_path) / sizeof(extension_path[0]),
              &result) == JUCONF_LEAF_STRING);
    CHECK(result == NULL);
    CHECK(juconf_schema_leaf_type_at(
              &derived_schema,
              missing_path,
              sizeof(missing_path) / sizeof(missing_path[0]),
              &result) == 0);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_PATH);
    }
    juconf_result_destroy(result);
}

int
main(void)
{
    test_derived_model_adds_system_extension_without_changing_base();
    test_validator_fragments_preserve_order_and_replace_explicitly();
    test_schema_leaf_type_lookup_expands_fragments();
    test_invalid_fragments_are_rejected_before_use();
    if (failures != 0) {
        fprintf(stderr, "%d test check(s) failed\n", failures);
        return 1;
    }
    return 0;
}
