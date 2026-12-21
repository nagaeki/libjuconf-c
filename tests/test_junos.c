#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#if defined(JUCONF_JUNOS_IMPLEMENTATION)
static size_t failure_malloc_size;

static void *
test_malloc(size_t size)
{
    if (failure_malloc_size != 0 && size == failure_malloc_size) {
        failure_malloc_size = 0;
        return NULL;
    }
    return malloc(size);
}

#define malloc test_malloc
#endif

#include <juconf/junos.h>

#if defined(JUCONF_JUNOS_IMPLEMENTATION)
#undef malloc
#endif

static int failures;

#define CHECK(condition)                                                   \
    do {                                                                   \
        if (!(condition)) {                                                \
            fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__,        \
                    __LINE__, #condition);                                 \
            ++failures;                                                    \
        }                                                                  \
    } while (0)

static const char valid_document[] =
    "{"
    "\"system\":{\"host-name\":\"edge-1\"},"
    "\"interfaces\":{\"interface\":["
    "{\"name\":\"ge-0/0/0\",\"unit\":["
    "{\"name\":\"0\",\"family\":{\"inet\":{\"filter\":{"
    "\"input\":\"edge-in\",\"output\":\"edge-out\"}}}}]}]},"
    "\"firewall\":{\"family\":{\"inet\":{\"filter\":["
    "{\"name\":\"edge-in\",\"term\":["
    "{\"name\":\"allow-web\",\"from\":{"
    "\"source-address\":\"192.0.2.0/24\","
    "\"destination-address\":\"203.0.113.10/32\","
    "\"protocol\":\"tcp\","
    "\"source-port\":\"1024-65535\","
    "\"destination-port\":\"443\"},"
    "\"then\":{\"accept\":true}},"
    "{\"name\":\"deny-quiet\",\"from\":{"
    "\"source-address\":\"198.51.100.10\","
    "\"protocol\":\"sctp\"},"
    "\"then\":{\"discard\":true}},"
    "{\"name\":\"deny-loud\",\"then\":{\"reject\":true}}]},"
    "{\"name\":\"edge-out\",\"term\":["
    "{\"name\":\"allow-all\",\"then\":{\"accept\":true}}]}]}}}}";

static void
expect_validation_failure_both(
    const char *document,
    juconf_status expected_status,
    const char *expected_path)
{
    juconf_result *result = NULL;
    juconf_tree *tree = juconf_tree_from_json(
        &juconf_junos_schema,
        document,
        strlen(document),
        &result);
    juconf_tree *failed_tree;

    CHECK(tree != NULL);
    CHECK(result == NULL);
    juconf_result_destroy(result);
    result = NULL;
    if (tree != NULL) {
        result = juconf_tree_validate(tree);
        CHECK(result != NULL);
        if (result != NULL) {
            CHECK(juconf_result_status(result) == expected_status);
            CHECK(juconf_result_path(result) != NULL &&
                  strcmp(juconf_result_path(result), expected_path) == 0);
        }
        juconf_result_destroy(result);
        result = NULL;
    }
    juconf_tree_destroy(tree);

    failed_tree = juconf_tree_validate_json(
        &juconf_junos_schema,
        document,
        strlen(document),
        &result);
    CHECK(failed_tree == NULL);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) == expected_status);
        CHECK(juconf_result_path(result) != NULL &&
              strcmp(juconf_result_path(result), expected_path) == 0);
    }
    juconf_tree_destroy(failed_tree);
    juconf_result_destroy(result);
}

