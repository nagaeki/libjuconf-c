# Separate structural tree operations from validation

An editable candidate must be able to hold temporarily incomplete or invalid
configuration. Translators also benefit from decoding a configuration before
deciding whether its values satisfy all rules. If constructing or editing a
tree ran every validation rule, the tree would duplicate the validator's
responsibilities and changes to validation rules would change basic mutation
behavior.

`libjuconf-c` therefore makes structural conformance a tree invariant and
configuration validity a separate operation. Decoding, tree construction, and
edits enforce known fields, node kinds, storage types, identity validity, and
identity uniqueness. The validation module checks requiredness, enums, limits,
callbacks, and other configuration rules against one complete tree.

## Considered Options

- Have decoding and edits enforce the entire validity contract.
- Let a tree contain only valid configurations.
- Enforce structural invariants while constructing and editing, and validate
  configuration rules explicitly.

## Consequences

- An incomplete or semantically invalid candidate can exist while it is being
  edited.
- Decoding or editing can succeed before validation rejects the result.
- Validation lives in its own public module, `<juconf/validate.h>`.
- A schema version identifies structural shape; the library or consumer
  version identifies validation rules.
- Structural changes and rule changes have separate behavioral and versioning
  boundaries.
