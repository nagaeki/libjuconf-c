#ifndef JUCONF_JUNOS_FIREWALL_ACTIONS_H
#define JUCONF_JUNOS_FIREWALL_ACTIONS_H

#include <juconf/junos/validators/helpers.h>
#include <juconf/junos/validators/presence_true.h>

JUCONF_PUBLIC extern const juconf_validation_section_desc
    juconf_junos_validation_sections[2];

#if defined(JUCONF_JUNOS_IMPLEMENTATION) || \
    defined(JUCONF_IMPLEMENTATION)

static juconf_result *
juconf_junos_firewall_validate_term_actions(
    const juconf_tree *tree,
    const juconf_path *path,
    const void *context)
{
    static const char *const action_names[] = {
        "accept",
        "discard",
        "reject"
    };
    bool found_action = false;

    (void)context;
    for (size_t i = 0;
         i < sizeof(action_names) / sizeof(action_names[0]);
         ++i) {
        juconf_path *action_path =
            juconf_junos_validator_child_path(path, action_names[i]);
        bool present;

        if (action_path == NULL) {
            return juconf_junos_validator_internal_failure(
                "term action validation could not allocate a path",
                path);
        }
        present = juconf_tree_contains(tree, action_path);

        if (present && found_action) {
            juconf_result *failure = juconf_validation_failure(
                "Junos term has multiple terminating actions",
                action_path);

            juconf_path_destroy(action_path);
            return failure;
        }
        juconf_path_destroy(action_path);
        found_action = found_action || present;
    }
    return NULL;
}

static const juconf_validator_desc
    juconf_junos_firewall_term_actions_validator = {
        JUCONF_ABI_VERSION,
        juconf_junos_firewall_validate_term_actions,
        NULL
    };

static const juconf_node_validation_desc
    juconf_junos_firewall_presence_true_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &juconf_junos_presence_true_validator,
        1,
        &juconf_junos_validation_sections[1]
    };

static const juconf_node_desc juconf_junos_firewall_term_accept_desc = {
    JUCONF_ABI_VERSION,
    "accept",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_BOOL,
    &juconf_junos_firewall_presence_true_validation
};

static const juconf_node_desc juconf_junos_firewall_term_discard_desc = {
    JUCONF_ABI_VERSION,
    "discard",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_BOOL,
    &juconf_junos_firewall_presence_true_validation
};

static const juconf_node_desc juconf_junos_firewall_term_reject_desc = {
    JUCONF_ABI_VERSION,
    "reject",
    JUCONF_NODE_LEAF,
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    JUCONF_LEAF_BOOL,
    &juconf_junos_firewall_presence_true_validation
};

static const juconf_node_desc juconf_junos_firewall_term_then_children[] = {
    juconf_junos_firewall_term_accept_desc,
    juconf_junos_firewall_term_discard_desc,
    juconf_junos_firewall_term_reject_desc
};

static const juconf_node_validation_desc
    juconf_junos_firewall_term_then_validation = {
        JUCONF_ABI_VERSION,
        false,
        NULL,
        0,
        &juconf_junos_firewall_term_actions_validator,
        1,
        &juconf_junos_validation_sections[1]
    };

static const juconf_node_desc juconf_junos_firewall_term_then_desc = {
    JUCONF_ABI_VERSION,
    "then",
    JUCONF_NODE_OBJECT,
    juconf_junos_firewall_term_then_children,
    sizeof(juconf_junos_firewall_term_then_children) /
        sizeof(juconf_junos_firewall_term_then_children[0]),
    NULL,
    NULL,
    NULL,
    0,
    &juconf_junos_firewall_term_then_validation
};
#endif

#endif
