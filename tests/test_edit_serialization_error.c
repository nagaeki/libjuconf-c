#include <json-c/json.h>

static int fail_int64_allocation;

static json_object *
test_json_object_new_int64(int64_t value)
{
    if (fail_int64_allocation) {
        return NULL;
    }
    return json_object_new_int64(value);
}

/*
 * The implementation includes json-c again, but its include guard is already
 * set. Redirecting this constructor lets the test force the allocation failure
 * that the serializer must report as an internal error.
 */
#define json_object_new_int64 test_json_object_new_int64
#define JUCONF_IMPLEMENTATION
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

static const juconf_node_desc value_desc = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_node_desc),
    "value",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_INT64
};

static const juconf_node_desc root_children[] = {
    value_desc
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

static const juconf_schema_desc schema = {
    JUCONF_ABI_VERSION,
    sizeof(juconf_schema_desc),
    "test.edit_serialization_error",
    1,
    &root_desc
};

int
main(void)
{
    static const char document[] = "{\"value\":1}";
    juconf_result *result = NULL;
    juconf_tree *tree = juconf_tree_from_json(
        &schema, document, strlen(document), &result);
    char *json;
    size_t length = 0;

    CHECK(tree != NULL);
    CHECK(result == NULL);

    fail_int64_allocation = 1;
    json = juconf_tree_to_json(tree, &length, &result);
    CHECK(json == NULL);
    CHECK(length == 0);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) ==
          JUCONF_STATUS_INTERNAL_ERROR);
    juconf_result_destroy(result);

    fail_int64_allocation = 0;
    result = NULL;
    json = juconf_tree_to_json(tree, &length, &result);
    CHECK(json != NULL);
    CHECK(result == NULL);
    CHECK(length == strlen(document));
    if (json != NULL) {
        CHECK(strcmp(json, document) == 0);
    }

    juconf_tree_json_destroy(json);
    juconf_tree_destroy(tree);
    if (failures != 0) {
        fprintf(stderr, "%d test check(s) failed\n", failures);
        return 1;
    }
    return 0;
}
