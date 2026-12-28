# libjuconf-c — 0.1.0 design specification

## Status

- Design status: initial documentation milestone
- Primary language: C99
- Primary platform: portable C99 core with no OS-specific behavior
- Deliverable: reusable, in-process C library
- Package version: `0.1.0`
- Public C ABI version: `1`
- JSON implementation dependency: `json-c`, private to implementation blocks

This document defines the intended 0.1.0 behavior and is the normative source
for implementation. The vocabulary is defined in
[`GLOSSARY.md`](GLOSSARY.md), and foundational decisions are recorded in
[`docs/adr/`](docs/adr/).

## Summary

`libjuconf-c` provides a reusable, schema-driven configuration model for C99
applications. A Consumer declares a static Configuration Schema using versioned
C descriptors. The library decodes JSON into an opaque Configuration Tree,
checks structural invariants, and validates the configuration through shared
Configuration Validators.

The library has three public concerns:

- a domain-neutral core for schema declarations, structural tree operations,
  and configuration validation;
- an optional edit module for controlled tree mutation and canonical JSON; and
- an optional Junos layer that supplies reusable declarations and validation
  rules for published Original Junos configuration, plus an optional, separately
  versioned Junos Extended Schema derived from it.

The core has no knowledge of Junos, firewalls, routing, translation targets,
shell commands, edit history, persistence, or host state. The Junos layer
defines canonical Configuration Validity for Original Junos without introducing
a second tree, parser, or result model.

Configuration Validity is shared. Whether a Consumer supports, translates, or
can otherwise act on a valid configuration is Consumer Support and remains
separate from validity.

## Motivation

Applications that accept configuration need consistent rules for schemas,
paths, named-list identities, structural decoding, validation, and
diagnostics. Repeating those mechanics in each application makes equivalent
input behave differently and gives each implementation its own validation
bugs.

Repeating domain rules is also unsafe: a configurator and a translator could
disagree about whether an address is syntactically valid, whether two fields
depend on one another, or whether a reference resolves. `libjuconf-c`
therefore shares both the validation mechanism and the reusable rules supplied
by its domain layers.

The library still separates configuration meaning from Consumer behavior. A
valid configuration that a particular Consumer cannot translate is
unsupported, not invalid. Workflow state, target mapping, persistence,
external effects, and domain-specific extensions remain Consumer-owned.

## Goals

- Provide one reusable C99 schema, Configuration Tree, and validation
  implementation for read-only and editable configuration applications.
- Enforce structural invariants when decoding or mutating a Configuration Tree
  and check Configuration Validity explicitly.
- Reject malformed input with stable statuses, deterministic first-failure
  reporting, and normalized configuration paths.
- Keep `json-c` private to implementation blocks and out of public declarations.
- Separate structural tree operations from a distinct configuration validation
  module.
- Provide tree and JSON validation entries, Validation Sections, and reusable
  Domain Validators.
- Version configuration structure separately from validation rules.
- Compose shared schema fragments and Consumer Extensions at source level into
  ordinary static descriptors.
- Share canonical Configuration Validity for Original Junos while keeping
  Consumer Support, extensions, and behavior separate.
- Keep mutable editing and canonical serialization behind an optional module so
  read-only Consumers do not expose editing behavior.
- Preserve the versioned descriptor ABI and guarded single-header component
  style.
- Allow standalone builds containing only the selected modules and the modules
  they depend on, without forcing the optional edit module, the optional Junos
  layer, the optional Junos Extended Schema, or every core module into a
  Consumer.
- Make behavior reproducible by a future implementation in another language
  without changing the semantic contract.

## Non-goals

- Complete Junos OS compatibility or Junos CLI, XML, RPC, device-management, or
  daemon behavior.
- A guarantee that every Junos statement or release is represented. The Junos
  layer publishes only the Original Junos declarations and rules it explicitly
  supports.
- Firewall policy interpretation, routing behavior, translation plans,
  targets, iptables, or other generated output.
- Shell commands, Candidates, commits, revisions, edit history, rollback,
  recovery, state directories, file I/O, or locking.
- A generic JSON DOM, arbitrary JSON editing, or implementation of JSON Schema.
- Scalar arrays, positional lists, unions, defaults, implicit values, `null`
  leaves, schema inheritance, runtime schema merging, or declarative
  cross-field schema constraints in 0.1.0.
- Terminal I/O, threads, asynchronous callbacks, event loops, or process-global
  mutable state.
- Custom allocator hooks.
- Automatic migration of Consumer-owned persisted formats.
- A diagnostic command-line program.
- Licensing and public distribution decisions.

## Naming and Package

The repository/package identity is `libjuconf-c`. Public artifacts use the base
name `juconf`:

- umbrella header: `<juconf/juconf.h>`;
- component headers: `<juconf/result.h>`, `<juconf/schema.h>`,
  `<juconf/tree.h>`, `<juconf/validate.h>`, optional `<juconf/edit.h>`, and
  optional `<juconf/junos.h>` and `<juconf/junos-extended.h>`;
- shared library: `libjuconf` with SOVERSION `1`;
- optional static library: `libjuconf.a`;
- linker flag: `-ljuconf`;
- public symbol prefix: `juconf_`;
- public macro prefix: `JUCONF_`;
- pkg-config module: `libjuconf-c`;
- CMake package: `juconf-c`;
- CMake imported targets: `juconf::juconf` and optional
  `juconf::juconf_static`.

