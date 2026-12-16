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
for implementation.

## Summary

`libjuconf-c` provides a reusable, schema-driven configuration model for C99
applications. A consumer declares a static Configuration Schema using versioned
C descriptors. The library decodes JSON against that schema, validates the
document, and returns an opaque Configuration Tree containing typed values and
ordered named-list items.

The library has two layers. Its domain-neutral core provides the schema forms,
strict decoding, validation, paths, typed values, and read-only tree
operations. An optional `junos` layer on top of the core provides shared Junos
knowledge, including the shape of the final Junos configuration tree. A
separate, opt-in `edit` module provides controlled mutation and canonical JSON
serialization for applications that need to edit configuration.

The core has no knowledge of Junos, firewalls, routing, translation targets,
shell commands, history, persistence, or host state. The Junos layer adds
structural Junos knowledge using the same schema descriptors and tree model;
it does not turn the library into a Junos runtime or move consumer-owned
semantics into the library.

## Motivation

Applications that accept configuration need consistent rules for schemas,
paths, named-list identities, strict JSON decoding, completeness checking, and
diagnostics. Repeating those mechanics in each application makes equivalent
input behave differently and gives each implementation its own validation
bugs.

`libjuconf-c` separates those reusable configuration mechanics from domain
meaning. Its domain-neutral core handles general configuration structure, and
its optional Junos layer records shared structural knowledge about a final
Junos configuration tree. Applications retain their own schemas, policy
meaning, operation results, persistence, and external behavior.

## Goals

- Provide one reusable C99 schema and Configuration Tree implementation for
  read-only and editable configuration applications.
- Reject malformed, ambiguous, or schema-incompatible configuration with stable
  statuses and configuration paths.
- Keep `json-c` private to implementation blocks and out of public declarations.
- Provide a small, read-only interface for validators and translators.
- Keep mutable editing and canonical serialization behind a separate opt-in
  module so read-only consumers do not expose editing behavior.
- Preserve the versioned descriptor ABI and guarded single-header component
  style.
- Provide reusable Junos structural knowledge, including the final
  configuration-tree shape, as a layer on the core rather than as core
  behavior.
- Let consumers use the core alone or start from Junos declarations for
  Junos-shaped configuration.
- Keep domain semantics, result envelopes, persistence, and operation-specific
  statuses in consumer libraries.
- Make behavior reproducible by a future implementation in another language
  without changing the semantic contract.

## Non-goals

- Complete Junos OS compatibility or Junos CLI, XML, RPC, device-management, or
  daemon behavior.
- A guarantee that every Junos statement or every Junos release is represented
  by the Junos layer. The library publishes the supported structural schemas
  explicitly.
- Firewall policy interpretation, routing behavior, translation plans,
  targets, iptables, or other generated output.
- Shell commands, Candidates, commits, revisions, history, rollback, recovery,
  state directories, file I/O, or locking.
- A generic JSON DOM, arbitrary JSON editing, or implementation of JSON Schema.
- Scalar arrays, positional lists, unions, defaults, implicit values, `null`
  leaves, cross-field constraints, or schema inheritance in 0.1.0.
- Terminal I/O, threads, asynchronous callbacks, event loops, or process-global
  mutable state.
- Custom allocator hooks.
- Automatic migration of consumer-owned persisted formats.
- A diagnostic command-line program.
- Licensing and public distribution decisions.

## Naming and Package

The repository/package identity is `libjuconf-c`. Public artifacts use the base
name `juconf`:

- umbrella header: `<juconf/juconf.h>`;
- component headers: `<juconf/result.h>`, `<juconf/schema.h>`,
  `<juconf/tree.h>`, optional `<juconf/edit.h>`, and optional
  `<juconf/junos.h>`;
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
The package release version, public ABI version, and any consumer-owned JSON
format version are independent.

## Versioning

- The package or release version starts at `0.1.0`.
- Public versioned C descriptors and the shared library ABI use `1`.
- The library does not define a persisted JSON document envelope or a
  library-owned configuration format version. A consumer's schema defines the
  shape of the JSON it accepts, including when it uses Junos declarations.
- Canonical JSON produced by the optional edit module is a deterministic
  representation of a tree. Persisted schemas and any consumer envelopes
  require their own explicit versioning by the consumer.

Compatible packaging updates do not change the ABI version. Incompatible ABI
changes require explicit version handling.

## Core Concepts

### Consumer