static void
expect_valid_both(const char *document)
{
    juconf_result *result = NULL;
    juconf_tree *tree = juconf_tree_from_json(
        &juconf_junos_schema,
        document,
        strlen(document),
        &result);

    CHECK(tree != NULL);
    CHECK(result == NULL);
    juconf_result_destroy(result);
    result = NULL;
    if (tree != NULL) {
        result = juconf_tree_validate(tree);
        CHECK(result != NULL);
        CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
        juconf_result_destroy(result);
        result = NULL;
    }
    juconf_tree_destroy(tree);

    tree = juconf_tree_validate_json(
        &juconf_junos_schema,
        document,
        strlen(document),
        &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
}

static void
test_original_junos_schema_accepts_valid_configuration(void)
{
    juconf_result *result = juconf_schema_validate(&juconf_junos_schema);
    juconf_tree *tree;
    const juconf_value *value;
    juconf_path *path;
    const char *text;
    size_t length = 0;

    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);
    result = NULL;

    tree = juconf_tree_validate_json(
        &juconf_junos_schema,
        valid_document,
        sizeof(valid_document) - 1,
        &result);
    if (tree == NULL && result != NULL) {
        fprintf(
            stderr,
            "validation failed: status=%d path=%s message=%s\n",
            (int)juconf_result_status(result),
            juconf_result_path(result) == NULL
                ? "(null)"
                : juconf_result_path(result),
            juconf_result_message(result) == NULL
                ? "(null)"
                : juconf_result_message(result));
    }
    CHECK(tree != NULL);
    CHECK(result == NULL);
    if (tree != NULL) {
        CHECK(juconf_tree_schema(tree) == &juconf_junos_schema);
        path = juconf_path_create(
            "/firewall/family/inet/filter/edge-in/term/allow-web/from/"
            "source-address",
            strlen(
                "/firewall/family/inet/filter/edge-in/term/allow-web/from/"
                "source-address"),
            NULL);
        value = juconf_tree_get(tree, path, NULL);
        CHECK(value != NULL);
        if (value != NULL) {
            text = juconf_value_as_string(value, &length);
            CHECK(text != NULL);
            CHECK(length == strlen("192.0.2.0/24"));
            CHECK(text != NULL &&
                  memcmp(text, "192.0.2.0/24", length) == 0);
        }
        juconf_path_destroy(path);

        result = juconf_tree_validate(tree);
        CHECK(result != NULL);
        CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
        juconf_result_destroy(result);
        result = NULL;
    }
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
}

static void
test_source_address_requires_ipv4_cidr_syntax(void)
{
    static const char invalid_cidr_document[] =
        "{\"firewall\":{\"family\":{\"inet\":{\"filter\":["
        "{\"name\":\"edge\",\"term\":[{\"name\":\"web\",\"from\":{"
        "\"source-address\":\"192.0.2.999/24\"},"
        "\"then\":{\"accept\":true}}]}]}}}}";

    expect_validation_failure_both(
        invalid_cidr_document,
        JUCONF_STATUS_VALIDATION_FAILED,
        "/firewall/family/inet/filter/edge/term/web/from/"
        "source-address");
}

static void
test_port_matches_require_single_ports_or_ascending_ranges(void)
{
    static const char invalid_port_document[] =
        "{\"firewall\":{\"family\":{\"inet\":{\"filter\":["
        "{\"name\":\"edge\",\"term\":[{\"name\":\"web\",\"from\":{"
        "\"protocol\":\"tcp\","
        "\"destination-port\":\"8000-7999\"},"
        "\"then\":{\"accept\":true}}]}]}}}}";

    expect_validation_failure_both(
        invalid_port_document,
        JUCONF_STATUS_VALIDATION_FAILED,
        "/firewall/family/inet/filter/edge/term/web/from/"
        "destination-port");
}

static void
test_port_matches_require_tcp_or_udp_protocol(void)
{
    static const char missing_protocol_document[] =
        "{\"firewall\":{\"family\":{\"inet\":{\"filter\":["
        "{\"name\":\"edge\",\"term\":[{\"name\":\"web\",\"from\":{"
        "\"destination-port\":\"443\"},"
        "\"then\":{\"accept\":true}}]}]}}}}";

    expect_validation_failure_both(
        missing_protocol_document,
        JUCONF_STATUS_VALIDATION_FAILED,
        "/firewall/family/inet/filter/edge/term/web/from/protocol");

    {
        static const char unrelated_protocol_document[] =
            "{\"firewall\":{\"family\":{\"inet\":{\"filter\":["
            "{\"name\":\"edge\",\"term\":[{\"name\":\"ping\",\"from\":{"
            "\"protocol\":\"icmp\","
            "\"source-port\":\"80\"},"
            "\"then\":{\"accept\":true}}]}]}}}}";

        expect_validation_failure_both(
            unrelated_protocol_document,
            JUCONF_STATUS_VALIDATION_FAILED,
            "/firewall/family/inet/filter/edge/term/ping/from/protocol");
    }
}

