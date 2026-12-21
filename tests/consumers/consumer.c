#ifdef JUCONF_CONSUMER_HEADER_ONLY
#define JUCONF_IMPLEMENTATION
#endif

#include <juconf/juconf.h>

#include <stdio.h>
#include <string.h>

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
    "\"then\":{\"accept\":true}}]},"
    "{\"name\":\"edge-out\",\"term\":["
    "{\"name\":\"allow-all\",\"then\":{\"accept\":true}}]}]}}}}";

int
main(void)
{
    juconf_result *result = NULL;
    juconf_tree *tree;
    juconf_tree *round_trip;
    char *json;
    size_t length = 0;

    result = juconf_schema_validate(&juconf_junos_schema);
    if (result == NULL ||
        juconf_result_status(result) != JUCONF_STATUS_OK) {
        fprintf(stderr, "schema validation failed\n");
        juconf_result_destroy(result);
        return 1;
    }
    juconf_result_destroy(result);
    result = NULL;

    tree = juconf_tree_validate_json(
        &juconf_junos_schema,
        valid_document,
        strlen(valid_document),
        &result);
    if (tree == NULL || result != NULL) {
        fprintf(stderr, "JSON validation failed: %s\n",
                result == NULL ? "unknown error" : juconf_result_message(result));
        juconf_tree_destroy(tree);
        juconf_result_destroy(result);
        return 1;
    }

    json = juconf_tree_to_json(tree, &length, &result);
    if (json == NULL || result != NULL || length != strlen(json)) {
        fprintf(stderr, "canonical JSON serialization failed\n");
        juconf_tree_json_destroy(json);
        juconf_tree_destroy(tree);
        juconf_result_destroy(result);
        return 1;
    }

    round_trip = juconf_tree_from_json(
        &juconf_junos_schema, json, length, &result);
    if (round_trip == NULL || result != NULL) {
        fprintf(stderr, "canonical JSON could not be decoded\n");
        juconf_tree_destroy(round_trip);
        juconf_tree_json_destroy(json);
        juconf_tree_destroy(tree);
        juconf_result_destroy(result);
        return 1;
    }
    result = juconf_tree_validate(round_trip);
    if (result == NULL ||
        juconf_result_status(result) != JUCONF_STATUS_OK) {
        fprintf(stderr, "round-tripped configuration is invalid\n");
        juconf_result_destroy(result);
        juconf_tree_destroy(round_trip);
        juconf_tree_json_destroy(json);
        juconf_tree_destroy(tree);
        return 1;
    }

    juconf_result_destroy(result);
    juconf_tree_destroy(round_trip);
    juconf_tree_json_destroy(json);
    juconf_tree_destroy(tree);
    return 0;
}