The first target release version is `0.1.0`, following Semantic Versioning.
The package release version, public ABI version, Configuration Schema Version,
Validator Version, and any Consumer-owned JSON format version are independent.

## Versioning

| Version | Identifies | Owner |
| --- | --- | --- |
| Package or release version | The published software release, starting at `0.1.0` | `libjuconf-c` |
| Public ABI version | The public C descriptor and compiled-interface layout, starting at `1` | `libjuconf-c` |
| Configuration Schema Version | Structural shape: node names and nesting, node kinds, identity rules, and leaf storage types | Supplier of the selected structural schema |
| Validator Version | Completeness and value rules: requiredness, allowed enum values, limits, constraints, and callbacks | Library supplying shared rules or Consumer supplying extension rules |

### Configuration Schema Version

A Configuration Schema Version changes only when structural shape changes.
Adding or renaming a node, changing its kind, changing nesting, changing an
identity rule, or changing a leaf type requires a new Configuration Schema
Version.

Fixing a Domain Validator, changing an allowed enum value, adjusting a limit,
or changing requiredness does not change the Configuration Schema Version. A
derived schema that preserves the shared structural shape keeps that structural
schema version even when it adds or changes validation rules.

### Validator Version

A Validator Version identifies the completeness and value rules applied with a
Configuration Schema. A validator set shipped by `libjuconf-c` follows the
library release version. Rules supplied by a Consumer follow that Consumer's
version.

Two builds with the same Configuration Schema Version may accept different
values when their Validator Versions differ. A Consumer that records why a
configuration was accepted must record the Configuration Schema Version and
each validator supplier's version when reproducing that result matters.

### Other Versions

- Public versioned C descriptors and the shared library ABI use version `1`.
- The library does not define a persisted JSON document envelope or a
  library-owned configuration format version. A Consumer's schema defines the
  shape of the JSON it accepts.
- Canonical JSON produced by the optional edit module is a deterministic
  representation of a tree. Persisted schemas and Consumer envelopes require
  their own explicit versioning by the Consumer.

Consumers rebuild against the matching headers when changing `libjuconf-c`
versions. Binary compatibility across library versions is not promised. A
public descriptor or compiled-interface layout change increments the ABI
version.

## Core Concepts

### Consumer

A **Consumer** is an application embedding `libjuconf-c`. It uses the shared
Configuration Validator, selects or derives a Configuration Schema, declares
which valid configurations it supports, performs its own operation, and maps
`juconf_result` failures into its own result model when needed.

A Consumer's capability set does not narrow the selected schema and does not
redefine Configuration Validity. Capability checks report unsupported
configurations separately from validation failures.

### Original Junos and Consumer Extensions

**Original Junos** is the unmodified published Junos configuration language and
its reusable canonical rules. It contains no Linux-specific options.

A **Consumer Extension** is a node or rule added outside Original Junos for a
Consumer's own model, such as a Linux configurator's firewall-backend option. A
System Extension is a Consumer Extension under the `system` hierarchy. Consumer
Extensions belong to the Consumer's derived Configuration Schema, not to
Original Junos.

An extension may add its own nodes, validation rules, and Validation Sections.
It must not remove, weaken, or redefine the shared Original Junos validity
rules.

### Domain-Neutral Core

The **Domain-Neutral Core** is the `result`, `schema`, `tree`, and `validate`
modules plus the optional `edit` module. It knows only generic configuration
forms, structural tree operations, and Consumer-supplied schemas and rules. It
has no knowledge of Junos or any other domain.

### Junos Layer

The **Junos Layer** is an optional set of declarations, reusable validation
rules, and helpers built on the Domain-Neutral Core. It supplies the published
Original Junos Configuration Schema declarations and Domain Validators needed
to determine canonical Configuration Validity for Original Junos.

The Junos Layer does not create a different tree type, parser, validator, or
result model. A Junos Configuration Tree is a normal Configuration Tree, and
validation uses the same `validate` module as every other schema.

### Configuration Schema

A **Configuration Schema** is a static C declaration assembled at source level
from a Structural Schema, Validation Declarations, and reusable fragments. The
Structural Schema defines valid paths, node forms, required list identities,
leaf storage types, and Configuration Schema Version. Validation Declarations
define requiredness, enum membership, limits, Domain Validators, Validation
Sections, and Validator Versions.

Schema and validation declarations remain owned by their supplier and must
remain valid and unchanged for the lifetime of trees and validators created
from them.

### Configuration Tree

A **Configuration Tree** is an opaque library-owned instance of the Structural
Schema belonging to a Configuration Schema. It contains objects, maps, ordered
named lists, and typed leaves.

A Configuration Tree always satisfies structural invariants. It may still be
incomplete or semantically invalid: required descendants may be absent and
validation rules such as enum membership, limits, and callbacks may reject its
values. Tree construction and edits do not imply Configuration Validity.

### Configuration Validity and Consumer Support

**Configuration Validity** means conformance to the selected Configuration
Schema and every applicable shared and extension validation rule. It is
determined by the shared Configuration Validator independently of which
Consumer is acting on the configuration.

**Consumer Support** means whether a Consumer can perform its own operation on
a valid configuration. If the configuration is valid but outside that
Consumer's supported set, the Consumer reports it as unsupported rather than
invalid.