static void
test_protocol_uses_the_published_original_junos_values(void)
{
    static const char invalid_protocol_document[] =
        "{\"firewall\":{\"family\":{\"inet\":{\"filter\":["
        "{\"name\":\"edge\",\"term\":[{\"name\":\"web\",\"from\":{"
        "\"protocol\":\"made-up\"},"
        "\"then\":{\"accept\":true}}]}]}}}}";

    expect_validation_failure_both(
        invalid_protocol_document,
        JUCONF_STATUS_VALIDATION_FAILED,
        "/firewall/family/inet/filter/edge/term/web/from/"
        "protocol");
}

static void
test_presence_only_actions_must_be_true(void)
{
    static const char false_action_document[] =
        "{\"firewall\":{\"family\":{\"inet\":{\"filter\":["
        "{\"name\":\"edge\",\"term\":[{\"name\":\"web\","
        "\"then\":{\"accept\":false}}]}]}}}}";

    expect_validation_failure_both(
        false_action_document,
        JUCONF_STATUS_VALIDATION_FAILED,
        "/firewall/family/inet/filter/edge/term/web/then/accept");
}

static void
test_term_has_at_most_one_terminating_action(void)
{
    static const char conflicting_actions_document[] =
        "{\"firewall\":{\"family\":{\"inet\":{\"filter\":["
        "{\"name\":\"edge\",\"term\":[{\"name\":\"web\","
        "\"then\":{\"accept\":true,\"discard\":true}}]}]}}}}";

    expect_validation_failure_both(
        conflicting_actions_document,
        JUCONF_STATUS_VALIDATION_FAILED,
        "/firewall/family/inet/filter/edge/term/web/then/discard");
}

static void
test_interface_filter_attachment_must_reference_existing_filter(void)
{
    static const char dangling_reference_document[] =
        "{\"interfaces\":{\"interface\":[{\"name\":\"ge-0/0/0\","
        "\"unit\":[{\"name\":\"0\",\"family\":{\"inet\":{\"filter\":{"
        "\"input\":\"missing-filter\"}}}}]}]}}";

    expect_validation_failure_both(
        dangling_reference_document,
        JUCONF_STATUS_VALIDATION_FAILED,
        "/interfaces/interface/ge-0%2F0%2F0/unit/0/family/inet/filter/input");
}