A Consumer is an application embedding `libjuconf-c`. It chooses whether to
use the core alone or with the optional Junos layer, declares or selects
schemas, decides which operations it uses, performs domain validation, and maps
`juconf_result` failures into its own result model when needed.

### Domain-Neutral Core

The Domain-Neutral Core is the `result`, `schema`, and `tree` implementation
plus the optional `edit` operations. It knows only generic configuration
forms and consumer-supplied schemas. It has no knowledge of Junos or any other
domain.

### Junos Layer

The Junos Layer is an optional set of declarations and helpers built entirely
on the Domain-Neutral Core. It records shared Junos structural knowledge:
published configuration paths, which nodes are objects, maps, named ordered
lists, or leaves, named-list identities, and reusable schema fragments that
describe the shape of a final Junos Configuration Tree.

The Junos Layer does not create a different tree type or parser. A Junos
Configuration Tree is a normal Configuration Tree created from a Junos schema,
and all strict decoding, navigation, completeness, editing, and result
operations work through the core interfaces.

### Configuration Schema

A Configuration Schema is a static C declaration of valid configuration paths,
node forms, required descendants, list identities, leaf types, and allowed
enum values. Schema descriptors remain owned by the Consumer and must remain
valid and unchanged for the lifetime of trees created from them.

### Configuration Tree

A Configuration Tree is an opaque library-owned instance of a Configuration
Schema. It contains objects, maps, ordered named lists, and typed leaves. A
tree created by the read-only API can be inspected but not mutated. The
optional edit module adds controlled mutations to the same tree representation.

### Strict JSON Decoding

Strict JSON decoding accepts exactly one UTF-8 JSON value, rejects malformed
syntax, trailing non-whitespace content, duplicate object keys, and library
violations of the schema. The root value must be a JSON object because every
schema root is an object.

### Completeness Validation

Completeness validation checks that every schema node marked required is
present. It is a distinct operation from strict decoding so that:

- a validating Consumer can reject an incomplete input immediately; and
- an editing Consumer can allow required descendants to be added before its
  final commit check.

Structural validity, identity presence, and unique identities are always
checked during decoding or mutation.

## Public C Modules

Each module is one public header under `include/juconf/`. The header contains
declarations followed by an implementation block guarded by the module
implementation macro or the aggregate `JUCONF_IMPLEMENTATION` macro.

| Header | Responsibility | Depends on |
| --- | --- | --- |
| `<juconf/result.h>` | Common configuration statuses, messages, paths, and disposal | Standard C only |
| `<juconf/schema.h>` | Schema descriptors, leaf types, schema validation, and domain-validator contracts | `result` |
| `<juconf/tree.h>` | Paths, typed values, strict JSON decoding, completeness validation, and read-only tree navigation | `result`, `schema` |
| `<juconf/edit.h>` | Optional transactional mutation, copying, and canonical JSON serialization | `result`, `schema`, `tree` |
| `<juconf/junos.h>` | Optional Junos schemas and shared knowledge of the final configuration-tree shape | `result`, `schema`, `tree` |
| `<juconf/juconf.h>` | Umbrella include for the complete public API | All component headers |

Dependencies are one-way. Modules communicate only through APIs declared in the
owning public header. They must not inspect another module's opaque layout or
free another module's handle except through its public release function.

The read-only core is `result`, `schema`, and `tree`. The optional Junos layer
depends on that core and never changes its behavior. A read-only Junos Consumer
uses the core and Junos layer without exposing `edit` operations.
Applications that edit configuration may additionally enable `edit` and may
combine it with either the core alone or the Junos layer.

### Implementation Macros

- `JUCONF_RESULT_IMPLEMENTATION`
- `JUCONF_SCHEMA_IMPLEMENTATION`
- `JUCONF_TREE_IMPLEMENTATION`
- `JUCONF_EDIT_IMPLEMENTATION`
- `JUCONF_JUNOS_IMPLEMENTATION`
- `JUCONF_IMPLEMENTATION`

Each implementation macro may be defined in exactly one translation unit.
Selected-module header-only use requires the implementation macros of declared
dependencies. For example, a read-only tree program enables `result`, `schema`,
and `tree`; a read-only Junos program also enables `junos`.
`JUCONF_IMPLEMENTATION` enables all five modules.

## Schema Model

### Node Forms

- **Object:** named, schema-defined children at a fixed path. Child names are
  unique and case-sensitive.