For example, the Junos layer decides whether an address has valid CIDR syntax.
A translator that does not support that address family can then report the
valid address as unsupported.

### Strict JSON Decoding and Completeness Validation

**Strict JSON Decoding** parses exactly one UTF-8 JSON value and enforces
structural conformance to the selected structural schema. It rejects malformed
syntax, trailing non-whitespace content, duplicate object keys, unknown fields,
wrong node shapes, wrong storage types, and invalid or duplicate identities.
It does not enforce requiredness, enum membership, limits, or callbacks.

**Completeness Validation** checks that required descendants are present. It
is separate from strict decoding and is provided by the validation module so a
Consumer can check it when appropriate. An editing Consumer can hold an
incomplete candidate and validate it before commit or another final check.

## Public C Modules

Each module is one public header under `include/juconf/`. The header contains
declarations followed by an implementation block guarded by the module
implementation macro or the aggregate `JUCONF_IMPLEMENTATION` macro.
Any selected public header may be consumed header-only as a standalone
submodule without including the umbrella header.

| Header | Responsibility | Depends on |
| --- | --- | --- |
| `<juconf/result.h>` | Common configuration statuses, diagnostic results, and normalized paths | Standard C only |
| `<juconf/schema.h>` | Structural Configuration Schema descriptors, node forms, identity rules, leaf types, and schema-path leaf lookup | `result` |
| `<juconf/tree.h>` | Typed values, strict structural JSON decoding, and read-only Configuration Tree navigation | `result`, `schema` |
| `<juconf/validate.h>` | Completeness and configuration validation, tree and JSON entries, Validation Sections, and Domain Validator contracts | `result`, `schema`, `tree` |
| `<juconf/edit.h>` | Optional transactional mutation, copying, and canonical JSON serialization | `result`, `schema`, `tree` |
| `<juconf/junos.h>` | Optional Original Junos declarations, reusable Domain Validators, and Validation Section definitions | `result`, `schema`, `tree`, `validate` |
| `<juconf/junos-extended.h>` | Optional Linux-facing Junos Extended Schema composed from Original Junos fragments | `result`, `schema`, `tree`, `validate`, `junos` |
| `<juconf/juconf.h>` | Umbrella include for the complete public API | All component headers |

Dependencies are one-way. Modules communicate only through APIs declared in
the owning public header. They must not inspect another module's opaque layout
or free another module's handle except through its public release function.
When one module needs implementation-only plumbing from another, the owning
header declares that interface under implementation guards so declaration-only
consumers do not see it, and the implementation keeps it out of the public
ABI. Such interfaces do not add consumer-facing capabilities to the owning
module; for example, the tree module owns node-level primitives that the
optional edit module uses without exposing them as read-only tree operations.

The dependency direction encodes the design boundaries:

- `schema` and `tree` never perform configuration validation.
- `validate` is read-only and depends on `tree`; `tree` does not depend on
  `validate`.
- `edit` enforces structural invariants and does not depend on `validate`.
- `junos` supplies shared schemas and rules through the core validation
  contracts and never depends on `edit`.
- `junos-extended` composes Original Junos through its public fragments and
  never changes the Original Junos schema.
- Optional modules never become dependencies of the modules beneath them.

The read-only core is `result`, `schema`, `tree`, and `validate`. A Consumer
that only decodes or navigates structurally may omit `validate`. A Consumer
that only edits structurally may enable `edit` without `validate`. A read-only
Junos Consumer uses the core and Junos layer without exposing `edit`.

### Implementation Macros

- `JUCONF_RESULT_IMPLEMENTATION`
- `JUCONF_SCHEMA_IMPLEMENTATION`
- `JUCONF_TREE_IMPLEMENTATION`
- `JUCONF_VALIDATE_IMPLEMENTATION`
- `JUCONF_EDIT_IMPLEMENTATION`
- `JUCONF_JUNOS_IMPLEMENTATION`
- `JUCONF_JUNOS_EXTENDED_IMPLEMENTATION`
- `JUCONF_IMPLEMENTATION`

Each implementation macro may be defined in exactly one translation unit.
Selected-module header-only use requires the implementation macros of declared
dependencies. For example:

- structural tree use enables `result`, `schema`, and `tree`;
- core configuration validation adds `validate`;
- core editing enables `result`, `schema`, `tree`, and `edit`, without
  `validate`;
- read-only Junos validation enables `result`, `schema`, `tree`, `validate`,
  and `junos`, without `edit`; and
- extended Junos validation adds `junos-extended` to the read-only Junos
  selection; and
- `JUCONF_IMPLEMENTATION` enables all seven modules.

The compiled library is the normal packaged build. Standalone builds may emit
only the requested modules and the modules they depend on, as documented above.

## Source-Level Schema Composition

Reusable Junos declarations and Consumer Extensions are composed in C source.
A Consumer includes or references shared structural fragments, validation rule
declarations, and Validation Sections, then adds its extension declarations to
produce one ordinary static Configuration Schema.

Source-level composition is not runtime schema patching or inheritance. The
composed schema is a complete set of static descriptors with no merge step and
no per-instance overlays.

The composition rules are:

- shared Original Junos structural declarations and validation rules are
  included unchanged;
- Consumer Extensions are added alongside shared declarations and may refer to
  shared paths for context;
- shared rules retain their declared order and cannot be removed, weakened, or
  replaced by extensions;
- the composed schema fixes section and rule ordering in its source
  declarations so validation order is deterministic; and