static void
test_interfaces_and_firewall_are_independent_validation_sections(void)
{
    static const char dangling_reference_document[] =
        "{\"interfaces\":{\"interface\":[{\"name\":\"ge-0/0/0\","
        "\"unit\":[{\"name\":\"0\",\"family\":{\"inet\":{\"filter\":{"
        "\"input\":\"missing-filter\"}}}}]}]},"
        "\"firewall\":{\"family\":{\"inet\":{\"filter\":["
        "{\"name\":\"edge\",\"term\":[{\"name\":\"allow\","
        "\"then\":{\"accept\":true}}]}]}}}}";
    static const char invalid_filter_document[] =
        "{\"interfaces\":{\"interface\":[{\"name\":\"ge-0/0/0\","
        "\"unit\":[{\"name\":\"0\",\"family\":{\"inet\":{\"filter\":{"
        "\"input\":\"edge\"}}}}]}]},"
        "\"firewall\":{\"family\":{\"inet\":{\"filter\":["
        "{\"name\":\"edge\",\"term\":[{\"name\":\"web\",\"from\":{"
        "\"source-address\":\"192.0.2.999/24\"},"
        "\"then\":{\"accept\":true}}]}]}}}}";
    juconf_result *result = NULL;
    juconf_tree *tree = juconf_tree_from_json(
        &juconf_junos_schema,
        valid_document,
        sizeof(valid_document) - 1,
        &result);

    CHECK(juconf_junos_schema.validation_sections ==
          juconf_junos_validation_sections);
    CHECK(juconf_junos_schema.validation_section_count ==
          JUCONF_JUNOS_VALIDATION_SECTION_COUNT);
    CHECK(juconf_junos_schema.validation_section_count == 2);
    CHECK(strcmp(
              juconf_junos_schema.validation_sections[0].name,
              "interfaces") == 0);
    CHECK(strcmp(
              juconf_junos_schema.validation_sections[1].name,
              "firewall") == 0);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    juconf_result_destroy(result);
    result = juconf_tree_validate_section(tree, "interfaces");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);
    result = juconf_tree_validate_section(tree, "firewall");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);
    result = juconf_tree_validate_completeness_section(tree, "interfaces");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);
    result = juconf_tree_validate_completeness_section(tree, "firewall");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
    result = NULL;

    tree = juconf_tree_from_json(
        &juconf_junos_schema,
        dangling_reference_document,
        sizeof(dangling_reference_document) - 1,
        &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    result = juconf_tree_validate_section(tree, "firewall");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);
    result = juconf_tree_validate_section(tree, "interfaces");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) ==
          JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(
              juconf_result_path(result),
              "/interfaces/interface/ge-0%2F0%2F0/unit/0/family/inet/"
              "filter/input") == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
    result = NULL;

    tree = juconf_tree_from_json(
        &juconf_junos_schema,
        invalid_filter_document,
        sizeof(invalid_filter_document) - 1,
        &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    result = juconf_tree_validate_section(tree, "interfaces");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);
    result = juconf_tree_validate_section(tree, "firewall");
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) ==
          JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(
              juconf_result_path(result),
              "/firewall/family/inet/filter/edge/term/web/from/"
              "source-address") == 0);
    juconf_result_destroy(result);
    result = juconf_tree_validate(tree);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) ==
          JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(
              juconf_result_path(result),
              "/firewall/family/inet/filter/edge/term/web/from/"
              "source-address") == 0);
    juconf_result_destroy(result);
    juconf_tree_destroy(tree);
    result = NULL;

    tree = juconf_tree_validate_json(
        &juconf_junos_schema,
        invalid_filter_document,
        sizeof(invalid_filter_document) - 1,
        &result);
    CHECK(tree == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) ==
          JUCONF_STATUS_VALIDATION_FAILED);
    CHECK(juconf_result_path(result) != NULL &&
          strcmp(
              juconf_result_path(result),
              "/firewall/family/inet/filter/edge/term/web/from/"
              "source-address") == 0);
    juconf_result_destroy(result);
}

static void
test_recognized_constructs_remain_canonically_valid(void)
{
    static const char recognized_document[] =
        "{\"firewall\":{\"family\":{\"inet\":{\"filter\":["
        "{\"name\":\"edge\",\"term\":["
        "{\"name\":\"icmp-probe\",\"from\":{"
        "\"protocol\":\"icmp\"},"
        "\"then\":{\"reject\":true}},"
        "{\"name\":\"implicit-accept\"}]}]}}}}";

    expect_valid_both(recognized_document);
}

static void
test_cidr_and_port_ranges_reject_out_of_range_values(void)
{
    static const char invalid_prefix_document[] =
        "{\"firewall\":{\"family\":{\"inet\":{\"filter\":["
        "{\"name\":\"edge\",\"term\":[{\"name\":\"web\",\"from\":{"
        "\"source-address\":\"192.0.2.0/33\"},"
        "\"then\":{\"accept\":true}}]}]}}}}";
    static const char invalid_port_document[] =
        "{\"firewall\":{\"family\":{\"inet\":{\"filter\":["
        "{\"name\":\"edge\",\"term\":[{\"name\":\"web\",\"from\":{"
        "\"protocol\":\"udp\","
        "\"source-port\":\"65536\"},"
        "\"then\":{\"accept\":true}}]}]}}}}";

    expect_validation_failure_both(
        invalid_prefix_document,
        JUCONF_STATUS_VALIDATION_FAILED,
        "/firewall/family/inet/filter/edge/term/web/from/"
        "source-address");
    expect_validation_failure_both(
        invalid_port_document,
        JUCONF_STATUS_VALIDATION_FAILED,
        "/firewall/family/inet/filter/edge/term/web/from/"
        "source-port");
}

