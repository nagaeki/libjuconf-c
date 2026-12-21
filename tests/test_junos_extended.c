#include <stdio.h>
#include <string.h>

#include <juconf/junos-extended.h>

static int failures;

#define CHECK(condition)                                                   \
    do {                                                                   \
        if (!(condition)) {                                                \
            fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__,        \
                    __LINE__, #condition);                                 \
            ++failures;                                                    \
        }                                                                  \
    } while (0)

static const char original_document[] =
    "{"
    "\"system\":{\"host-name\":\"edge-1\"},"
    "\"interfaces\":{\"interface\":["
    "{\"name\":\"ge-0/0/0\",\"unit\":[{\"name\":\"0\"}]}]}"
    "}";

static const char extended_document[] =
    "{"
    "\"system\":{\"host-name\":\"edge-1\","
    "\"firewall-backend\":\"nftables\"},"
    "\"interfaces\":{\"interface\":["
    "{\"name\":\"eth0\","
    "\"bind-mac-address\":\"02:42:ac:11:00:02\","
    "\"unit\":[{\"name\":\"0\"}]},"
    "{\"name\":\"eth1\","
    "\"bind-mac-address\":\"02:42:ac:11:00:03\","
    "\"unit\":[{\"name\":\"1\"}]}]}"
    "}";

static const char interface_extension_only_document[] =
    "{"
    "\"system\":{\"host-name\":\"edge-1\"},"
    "\"interfaces\":{\"interface\":["
    "{\"name\":\"eth0\","
    "\"bind-mac-address\":\"02:42:ac:11:00:02\","
    "\"unit\":[{\"name\":\"0\"}]}]}"
    "}";

static void
expect_schema_valid(const juconf_schema_desc *schema)
{
    juconf_result *result = juconf_schema_validate(schema);

    CHECK(result != NULL);
    CHECK(result != NULL &&
          juconf_result_status(result) == JUCONF_STATUS_OK);
    juconf_result_destroy(result);
}

static void
expect_unknown_field(
    const juconf_schema_desc *schema,
    const char *document,
    const char *expected_path)
{
    juconf_result *result = NULL;
    juconf_tree *tree = juconf_tree_from_json(
        schema,
        document,
        strlen(document),
        &result);

    CHECK(tree == NULL);
    CHECK(result != NULL);
    if (result != NULL) {
        CHECK(juconf_result_status(result) == JUCONF_STATUS_UNKNOWN_FIELD);
        CHECK(juconf_result_path(result) != NULL &&
              strcmp(juconf_result_path(result), expected_path) == 0);
    }
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
}

static void
test_extended_schema_composes_linux_extensions(void)
{
    juconf_result *result = NULL;
    juconf_tree *tree;
    juconf_path *backend_path = juconf_path_create(
        "/system/firewall-backend",
        strlen("/system/firewall-backend"),
        NULL);
    juconf_path *mac_path = juconf_path_create(
        "/interfaces/interface/eth0/bind-mac-address",
        strlen("/interfaces/interface/eth0/bind-mac-address"),
        NULL);
    const juconf_value *backend_value;
    const juconf_value *mac_value;

    CHECK(juconf_junos_extended_schema.configuration_schema_version == 2);
    CHECK(strcmp(
              juconf_junos_extended_schema.identifier,
              "juconf.junos-extended") == 0);
    CHECK(juconf_junos_extended_schema.validation_sections ==
          juconf_junos_validation_sections);
    CHECK(juconf_junos_extended_schema.validation_section_count ==
          JUCONF_JUNOS_VALIDATION_SECTION_COUNT);

    tree = juconf_tree_validate_json(
        &juconf_junos_extended_schema,
        extended_document,
        strlen(extended_document),
        &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    if (tree != NULL && backend_path != NULL && mac_path != NULL) {
        size_t length = 0;

        backend_value = juconf_tree_get(tree, backend_path, NULL);
        mac_value = juconf_tree_get(tree, mac_path, NULL);
        CHECK(backend_value != NULL);
        CHECK(mac_value != NULL);
        if (backend_value != NULL) {
            CHECK(strcmp(
                      juconf_value_as_string(backend_value, &length),
                      "nftables") == 0);
        }
        if (mac_value != NULL) {
            CHECK(strcmp(
                      juconf_value_as_string(mac_value, &length),
                      "02:42:ac:11:00:02") == 0);
        }
    }
    juconf_path_destroy(backend_path);
    juconf_path_destroy(mac_path);
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
}

static void
test_original_junos_schema_remains_separate(void)
{
    juconf_result *result = NULL;
    juconf_tree *tree;

    expect_schema_valid(&juconf_junos_schema);
    expect_schema_valid(&juconf_junos_extended_schema);
    CHECK(juconf_junos_schema.configuration_schema_version == 1);
    CHECK(strcmp(
              juconf_junos_schema.identifier,
              "juconf.original-junos") == 0);

    tree = juconf_tree_validate_json(
        &juconf_junos_schema,
        original_document,
        strlen(original_document),
        &result);
    CHECK(tree != NULL);
    CHECK(result == NULL);
    juconf_tree_destroy(tree);
    juconf_result_destroy(result);
    result = NULL;

    expect_unknown_field(
        &juconf_junos_schema,
        extended_document,
        "/system/firewall-backend");
    expect_unknown_field(
        &juconf_junos_schema,
        interface_extension_only_document,
        "/interfaces/interface/eth0/bind-mac-address");
}

int
main(void)
{
    test_extended_schema_composes_linux_extensions();
    test_original_junos_schema_remains_separate();
    if (failures != 0) {
        fprintf(stderr, "%d test check(s) failed\n", failures);
        return 1;
    }
    return 0;
}