- a Consumer's capability set is declared separately and is not a restricted
  copy of the Configuration Schema.

Adding a Consumer Extension node changes structural shape and therefore belongs
to a derived Configuration Schema with its own Configuration Schema Version.
Adding or changing Consumer-supplied validation rules without changing shape
keeps that structural version and changes the Consumer's Validator Version.

### Static node fragments

An object child list can include another static node array with
`JUCONF_CHILDREN_FRAGMENT(children, child_count)`. That initializer creates a
`JUCONF_NODE_FRAGMENT` entry in the child list. Fragments are expanded at the
position where they appear and never become Configuration Tree nodes.

This lets a derived object reuse unchanged descendants without copying their
declarations or modifying the shared array:

```c
static const juconf_node_desc derived_system_children[] = {
    JUCONF_CHILDREN_FRAGMENT(
        base_system_desc.children, base_system_desc.child_count),
    JUCONF_CHILDREN_FRAGMENT(
        extension_children,
        sizeof(extension_children) / sizeof(extension_children[0]))
};
```

Fragments may be nested, and each included node keeps its original declaration
pointer, validation declarations, and identity. Schema validation checks
cycles and duplicate names across all expanded children. Tree decoding,
lookup, editable-tree ordering, completeness validation, and semantic
validation all follow the expanded source order.

Replacing a branch uses a new node declaration that references the unchanged
descendants and validators it retains. The original node and schema remain
unchanged.

### Validator fragments

A reusable validator array can be wrapped as a
`juconf_validator_fragment_desc` with `JUCONF_VALIDATORS_FRAGMENT()`. Another
validator array includes it with `JUCONF_VALIDATORS_INCLUDE()` before its own
callbacks:

```c
static const juconf_validator_fragment_desc base_validators =
    JUCONF_VALIDATORS_FRAGMENT(
        shared_validators,
        sizeof(shared_validators) / sizeof(shared_validators[0]));

static const juconf_validator_desc derived_validators[] = {
    JUCONF_VALIDATORS_INCLUDE(base_validators),
    {
        JUCONF_ABI_VERSION,
        consumer_validator,
        consumer_context
    }
};
```

The included validators run first and in their declared order, followed by the
consumer's validators. Validation still stops at the first failure. A derived
validator declaration that omits the include explicitly replaces the list;
composition never silently drops or reorders shared validators.

## Schema Model

### Node Forms

- **Object:** named, schema-defined children at a fixed path. Child names are
  unique and case-sensitive.
- **Map:** nonempty dynamic keys whose values all have one schema-defined child
  shape.
- **Named ordered list:** an ordered collection of object items. Each list
  declares one identity leaf of string or enum storage.
- **Leaf:** one typed scalar with no children.

### Leaf Types

The 0.1.0 structural leaf types are:

- string;
- signed 64-bit integer;
- unsigned 64-bit integer;
- finite IEEE-754 double;
- boolean;
- enum.

Enum leaves have string storage. The set of permitted enum values is a
validation rule and therefore belongs to the Validator Version. Strict
decoding accepts any valid UTF-8 string in enum storage; the Configuration
Validator checks membership.

### Schema Declarations

Structural schema descriptors are versioned C structures starting with:

```c
uint32_t abi_version;
```

Unused pointer and count fields are null or zero. Arrays are bounded by explicit
counts; callers must not rely on sentinel entries.

A structural schema declaration is invalid if:

- its ABI version is unsupported;
- it is null, cyclic, or has an invalid or duplicate name;
- it uses an unsupported node kind or leaf type;
- unused fields contain inconsistent values;
- an object has duplicate child names;
- a map lacks a dynamic child or declares incompatible fields;
- a list lacks an object item schema or a valid required identity leaf; or
- a leaf declares children or incompatible fields.

Structural schema validation is separate from instance decoding and produces a
structured `juconf_result` failure. Invalid validation declarations are
rejected by the Configuration Validator with `JUCONF_STATUS_INVALID_SCHEMA`
before any instance is checked.

Consumers that need the declared storage type for a proposed edit can resolve
a literal segment sequence directly against the schema without constructing a
Configuration Tree. This lookup expands source-level fragments, selects named
object children, follows a map's dynamic child, and enters a list item schema
for list segments. It returns zero and `JUCONF_STATUS_INVALID_PATH` when the
path does not resolve to a leaf. The schema module validates the structural
schema before resolving the path.

### Structural Invariants

The following invariants hold for every successfully constructed or edited
Configuration Tree:

- the root conforms to the root object schema;
- every field is known by the selected structural schema;
- every node has its declared node kind;
- every leaf has its declared storage type;
- object child names and object keys are unique;
- duplicate JSON object keys are rejected at every nesting level, including
  keys that become identical only after escape decoding;
- map keys are nonempty and NUL-free because they participate in paths;
- every named-list item conforms to the object item schema;
- every list item has a present, nonempty, NUL-free identity value of string or
  enum storage; and
- identities are unique within their list.

The identity leaf is a structural exception to deferred requiredness: a list
item cannot be identified structurally without it. Requiredness for every
other node and all other validation rules are enforced only by the validation
module.

List order is preserved. Object key order is insignificant for validity.
Canonical output uses schema order for objects, bytewise order for map keys,
and stored insertion order for lists. Version 0.1.0 applies no defaults and
does not infer missing values.

## Configuration Validation