- **Map:** nonempty dynamic keys whose values all have one schema-defined child
  shape. A Consumer map-key validator may reject invalid keys.
- **Named ordered list:** an ordered collection of object items. Each list
  declares one required identity leaf of string or enum type.
- **Leaf:** one typed scalar with no children.

### Leaf Types

The 0.1.0 leaf types are:

- string;
- signed 64-bit integer;
- unsigned 64-bit integer;
- finite IEEE-754 double;
- boolean;
- enum.

Enum leaves declare a nonempty set of unique string values. A consumer schema
can restrict its own schema to the leaf types it needs; for example,
a profile need not accept doubles.

### Schema Declarations

The public schema descriptor is a versioned C structure starting with:

```c
uint32_t abi_version;
size_t struct_size;
```

Unused pointer and count fields are null or zero. Arrays are bounded by explicit
counts; callers must not rely on sentinel entries.

A schema is invalid if:

- its ABI version is unsupported or its declared size is too small;
- it is null, cyclic, or has an invalid or duplicate name;
- it uses an unsupported node kind or leaf type;
- unused fields contain inconsistent values;
- an object has duplicate child names;
- a map lacks a dynamic child or declares incompatible fields;
- a list lacks an object item schema or a valid required identity leaf;
- a leaf declares children, map-key validation, or invalid enum values.

Schema validation is separate from instance parsing and produces a structured
`juconf_result` failure.

### Instance Rules

- The root must conform to an object schema.
- Unknown fields are errors.
- Wrong node shapes and leaf types are errors.
- Duplicate object keys are errors at every nesting level, including keys that
  become identical only after JSON escape decoding.
- List order is preserved.
- Every list item has a valid nonempty, NUL-free identity value, and identities
  are unique within their list.
- Object key order is insignificant for validity. Canonical output uses schema
  order for objects, bytewise order for map keys, and insertion order for lists.
- Required descendants are checked by the separate completeness operation.
- v1 applies no defaults and does not infer missing values.
- Ordinary string leaves are length-delimited. Object names, map keys, and list
  identities are nonempty and NUL-free because they participate in paths.

Consumer validation callbacks may inspect a path, proposed value or map key,
and—when invoked through the edit module—the previous value. Callback
signatures are finalized during implementation without changing the ownership
rules. Callbacks are synchronous, must not perform external side effects, and
report failures through `juconf_result`.

## Junos Layer

The optional `junos` module provides reusable Junos structural knowledge as
ordinary Configuration Schema declarations built from the core descriptor
forms. It does not add another schema language, parser, tree representation,
or result model.

The Junos Layer defines the published shape of a final Junos Configuration
Tree:

- the paths and parent-child relationships of supported Junos configuration
  statements;
- whether each statement is an object, map, ordered named list, or leaf;
- the identity leaf of each named ordered list;
- the core leaf type used for each scalar value; and
- shared schema fragments and requiredness that apply wherever those
  declarations are used.

This is schema-level knowledge, not a concrete configuration instance or a
promise of complete Junos OS compatibility. A schema is published only when
the library explicitly provides it, and a Consumer remains responsible for
choosing the subset it supports. Unsupported statements can be excluded from
the Consumer's profile and therefore rejected as unknown fields by the core.

For example, the Junos Layer can declare that
`firewall.family.inet.filter` and each filter's `term` children are ordered
named lists identified by `name`, and that `interfaces.interface` and its
`unit` children use named-list identities as well. It can also declare that
`from.source-address` is a string leaf. It does not decide whether a
particular profile supports every match statement, whether a string is a
valid IPv4 CIDR prefix, how terms are translated, or what a target system
should do with the result.

Junos declarations may be used as a starting point for a Consumer's own
schema. A Consumer can restrict supported nodes, make profile-specific nodes
required, and attach domain validators using the normal core facilities. It
must not need to copy the shared tree definition or implement a parallel
representation.

The Junos Layer does not own:

- Junos CLI commands, editing modes, completion, or presentation;
- XML, RPC, NETCONF, or device transport and management behavior;
- calculation of inherited values, inactive statements, groups, or other
  operational Junos state;
- firewall, routing, interface, or daemon semantics; or
- translation targets, generated output, persistence, or host changes.

## JSON Decoding and Completeness

The read-only tree module provides operations equivalent to:

```c
juconf_tree *juconf_tree_from_json(
    const juconf_node_desc *schema,
    const char *json,
    size_t length,
    juconf_result **result);

juconf_result *juconf_tree_validate_required(const juconf_tree *tree);
```

