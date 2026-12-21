# juconf

This context describes the configuration model provided by `libjuconf-c`: a
domain-neutral core with an optional Junos layer on top.

## Layers

<a id="domain-neutral-core"></a>

**Domain-Neutral Core**:
The schema forms, structural decoding, tree operations, validation operations,
and optional editing operations that know nothing about Junos or any other
consumer domain.
_Avoid_: generic backend, common config object

<a id="junos-layer"></a>

**Junos Layer**:
The optional declarations, reusable rules, and helpers built on the
**Domain-Neutral Core** that define the canonical validity of published
**Original Junos** configuration.
_Avoid_: Junos backend, Junos adapter, Junos parser

<a id="junos-configuration-schema"></a>

**Junos Configuration Schema**:
A **Configuration Schema** built from **Domain-Neutral Core** forms that defines
the published valid shape of a final Junos configuration, including its paths,
node forms, identities, leaf types, completeness rules, and reusable
constraints.
_Avoid_: Junos model, YANG schema, device schema

<a id="original-junos"></a>

**Original Junos**:
The unmodified published Junos configuration language and its reusable
canonical validation rules. It contains no Linux-specific options, such as a
firewall backend.
_Avoid_: vanilla Junos, extended Junos

<a id="junos-extended-schema"></a>

**Junos Extended Schema**:
An optional, separately versioned derived **Configuration Schema** supplied by
`libjuconf-c` that composes **Original Junos** with Linux-facing **Consumer
Extensions**. It reuses Original Junos declarations, Domain Validators, and
**Validation Sections**, and does not change Original Junos validity.
_Avoid_: patched Junos, extended Junos

<a id="junos-configuration-tree"></a>

**Junos Configuration Tree**:
A **Configuration Tree** that conforms to a **Junos Configuration Schema**. It
uses the same tree representation and operations as every other
**Configuration Tree**.
_Avoid_: Junos AST, Junos config object, live device configuration

## Consumers and Documents

<a id="consumer"></a>

**Consumer**:
An application embedding `libjuconf-c`. It chooses which library layers to use
and composes its selected schema from shared declarations and Consumer
Extensions. It separately declares the valid configurations it supports and
owns its extension rules, translation or execution behavior, result envelopes,
persistence policy, and external behavior.
_Avoid_: host, backend, client application

<a id="configuration-schema"></a>

**Configuration Schema**:
A named configuration model assembled at source level from a Structural Schema
and Validation Declarations.
_Avoid_: JSON schema, grammar, config definition

**Schema Fragment**:
A reusable static declaration included directly by one or more **Configuration
Schemas**. A children fragment contributes ordered descendant nodes to an
**Object**; a validator fragment contributes ordered **Domain Validators** to
a node declaration. Including a fragment keeps the shared declaration
unchanged and is not runtime schema inheritance.
_Avoid_: schema overlay, inherited schema

<a id="structural-schema"></a>

**Structural Schema**:
The part of a Configuration Schema that defines node names and nesting, node
kinds, identity rules, and leaf storage types. It determines the Configuration
Schema Version and is the input to strict decoding, tree operations, and edits.
_Avoid_: shape-only schema, parser schema

<a id="validation-declaration"></a>

**Validation Declaration**:
The part of a Configuration Schema that attaches requiredness, enum values,
limits, Domain Validators, and Validation Sections to a Structural Schema. Its
rules belong to Validator Versions, not the Configuration Schema Version.
_Avoid_: schema rule, config rule

<a id="configuration-schema-version"></a>

**Configuration Schema Version**:
Identifies the structural shape declared by a **Configuration Schema**: node
names and nesting, node kinds, identity rules, and leaf types. Validation rules
and their behavior do not change this version.
_Avoid_: validator version, format version

<a id="configuration-tree"></a>

**Configuration Tree**:
An opaque in-memory representation of configuration that has the structural
shape of a **Configuration Schema**. It may contain missing required nodes or
invalid values until a **Configuration Validator** accepts it.
_Avoid_: JSON model, syntax tree, config object

<a id="strict-json-decoding"></a>

**Strict JSON Decoding**:
Parsing exactly one UTF-8 JSON value and rejecting malformed syntax, trailing
content, duplicate object keys, unknown fields, wrong shapes, wrong storage
types, invalid map keys, and invalid or duplicate identities. It does not
enforce validation rules such as requiredness, enums, limits, or callbacks.
_Avoid_: JSON loading, lenient parsing

