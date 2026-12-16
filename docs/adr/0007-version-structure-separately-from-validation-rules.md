# Version configuration structure separately from validation rules

A Configuration Tree's structure and the rules used to decide whether its
values are acceptable change for different reasons. Adding a node or changing
its kind can affect applications that inspect or convert the tree. Fixing a
CIDR validator, changing an allowed value, or adjusting a requiredness rule
does not change that structural shape.

`libjuconf-c` therefore versions them separately. The Configuration Schema
version changes only when node names, nesting, node kinds, identity rules, or
leaf types change. Requiredness, allowed values, constraints, and callback
behavior belong to the Validator Version: the version of the library supplying
the validators, or the Consumer's version for rules it supplies.

## Considered Options

- Give structure and all validation behavior one version that changes for any
  validity change.
- Version the structural schema separately from the rules that validate
  values.

## Consequences

- A validator bug fix or a changed allowed-value list does not require a new
  Configuration Schema version.
- Two builds with the same Configuration Schema version may accept different
  values when their Validator Versions differ.
- A Consumer that records why a configuration was accepted must record both
  the schema version and the validator supplier's version when reproducing the
  result matters.
- A derived schema preserving the same shape keeps its structural schema
  version even when it adds or changes validation rules.