The `validate` module owns the Configuration Validator. It is a read-only
operation over one whole Configuration Tree and never depends on edit history,
shell state, commit transactions, a translation target, or Consumer
capabilities.

### Configuration Validator Setup

A Configuration Validator is configured with one selected composed
Configuration Schema and all applicable shared and extension validation rules.
It checks:

- required descendants;
- enum membership;
- declared value limits and constraints;
- Domain Validators, including cross-field dependencies and references; and
- rules associated with the selected Validation Sections.

Validation declarations must refer to known schema paths, declare valid rule
shapes, and have a deterministic declaration order. Rule callbacks are
synchronous, must not perform external side effects, and report failures
through `juconf_result`.

### Validation Entries

The validation module provides three semantic operations. Exact public function
names and convenience signatures are finalized during implementation.

**Completeness validation over a tree**

The caller supplies a Configuration Tree and may select one Validation Section
or the whole configuration. The operation checks only requiredness in that
scope. It neither repeats strict decoding nor runs enum, limit, or callback
rules.

**Configuration validation over an existing tree**

The caller supplies a Configuration Tree and may select one Validation Section
or the whole configuration. The operation checks completeness and every value
or Domain Validator rule belonging to that scope. The tree is not mutated.

**Configuration validation over JSON**

The caller supplies JSON. This entry always validates the whole configuration,
because it returns a tree only when the configuration as a whole is valid. The
operation:

1. checks the structural schema and validation declarations;
2. performs Strict JSON Decoding;
3. returns the specific decoding failure without validating values if decoding
   fails;
4. validates the whole decoded Configuration Tree across every declared
   Validation Section; and
5. returns the validated tree on success.

On validation failure, no Configuration Tree is returned to the caller. A
caller that needs only a verdict can discard a returned tree; a translator can
use it directly without decoding again. Section-scoped validation applies to an
existing Configuration Tree; it never returns a partially validated tree from
JSON.

### Validation Sections

A **Validation Section** is a named Configuration Schema scope whose
completeness and value rules can be checked independently. A composed schema
partitions its validation rules into sections: a root section holds rules that
apply to the whole configuration, and named sections hold rules for subtrees
such as interfaces or firewall filters. Every validation rule belongs to
exactly one section.

When a caller selects one section:

- only completeness and value rules belonging to that section are checked;
- a section rule may read any structurally valid part of the whole read-only
  tree to resolve context or references;
- the validation operation does not invoke rules from other sections; and
- a failure outside the selected section does not prevent that section from
  being evaluated, provided strict structural decoding already succeeded.

Whole-configuration validation puts every section declared by the composed
schema in scope and evaluates them in declared order until the first failure.
Consumer Extensions may add sections and rules without changing shared
sections.

### Deterministic Order and First Failure

Validation order is part of the contract and does not depend on hash-table
iteration, object insertion order, or JSON object key order.

For the selected scope:

1. When validation begins from JSON, Strict JSON Decoding completes first.
2. Sections are evaluated in the order declared by the composed schema.
3. Within each section, completeness validation runs before value and Domain
   Validator rules.
4. Completeness visits nodes in schema declaration pre-order: parent before
   descendants, with children in source declaration order.
5. List items are visited in stored order.
6. Map entries are visited in bytewise key order, with a map key checked
   before the entry's value subtree.
7. Semantic value rules visit descendants before their parent.
8. At each present node, built-in value constraints run in declared order,
   followed by Domain Validator callbacks in declared order.

Validation stops at the first failure. The returned `juconf_result` contains
the stable status, a human-readable message, and the normalized path of the
failing node or map key. Enum, limit, and callback failures return
`JUCONF_STATUS_VALIDATION_FAILED`; missing required nodes return
`JUCONF_STATUS_MISSING_REQUIRED`. Both statuses are configuration validation
failures.

A Domain Validator callback may report a more specific descendant path when
that path identifies the offending configuration value. Otherwise, a callback
failure is reported at the validated node's path.

The validator never converts an unsupported configuration into an invalid one.
After validation succeeds, a Consumer may perform its own capability check and
return its own unsupported result.

## Junos Layer

The optional `junos` module supplies reusable Original Junos structural
declarations and Domain Validators as ordinary Configuration Schema parts. It
defines canonical Configuration Validity for the Original Junos subset it
publishes.

The Junos Layer defines:

- published Original Junos paths and parent-child relationships;
- whether each statement is an object, map, ordered named list, or leaf;
- the identity leaf of each named ordered list;
- the core leaf type used for each scalar value;
- reusable schema fragments and Validation Sections;
- requiredness, enum values, limits, and cross-field rules belonging to
  Original Junos; and
- reusable Domain Validators for domain syntax and references, such as IPv4
  CIDR syntax and valid references.

For example, the Junos Layer can declare that
`firewall.family.inet.filter` and each filter's `term` children are ordered
named lists identified by `name`, that `interfaces.interface` and its `unit`
children use named-list identities, and that `from.source-address` has string
storage. A shared Domain Validator can then decide whether a source address has
valid CIDR syntax when that rule applies to Original Junos.

This is canonical validity knowledge, not a concrete configuration instance or
a promise of complete Junos OS compatibility. A declaration is published only
when the library explicitly provides it. Statements outside the published
Original Junos subset are not known by that schema.