Exact function names may be refined during implementation. The semantic split
is normative:

1. `tree_from_json` validates the schema declaration, decodes strict JSON, and
   validates every present node against the schema, including unknown fields,
   duplicate keys, value types, enums, list shapes, and list identities.
2. `validate_required` checks that all required schema descendants are present.

A validating Consumer can invoke both operations immediately. An editing
Consumer can invoke strict decoding when loading a JSON document and defer
completeness validation until its own commit or final-check operation.

## Read-Only Tree Interface

Opaque public types include:

- `juconf_path`: a normalized hierarchical address;
- `juconf_value`: a typed scalar value;
- `juconf_tree`: a schema-bound Configuration Tree;
- `juconf_result`: a diagnostic result.

The read-only tree interface exposes:

- node kind and leaf type at a path;
- ordered child names and typed values;
- list identities and list order;
- child lookup by object name or list identity;
- scalar value accessors;
- schema lookup for the tree or node;
- disposal of trees, paths, and values.

It does not expose mutation, cloning, persistence, locking, or raw `json-c`
objects. Canonical serialization belongs to the optional edit module.

## Optional Edit Module

`<juconf/edit.h>` is opt-in. It provides controlled mutation operations for
applications that need to edit configuration:

- set or create a leaf;
- create or edit containers;
- append, update, or remove a named-list item by identity;
- delete a leaf, map entry, container, or list item;
- copy a tree;
- produce deterministic canonical JSON.

Every mutation validates the proposed operation before changing the tree.
Failed mutations leave the tree unchanged. The edit module preserves the same
schema, identity, type, and validator rules as strict decoding.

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

- `INVALID_ARGUMENT`: null pointer, invalid ABI version, or incompatible
  descriptor size.
- `INVALID_SCHEMA`: malformed or unsupported schema declaration.
- `INVALID_JSON`: malformed JSON, invalid UTF-8, trailing content, or duplicate
  object keys.
- `INVALID_PATH`: malformed or unresolved configuration path.
- `INVALID_VALUE`: wrong node shape, wrong leaf type, out-of-range number,
  invalid enum value, or invalid identity value.
- `UNKNOWN_FIELD`: an object contains a key not declared by its schema.
- `MISSING_REQUIRED`: completeness validation found an absent required node.
- `DUPLICATE_IDENTITY`: two list items use the same identity value.
- `VALIDATION_FAILED`: a consumer validator rejected a value or map key.
- `INTERNAL_ERROR`: allocation or unexpected implementation failure.

`juconf_result` contains:

- a stable `juconf_status`;
- a human-readable message;
- an optional normalized configuration path;
- ownership released by `juconf_result_destroy`.

It does not contain Translation Plans, shell warnings, history, operation
objects, or recovery state. Consumer libraries retain their own result types
and map shared configuration failures into them.

## ABI and Memory Rules

- Declaration-only public headers compile as strict C99.
- Declaration-only headers never include `json-c` or expose `json-c` types.
- Public trees, paths, values, and results are opaque.
- Public descriptors are versioned with `abi_version` and `struct_size`.
- Public enum values are explicitly assigned and append-only.
- `JUCONF_ABI_VERSION` has value `1`.
- New optional descriptor fields are added only within the declared
  `struct_size` or under a new ABI version.
- Library-owned memory is released by the matching public release function.
- There are no process-global streams, mutable caches, or singleton objects.
- The shared library uses hidden visibility and exports only public symbols.
- A single tree is not thread-safe. Separate trees are independent when the
  Consumer does not share owned values or schemas across threads.

## Consumer Integration

### Read-Only Consumers

A validating or inspecting Consumer uses `result`, `schema`, and `tree`,
optionally with `junos`. It can perform strict decoding, completeness
validation, path lookup, value access, and list-identity lookup without
exposing editing operations.

The Consumer owns document envelopes, format versions, domain validation,
external behavior, and mapping `juconf_result` failures into its own result
model.

### Editing Consumers

An editing Consumer enables `edit` in addition to the read-only modules. It
uses the same Configuration Tree and can create, update, delete, copy, and
serialize it.

The Consumer owns the surrounding editing lifecycle, such as pending changes,
commit checks, revisions, history, recovery, persistence, locking, and host
I/O. The library does not supply those behaviors.

### Junos Consumers

