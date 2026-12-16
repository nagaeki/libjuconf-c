# juconf

This context describes the configuration model provided by `libjuconf-c`: a
domain-neutral core with an optional Junos layer on top.

## Layers

**Domain-Neutral Core**:
The schema forms, strict decoding, tree operations, and editing operations that
know nothing about Junos or any other consumer domain.
_Avoid_: generic backend, common config object

**Junos Layer**:
The optional declarations, reusable rules, and helpers built on the
**Domain-Neutral Core** that define valid final Junos configuration.
_Avoid_: Junos backend, Junos adapter, Junos parser

**Junos Configuration Schema**:
A **Configuration Schema** built from **Domain-Neutral Core** forms that defines
the published valid shape of a final Junos configuration, including its paths,
node forms, identities, leaf types, completeness rules, and reusable
constraints.
_Avoid_: Junos model, YANG schema, device schema

**Original Junos**:
The unmodified published Junos configuration language and its reusable rules.
It contains no Linux-specific options, such as a firewall backend.
_Avoid_: vanilla Junos, extended Junos

**Junos Configuration Tree**:
A **Configuration Tree** that conforms to a **Junos Configuration Schema**. It
uses the same tree representation and operations as every other
**Configuration Tree**.
_Avoid_: Junos AST, Junos config object, live device configuration

## Consumers and Documents

**Consumer**:
An application embedding `libjuconf-c`. It chooses which library layers and
schema declarations to use. It owns its supported configuration subset,
translation or execution behavior, result envelopes, persistence policy, and
external behavior.
_Avoid_: host, backend, client application

**Configuration Schema**:
A named configuration model assembled from node declarations and validation
rules.
_Avoid_: JSON schema, grammar, config definition

**Configuration Schema Version**:
Identifies the structural shape declared by a **Configuration Schema**: node
names and nesting, node kinds, identity rules, and leaf types. Validation rules
and their behavior do not change this version.
_Avoid_: validator version, format version

**Configuration Tree**:
An opaque in-memory representation of configuration that has the structural
shape of a **Configuration Schema**. It may contain missing required nodes or
invalid values until a **Configuration Validator** accepts it.
_Avoid_: JSON model, syntax tree, config object

**Strict JSON Decoding**:
Parsing exactly one UTF-8 JSON value and rejecting malformed syntax, trailing
content, duplicate object keys, unknown fields, wrong shapes, wrong storage
types, and invalid or duplicate identities. It does not enforce validation
rules such as requiredness, enums, limits, or callbacks.
_Avoid_: JSON loading, lenient parsing

**Completeness Validation**:
Checking that every schema node marked required is present. It is separate from
strict decoding so consumers can choose when to perform it.
_Avoid_: full validation, required parsing

**Configuration Validity**:
Conformance to the selected **Junos Configuration Schema** and its applicable
reusable rules. Whether a **Consumer** supports or can translate a valid
configuration does not change its validity.
_Avoid_: supportability, compatibility

**Consumer Support**:
Whether a **Consumer** can perform its own operation on a valid
configuration. A recognized configuration outside that capability is
unsupported, not invalid.
_Avoid_: configuration validity, accepted subset

**Consumer Extension**:
A configuration node or rule added outside **Original Junos** for a
**Consumer**'s own model, such as a Linux configurator's firewall-backend
option.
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
The schema, path, value, decoding, completeness-validation, and navigation
interface used by validators and translators. It cannot modify a
Configuration Tree.
_Avoid_: immutable tree, view

**Edit Module**:
The optional edit interface that applies validated, transactional changes to a
Configuration Tree and may produce canonical JSON.
_Avoid_: editor, editor API

**Domain Validator**:
A reusable rule that checks configuration meaning beyond node shape, such as
address syntax, ranges, conditional dependencies, or references. A
**Consumer** may supply additional validators when its configuration model
extends the published schema.
_Avoid_: custom validator, business rule

**Configuration Validator**:
The shared operation that checks one configuration, supplied as a
**Configuration Tree** or a JSON document, against its schema and **Domain
Validators**. It knows neither edit history nor a **Consumer**'s capabilities.
_Avoid_: commit check, translator validator, shell validator

**Validation Section**:
A named configuration subtree whose completeness and value rules can be
validated independently, such as interfaces or firewall filters. Rules from a
section may inspect the rest of the **Configuration Tree** for context without
validating those other sections.
_Avoid_: module, validator group, configuration part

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