A Consumer starts from the shared declarations, includes their validity rules
unchanged, and composes its own Consumer Extensions into a derived schema when
needed. It may add validators for those extensions but may not weaken or
replace shared validity. Whether the Consumer supports a valid Original Junos
statement or a valid extension is declared separately as Consumer Support.

The optional Junos Extended Schema in `<juconf/junos-extended.h>` is a derived
Configuration Schema using those same source-composition rules. It adds
`/system/firewall-backend` and
`/interfaces/interface[]/bind-mac-address`, gives itself a separate schema
identifier and Configuration Schema Version, and reuses the Original Junos
Validation Sections. Interface names remain configuration data, so one
schema-independent `bind-mac-address` leaf applies to every interface item;
the Consumer uses that binding to identify a live Linux device without
changing Original Junos validity.

The Junos Layer does not own:

- Consumer capability declarations or choices about which valid
  configurations a Consumer can act on;
- Junos CLI commands, editing modes, completion, or presentation;
- XML, RPC, NETCONF, or device transport and management behavior;
- calculation of inherited values, inactive statements, groups, or other
  operational Junos state;
- firewall policy interpretation, routing behavior, or daemon behavior; or
- translation targets, generated output, persistence, or host changes.

## Strict JSON Decoding and Read-Only Tree Interface

The read-only `tree` module provides structural operations equivalent to:

```c
juconf_tree *juconf_tree_from_json(
    const juconf_node_desc *schema,
    const char *json,
    size_t length,
    juconf_result **result);
```

Exact function names may be refined during implementation. The normative
behavior is structural:

1. Validate the structural schema descriptor.
2. Decode exactly one UTF-8 JSON value whose root is an object.
3. Reject malformed JSON, trailing content, duplicate object keys, unknown
   fields, wrong node shapes, wrong storage types, invalid map keys or
   identities, and duplicate list identities.
4. Return a Configuration Tree that satisfies structural invariants even when
   required descendants are absent or validation rules would reject a value.

The `tree` module does not check requiredness, enum membership, limits, or
Domain Validators.

Opaque public types include:

- `juconf_path`: a normalized hierarchical address;
- `juconf_value`: a typed scalar value;
- `juconf_tree`: a schema-bound Configuration Tree; and
- `juconf_result`: a diagnostic result.

The read-only tree interface exposes:

- node kind and leaf storage type at a path;
- ordered child names and typed values;
- list identities and list order;
- child lookup by object name or list identity;
- scalar value accessors;
- structural schema lookup for the tree or node;
- traversal needed by read-only validators; and
- disposal of trees, paths, and values.

It does not expose mutation, cloning, validation, persistence, locking, or raw
`json-c` objects. Canonical serialization belongs to the optional edit module,
and validation belongs to the validation module.

## Optional Edit Module

`<juconf/edit.h>` is opt-in. It provides controlled mutation operations for
applications that need to edit configuration:

- set or create a leaf;
- create or edit containers;
- append, update, or remove a named-list item by identity;
- delete a leaf, map entry, container, or list item;
- copy a tree; and
- produce deterministic canonical JSON.

Every mutation checks the operation's structural effect before changing the
tree. Failed mutations leave the tree unchanged. The edit module preserves
known fields, node kinds, storage types, valid identities, and identity
uniqueness.

The edit module does not enforce requiredness, enum membership, limits, or
Domain Validators. Edits may therefore create an incomplete or semantically
invalid tree; callers run the Configuration Validator when they need
Configuration Validity. This keeps structural editing independent of
Validator Versions and lets a Consumer control when validation runs.

The edit module must not add shell, commit, history, I/O, or state concepts.
Consumers that only validate or translate configuration do not use it.

## Result and Error Model

Every fallible `libjuconf-c` operation reports failures through a caller-owned
`juconf_result`. Its initial status set is explicitly assigned and append-only:

```c
typedef enum juconf_status {
    JUCONF_STATUS_OK = 1,
    JUCONF_STATUS_INVALID_ARGUMENT = 2,
    JUCONF_STATUS_INVALID_SCHEMA = 3,
    JUCONF_STATUS_INVALID_JSON = 4,
    JUCONF_STATUS_INVALID_PATH = 5,
    JUCONF_STATUS_INVALID_VALUE = 6,
    JUCONF_STATUS_UNKNOWN_FIELD = 7,
    JUCONF_STATUS_MISSING_REQUIRED = 8,
    JUCONF_STATUS_DUPLICATE_IDENTITY = 9,
    JUCONF_STATUS_VALIDATION_FAILED = 10,
    JUCONF_STATUS_INTERNAL_ERROR = 11
} juconf_status;
```

Status meanings:

- `INVALID_ARGUMENT`: null pointer or invalid ABI version.
- `INVALID_SCHEMA`: malformed or unsupported structural schema or validation
  declaration.
- `INVALID_JSON`: malformed JSON, invalid UTF-8, trailing content, duplicate
  object keys, or unsupported JSON syntax.
- `INVALID_PATH`: malformed or unresolved configuration path.
- `INVALID_VALUE`: wrong node shape or storage type, value outside a scalar
  storage type's range, invalid map key, or invalid identity value.
- `UNKNOWN_FIELD`: an object contains a key not declared by the selected
  structural schema.
- `MISSING_REQUIRED`: completeness validation found an absent required node.
- `DUPLICATE_IDENTITY`: two list items use the same identity value.
- `VALIDATION_FAILED`: an enum, limit, constraint, map-key rule, or Domain
  Validator rejected the configuration.