A Junos-facing Consumer starts from the relevant Junos declarations, restricts
them to the supported profile, and attaches domain validators where needed. It
uses the same decoding, completeness, navigation, and optional editing
operations as any other Consumer.

The Consumer owns feature support, policy meaning, target-specific behavior,
generated output, and any device interaction. For example, the Junos Layer can
identify an address as a string leaf, while the Consumer validates its
address-family syntax.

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
- Installed headers: the six public headers under `<juconf/...>`.
- Declaration-only installed headers do not require or expose `json-c`.
- `json-c` remains a private dependency for the shared library and static
  archive. Header-only consumers that parse or serialize JSON provide `json-c`
  themselves.

Consumers may use the installed shared or static library, one aggregate
header-only implementation unit, or selected component implementation macros
with their dependency closure.

## Test Plan

Implementation tests will use public interfaces only.

### Schema

- Validate every node form, leaf type, required flag, enum set, and identity
  declaration.
- Reject cycles, unsupported ABI versions, undersized descriptors, duplicate
  child names, inconsistent unused fields, invalid lists, and invalid enums.
- Verify schema descriptors remain caller-owned and are not mutated.

### Strict JSON and Validation

- Accept every supported node form and leaf type.
- Reject malformed JSON, invalid UTF-8, trailing content, and duplicate object
  keys at the root and at nested levels.
- Verify escaped-equivalent duplicate keys are rejected.
- Reject unknown fields, wrong shapes, wrong leaf types, out-of-range numbers,
  invalid enums, empty identities, and duplicate list identities.
- Verify object key order is insignificant, named-list order is preserved, and
  diagnostics contain the expected path.
- Verify strict decoding succeeds on an in-progress tree with missing
  non-identity required descendants, while completeness validation reports
  `MISSING_REQUIRED`.
- Verify consumer node and map-key validators populate paths and failure
  statuses correctly.

### Read-Only Tree

- Exercise navigation by object child, map key, list index, and list identity.
- Verify borrowed values remain valid until the owning tree is destroyed.
- Verify accessors reject invalid indices, wrong node kinds, and missing paths
  without mutating state.

### Optional Edit Module

- Verify create, set, edit, delete, append, update, and identity-addressed list
  operations.
- Verify failed mutations leave the entire tree unchanged.
- Verify list positions are preserved on update and remaining relative order is
  preserved on deletion.
- Verify canonical JSON ordering and round-trip determinism.

### Junos Layer

- Verify that published Junos schemas are ordinary core schema descriptors and
  create ordinary Configuration Trees.
- Verify that supported Junos paths, node forms, named-list identities, leaf
  types, and shared required nodes match the documented final-tree shape.
- Verify that a Consumer can restrict a Junos schema to a supported profile and
  attach domain validation without introducing a separate tree or parser.
- Verify that the core can be built and used without enabling the Junos layer.
- Verify that Junos structural knowledge does not perform firewall, routing,
  translation, command, XML, RPC, or persistence behavior.

### API, ABI, and Packaging

- Compile every declaration-only component header independently as strict C99.
- Verify declaration-only inclusion does not include or expose `json-c`.
- Compile `JUCONF_IMPLEMENTATION` and each selected implementation closure.
- Verify ABI-version and descriptor-size rejection.
- Build and install shared and optional static artifacts.
- Exercise representative CMake, pkg-config, and header-only consumers.
- Exercise a read-only consumer with no reference to `<juconf/edit.h>`.
- Exercise a core-only consumer with no reference to `<juconf/junos.h>`, and a
  read-only Junos consumer that does not reference `<juconf/edit.h>`.

## Deferred Decisions

- Exact lower-level function signatures and convenience APIs. Module
  responsibilities, dependency direction, and semantic rules are fixed here.
- Whether canonical JSON serialization is part of the first implementation of
  the edit module or a separately activated sub-module.
- Per-component binary libraries or selective linking beyond public header
  independence.
- Scalar arrays, positional lists, unions, defaults, schema references, and
  cross-field schema constraints.
- The exact public API and initial coverage of published Junos final-tree
  declarations beyond the shared structure required by the first Consumers.
- Domain-specific validation helpers.
- Broader OS portability guarantees beyond portable C99 core behavior.
- License and publication model.

## Documentation

- `README.md` provides purpose, design principles, scope, and package overview.
- `SPEC.md` is the normative design.
- `GLOSSARY.md` defines shared vocabulary.
- `docs/adr/` records foundational decisions.