static void
test_named_lists_require_json_arrays(void)
{
    static const char scalar_filter_document[] =
        "{\"firewall\":{\"family\":{\"inet\":{"
        "\"filter\":{\"name\":\"edge\"}}}}}";
    const char *expected_path = "/firewall/family/inet/filter";
    juconf_result *result = NULL;
    juconf_tree *tree = juconf_tree_from_json(
        &juconf_junos_schema,
        scalar_filter_document,
        sizeof(scalar_filter_document) - 1,
        &result);

    CHECK(tree == NULL);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_VALUE);
        CHECK(juconf_result_path(result) != NULL &&
              strcmp(juconf_result_path(result), expected_path) == 0);
    }
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
    result = NULL;

    tree = juconf_tree_validate_json(
        &juconf_junos_schema,
        scalar_filter_document,
        sizeof(scalar_filter_document) - 1,
        &result);
    CHECK(tree == NULL);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) == JUCONF_STATUS_INVALID_VALUE);
        CHECK(juconf_result_path(result) != NULL &&
              strcmp(juconf_result_path(result), expected_path) == 0);
    }
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
}

#if defined(JUCONF_JUNOS_IMPLEMENTATION)
static juconf_result *
test_port_protocol_callback(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    failure_malloc_size =
        strlen(juconf_path_text(path)) +
        strlen("/source-port") + 1;
    return juconf_junos_validate_port_protocol(tree, path, context);
}

static void
test_path_allocation_failure_is_an_internal_error(void)
{
    static const char document[] =
        "{\"firewall\":{\"family\":{\"inet\":{\"filter\":["
        "{\"name\":\"edge-filter\",\"term\":["
        "{\"name\":\"allow-web-traffic\",\"from\":{"
        "\"protocol\":\"tcp\",\"destination-port\":\"443\"},"
        "\"then\":{\"accept\":true}}]}]}}}}";
    juconf_result *result = NULL;
    juconf_tree *tree = juconf_tree_from_json(
        &juconf_junos_schema, document, sizeof(document) - 1, &result);
    juconf_path *from_path = juconf_path_create(
        "/firewall/family/inet/filter/edge-filter/term/"
        "allow-web-traffic/from",
        strlen(
            "/firewall/family/inet/filter/edge-filter/term/"
            "allow-web-traffic/from"),
        NULL);
    static const juconf_validator_desc validator = {
        JUCONF_ABI_VERSION,
        test_port_protocol_callback,
        NULL
    };

    CHECK(tree != NULL);
    CHECK(result == NULL);
    CHECK(from_path != NULL);
    if (tree != NULL && from_path != NULL) {
        result = juconf_validate_callback_list(
            tree, from_path, &validator, 1);
        CHECK(failure_malloc_size == 0);
        failure_malloc_size = 0;
        CHECK(result != NULL);
        if (result != NULL) {
            CHECK(juconf_result_status(result) ==
                  JUCONF_STATUS_INTERNAL_ERROR);
            CHECK(juconf_result_message(result) != NULL &&
                  strcmp(
                      juconf_result_message(result),
                      "port protocol validation could not allocate a path") ==
                      0);
            CHECK(juconf_result_path(result) != NULL &&
                  strcmp(
                      juconf_result_path(result),
                      juconf_path_text(from_path)) == 0);
        }
    }
    failure_malloc_size = 0;
    juconf_path_destroy(from_path);
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
}
#endif