- `INTERNAL_ERROR`: allocation or unexpected implementation failure.

`juconf_result` contains:

- a stable `juconf_status`;
- a human-readable message;
- an optional normalized configuration path; and
- ownership released by `juconf_result_destroy`.

It does not contain translation plans, Consumer capability results, shell
warnings, edit history, operation objects, or recovery state. Consumer
libraries retain their own result types and map shared configuration failures
into them.

## ABI and Memory Rules

- Declaration-only public headers compile as strict C99.
- Declaration-only headers never include `json-c` or expose `json-c` types.
- Public trees, paths, values, and results are opaque.
- Public descriptors are versioned with `abi_version`.
- Public enum values are explicitly assigned and append-only.
- `JUCONF_ABI_VERSION` has value `1`.
- Consumers rebuild against matching headers when changing library versions;
  binary compatibility across library versions is not promised.
- A public descriptor or compiled-interface layout change increments
  `JUCONF_ABI_VERSION`.
- Library-owned memory is released by the matching public release function.
- There are no process-global streams, mutable caches, or singleton objects.
- The shared library uses hidden visibility and exports only public symbols.
- A single tree is not thread-safe. Separate trees are independent when the
  Consumer does not share owned values or schemas across threads.

## Consumer Integration

### Read-Only Consumers

A validating or inspecting Consumer uses `result`, `schema`, `tree`, and
`validate`, optionally with `junos`. It can perform structural decoding,
completeness validation, whole-configuration validation, path lookup, value
access, and list-identity lookup without exposing editing operations.

The Consumer owns document envelopes, format versions, capability declarations,
translation or execution behavior, and mapping `juconf_result` failures into
its own result model. It does not own a parallel implementation of shared
Original Junos validation.

### Editing Consumers

An editing Consumer enables `edit` in addition to the modules it needs. It
uses the same Configuration Tree and can create, update, delete, copy, and
serialize it. The Consumer invokes the configuration validation module when it
needs to check completeness or validity.

The Consumer owns the surrounding editing lifecycle, such as pending changes,
commit checks, revisions, history, recovery, persistence, locking, and host
I/O. The library does not supply those behaviors.

### Junos Consumers

A Junos-facing Consumer includes the shared Original Junos declarations and
validation rules unchanged. If it has additional model
features, it adds Consumer Extensions in a derived Configuration Schema and
supplies validators for those extensions. It uses the same decoding, tree,
validation, navigation, and optional editing operations as any other Consumer.

The Consumer owns capability declarations, policy execution, target-specific
behavior, generated output, and device interaction. For example, the library
decides whether a source address has valid CIDR syntax, while the Consumer
decides whether it supports that address family and how to translate it.

## Build and Packaging Plan

The implementation will use CMake 3.16 or newer, CTest, and strict C99 with
compiler extensions disabled.

- Project and package name: `libjuconf-c`, version `0.1.0`.
- Private dependency: `json-c`.
- Normal build: `libjuconf` shared library, SOVERSION `1`.
- Optional `JUCONF_BUILD_STATIC=ON`: `libjuconf.a` from the same object code.
- CMake package: `juconf-c`, targets `juconf::juconf` and optional
  `juconf::juconf_static`.
- pkg-config module: `libjuconf-c`.
- Source tree: one aggregate implementation unit, `src/juconf_impl.c`, defining
  `JUCONF_IMPLEMENTATION`; no per-component `.c` files or private companion
  headers.
- Installed headers: the seven public headers under `<juconf/...>`.
- Declaration-only installed headers do not require or expose `json-c`.
- `json-c` remains a private dependency for the shared library and static
  archive. Header-only Consumers that parse or serialize JSON provide `json-c`
  themselves.

Consumers may use the installed shared or static library, one aggregate
header-only implementation unit, or selected component implementation macros
for only the selected modules and the modules they depend on. In particular:

- a core-only validation build omits `edit` and `junos`;
- a read-only Junos build omits `edit`;
- an editing build does not need to enable `validate` or `junos`; and
- omitting an optional module must not require its header, implementation, or
  symbols.

Per-component binary library packaging remains deferred; standalone header-only
builds containing only the needed modules and their dependencies are supported
by guarded implementation macros.

## Test Plan

Implementation tests will use public interfaces only.

### Schema

- Validate every node form, leaf storage type, identity declaration, and
  versioned descriptor field.
- Reject cycles, unsupported ABI versions, duplicate child names, inconsistent
  unused fields, invalid maps or lists, and invalid validation declarations.
- Verify structural schema descriptors remain caller-owned and are not
  mutated.
- Resolve literal paths through objects, fragments, maps, and lists using the
  public schema API, and reject invalid arguments and paths with the expected
  statuses.

### Strict JSON Decoding and Tree

- Accept every supported node form and leaf storage type.
- Reject malformed JSON, invalid UTF-8, trailing content, and duplicate object
  keys at the root and at nested levels.
- Verify escaped-equivalent duplicate keys are rejected.
- Reject unknown fields, wrong shapes, wrong storage types, out-of-range
  storage values, invalid map keys or identities, and duplicate list
  identities.
- Verify enum membership, other limits, callbacks, and non-identity required
  descendants are not enforced by strict decoding.
- Verify object key order is insignificant, named-list order is preserved, and
  structural diagnostics contain the expected path.