<a id="completeness-validation"></a>

**Completeness Validation**:
Checking that every schema node marked required is present. It is separate from
strict decoding, and the **Configuration Validator** exposes it independently
so consumers can choose when to perform it.
_Avoid_: full validation, required parsing

<a id="configuration-validity"></a>

**Configuration Validity**:
Conformance to the selected **Configuration Schema** and every applicable shared
and extension validation rule. Whether a **Consumer** supports or can translate
a valid configuration does not change its validity.
_Avoid_: supportability, compatibility

<a id="consumer-support"></a>

**Consumer Support**:
Whether a **Consumer** can perform its own operation on a valid
configuration. A recognized configuration outside that capability is
unsupported, not invalid.
_Avoid_: configuration validity, accepted subset

<a id="consumer-extensions"></a>

**Consumer Extension** (collectively, **Consumer Extensions**):
A configuration node or rule added outside **Original Junos** for a
**Consumer**'s own model, such as a Linux configurator's firewall-backend
option. It belongs to the consumer's derived **Configuration Schema** and does
not change the validity or version of **Original Junos**.
_Avoid_: Junos statement, original Junos

**System Extension**:
A **Consumer Extension** placed under the configuration's `system` hierarchy.
It belongs to a derived **Configuration Schema**, not **Original Junos**.
_Avoid_: Junos system statement, top-level Linux extension

## Tree Model

**Node**:
One object, map, ordered named list, or leaf in a Configuration Tree.
_Avoid_: config entry, element

**Object**:
A node with a fixed schema-defined set of uniquely named children.
_Avoid_: dictionary, struct

**Map**:
A node with dynamic keys whose values all share one schema-defined shape.
_Avoid_: object, dictionary

**Named Ordered List**:
An ordered collection of object items addressed by one required, unique
identity leaf.
_Avoid_: array, set, named list

**Leaf**:
A typed scalar value with no children.
_Avoid_: field, terminal node

**Identity Leaf**:
The required string or enum leaf that uniquely identifies an item in a Named
Ordered List.
_Avoid_: key, primary key, list key

**Path**:
A normalized hierarchical address to a node, with escaping for separator and
control characters.
_Avoid_: location, pointer

**Value**:
A typed scalar owned by a Configuration Tree or caller.
_Avoid_: JSON value

## Operations and Interfaces

**Read-Only Tree**:
The structural schema, path, value, strict decoding, and navigation interface
used by validators and translators. It cannot modify a Configuration Tree.
_Avoid_: immutable tree, view

**Edit Module**:
The optional edit interface that applies structurally checked, transactional
changes to a Configuration Tree and may produce canonical JSON. It does not
decide **Configuration Validity**.
_Avoid_: editor, editor API

<a id="domain-validator"></a>

**Domain Validator**:
A reusable rule that checks configuration meaning beyond node shape, such as
address syntax, ranges, conditional dependencies, or references. A
**Consumer** may supply additional validators for **Consumer Extensions**;
shared validators cannot be removed, weakened, or redefined by an extension.
_Avoid_: custom validator, business rule

<a id="configuration-validator"></a>

**Configuration Validator**:
The shared operation that checks one configuration, supplied as a
**Configuration Tree** or a JSON document, against its schema and **Domain
Validators**. It uses a deterministic order, returns the first failure, and
knows neither edit history nor a **Consumer**'s capabilities.
_Avoid_: commit check, translator validator, shell validator

<a id="validation-section"></a>

**Validation Section**:
A named configuration subtree whose completeness and value rules can be
validated independently, such as interfaces or firewall filters. Rules from a
section may inspect the rest of the **Configuration Tree** for context without
validating those other sections.
_Avoid_: module, validator group, configuration part

<a id="validator-version"></a>

**Validator Version**:
Identifies the completeness and value rules applied with a schema, including
requiredness, enums, limits, constraints, and callbacks. A shipped validator
set follows its library version; consumer-supplied rules follow the
**Consumer**'s version.
_Avoid_: schema version, configuration version

**Result**:
A library-owned diagnostic containing a stable status, message, and optional
Path.
_Avoid_: error object, status response