static void
test_derived_schema_can_add_linux_option_under_system(void)
{
    static const char document[] =
        "{\"system\":{\"host-name\":\"edge-1\","
        "\"firewall-backend\":\"nftables\","
        "\"trusted-network\":\"10.0.0.0/8\"},"
        "\"firewall\":{\"family\":{\"inet\":{\"filter\":["
        "{\"name\":\"edge\",\"term\":[{\"name\":\"allow\","
        "\"then\":{\"accept\":true}}]}]}}}}";
    static const char invalid_document[] =
        "{\"system\":{\"host-name\":\"edge-1\","
        "\"firewall-backend\":\"nftables\","
        "\"trusted-network\":\"10.0.0.0/33\"}}";
    static const juconf_node_desc backend_desc = {
        JUCONF_ABI_VERSION,
        "firewall-backend",
        JUCONF_NODE_LEAF,
        NULL,
        0,
        NULL,
        NULL,
        NULL,
        JUCONF_LEAF_STRING,
        NULL
    };
    static const juconf_node_validation_desc trusted_network_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &juconf_junos_ipv4_cidr_validator,
        1,
        NULL
    };
    static const juconf_node_desc trusted_network_desc = {
        JUCONF_ABI_VERSION,
        "trusted-network",
        JUCONF_NODE_LEAF,
        NULL,
        0,
        NULL,
        NULL,
        NULL,
        JUCONF_LEAF_STRING,
        &trusted_network_validation
    };
    static const juconf_node_desc derived_system_children[] = {
        JUCONF_JUNOS_SYSTEM_CHILDREN_FRAGMENT,
        backend_desc,
        trusted_network_desc
    };
    static const juconf_node_desc derived_system_desc =
        JUCONF_JUNOS_SYSTEM_WITH_CHILDREN(
            derived_system_children,
            sizeof(derived_system_children) /
                sizeof(derived_system_children[0]));
    static const juconf_node_desc derived_root_children[] = {
        derived_system_desc,
        JUCONF_JUNOS_INTERFACES_FRAGMENT,
        JUCONF_JUNOS_FIREWALL_FRAGMENT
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
        "test.linux-derived",
        2,
        &derived_root_desc,
        juconf_junos_validation_sections,
        JUCONF_JUNOS_VALIDATION_SECTION_COUNT
    };
    juconf_result *result = NULL;
    juconf_tree *tree = juconf_tree_from_json(
        &juconf_junos_schema, document, sizeof(document) - 1, &result);

    CHECK(tree == NULL);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) == JUCONF_STATUS_UNKNOWN_FIELD);
        CHECK(juconf_result_path(result) != NULL &&
              strcmp(juconf_result_path(result), "/system/firewall-backend") ==
                  0);
    }
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
    result = NULL;

    result = juconf_schema_validate(&derived_schema);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);
    result = NULL;

    tree = juconf_tree_validate_json(
        &derived_schema, document, sizeof(document) - 1, &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    if (tree != NULL) {
        CHECK(juconf_tree_schema(tree) == &derived_schema);
    }
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
    result = NULL;

    tree = juconf_tree_validate_json(
        &derived_schema,
        invalid_document,
        sizeof(invalid_document) - 1,
        &result);
    CHECK(tree == NULL);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) ==
              JUCONF_STATUS_VALIDATION_FAILED);
        CHECK(juconf_result_path(result) != NULL &&
              strcmp(
                  juconf_result_path(result),
                  "/system/trusted-network") == 0);
    }
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
    result = NULL;

    tree = juconf_tree_from_json(
        &juconf_junos_schema, document, sizeof(document) - 1, &result);
    CHECK(tree == NULL);
    CHECK(result != NULL);
    CHECK(juconf_result_status(result) == JUCONF_STATUS_UNKNOWN_FIELD);
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
}

int
main(void)
{
    test_original_junos_schema_accepts_valid_configuration();
    test_source_address_requires_ipv4_cidr_syntax();
    test_port_matches_require_single_ports_or_ascending_ranges();
    test_port_matches_require_tcp_or_udp_protocol();
    test_protocol_uses_the_published_original_junos_values();
    test_presence_only_actions_must_be_true();
    test_term_has_at_most_one_terminating_action();
    test_interface_filter_attachment_must_reference_existing_filter();
    test_interfaces_and_firewall_are_independent_validation_sections();
    test_derived_schema_can_add_linux_option_under_system();
    test_recognized_constructs_remain_canonically_valid();
    test_cidr_and_port_ranges_reject_out_of_range_values();
    test_named_lists_require_json_arrays();
#if defined(JUCONF_JUNOS_IMPLEMENTATION)
    test_path_allocation_failure_is_an_internal_error();
#endif
    if (failures != 0) {
        fprintf(stderr, "%d test check(s) failed\n", failures);
        return 1;
    }
    return 0;
}