- Exercise navigation by object child, map key, list index, and list identity.
- Verify borrowed values remain valid until the owning tree is destroyed.
- Verify accessors reject invalid indices, wrong node kinds, and missing paths
  without mutating state.

### Configuration Validation

- Verify completeness validation reports missing required nodes without running
  value rules.
- Verify enum membership, limits, cross-field constraints, references, node
  callbacks, and map-key callbacks through the validation module.
- Verify a structurally valid but semantically invalid Configuration Tree can
  exist until the Configuration Validator rejects it.
- Verify validation leaves the input tree unchanged.
- Verify JSON validation returns specific structural decoding failures first
  and returns the validated tree only after whole-configuration validation
  succeeds.
- Verify completeness and configuration validation over an existing tree
  support whole-configuration and single-section validation.
- Verify a selected section runs only its own completeness and value rules,
  may read other sections for context, and ignores unrelated section failures.
- Verify deterministic schema-order, list-order, and bytewise-map-order
  traversal and first-failure status, message, and path.
- Verify shared original rules cannot be removed or weakened by a composed
  extension schema.
- Verify validation does not treat a Consumer capability limitation as
  invalid.

### Optional Edit Module

- Verify create, set, edit, delete, append, update, and identity-addressed list
  operations.
- Verify failed mutations leave the entire tree unchanged.
- Verify list positions are preserved on update and remaining relative order is
  preserved on deletion.
- Verify edits preserve structural invariants while allowing incomplete or
  semantically invalid candidates.
- Verify canonical JSON ordering and round-trip determinism.

### Junos Layer

- Verify that published Junos declarations are ordinary core schema
  descriptors and create ordinary Configuration Trees.
- Verify that supported Original Junos paths, node forms, named-list
  identities, leaf storage types, shared rules, and Validation Sections match
  the documented subset.
- Verify shared Junos Domain Validators enforce Original Junos syntax,
  requiredness, limits, and references consistently for every Consumer.
- Verify that a Consumer composes extensions at source level without changing
  Original Junos validity.
- Verify that the optional Junos Extended Schema keeps Linux-facing fields out
  of Original Junos and reuses Original Junos rules and Validation Sections.
- Verify that Consumer Support is reported separately from validity.
- Verify that the core can be built and used without enabling the Junos layer.
- Verify that Junos declarations and rules do not perform firewall routing,
  translation, command, XML, RPC, or persistence behavior.

### API, ABI, and Packaging

- Compile every declaration-only component header independently as strict C99.
- Verify declaration-only inclusion does not include or expose `json-c`.
- Compile `JUCONF_IMPLEMENTATION` and each selected group of implementation
  modules and their dependencies.
- Verify unsupported ABI versions are rejected.
- Build and install shared and optional static artifacts.
- Exercise representative CMake, pkg-config, and header-only Consumers.
- Exercise a structural-only Consumer with no `validate`, `edit`, or `junos`
  implementation.
- Exercise a core validation build with no reference to `<juconf/edit.h>` or
  `<juconf/junos.h>`.
- Exercise a read-only Junos Consumer that does not reference
  `<juconf/edit.h>`.
- Exercise an extended Junos Consumer that includes both Original Junos and
  `junos-extended` without enabling `edit`.
- Exercise an editing build that does not enable validation.

## Deferred Decisions

- Exact lower-level function signatures, descriptor field layouts, and
  convenience APIs. Module responsibilities, dependency direction, version
  ownership, and semantic rules are fixed here.
- Additional convenience forms for source-level schema composition beyond
  `JUCONF_CHILDREN_FRAGMENT()`, `JUCONF_VALIDATORS_FRAGMENT()`, and
  `JUCONF_VALIDATORS_INCLUDE()`.
- Whether canonical JSON serialization is part of the first implementation of
  the edit module or a separately activated sub-module.
- Per-component binary libraries or selective linking beyond standalone
  header-only builds containing only the needed modules and their dependencies.
- Scalar arrays, positional lists, unions, defaults, schema references, runtime
  schema inheritance, and arbitrary cross-field schema constructs.
- The exact public API and initial coverage of published Original Junos
  declarations and rules.
- Additional domain-specific validation helpers.
- Broader OS portability guarantees beyond portable C99 core behavior.
- License and publication model.

## Documentation

- [`README.md`](README.md) provides purpose, design principles, scope, and
  package overview.
- [`SPEC.md`](SPEC.md) is the normative design.
- [`GLOSSARY.md`](GLOSSARY.md) defines shared vocabulary.
- [`docs/adr/`](docs/adr/) records foundational decisions:
  [ADR-0001](docs/adr/0001-domain-neutral-configuration-core.md),
  [ADR-0002](docs/adr/0002-versioned-descriptor-abi-and-modular-components.md),
  [ADR-0003](docs/adr/0003-separate-strict-parsing-from-completeness-validation.md),
  [ADR-0005](docs/adr/0005-canonical-configuration-validity-is-shared.md),
  [ADR-0006](docs/adr/0006-validate-one-configuration-through-tree-or-json-entry.md),
  [ADR-0007](docs/adr/0007-version-structure-separately-from-validation-rules.md),
  [ADR-0008](docs/adr/0008-separate-structural-tree-operations-from-validation.md),
  [ADR-0009](docs/adr/0009-validate-configuration-by-section.md),
  and
  [ADR-0010](docs/adr/0010-keep-extended-junos-above-original.md).
