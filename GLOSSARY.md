# juconf

This context describes the configuration model provided by `libjuconf-c`: a
domain-neutral core with an optional Junos layer on top.

## Layers

**Domain-Neutral Core**:
The schema forms, strict decoding, tree operations, and editing operations that
know nothing about Junos or any other consumer domain.
_Avoid_: generic backend, common config object

**Junos Layer**:
The optional declarations and helpers built on the **Domain-Neutral Core** that
carry Junos-specific structural knowledge, including the shape of a final
Junos configuration tree.
_Avoid_: Junos backend, Junos adapter, Junos parser

**Junos Configuration Schema**:
A **Configuration Schema** assembled from **Domain-Neutral Core** descriptors
that describes a published Junos final-tree shape, including its paths, node
forms, named-list identities, leaf types, and shared required nodes.
_Avoid_: Junos model, YANG schema, device schema

**Junos Configuration Tree**:
A **Configuration Tree** that conforms to a **Junos Configuration Schema**. It
uses the same tree representation and operations as every other
**Configuration Tree**.
_Avoid_: Junos AST, Junos config object, live device configuration

## Consumers and Documents

**Consumer**:
An application embedding `libjuconf-c`. It chooses which library layers and
schema declarations to use. It owns profile restrictions, domain-validation
rules, result types, persistence policy, and external behavior.
_Avoid_: host, backend, client application

**Configuration Schema**:
A static, versioned C declaration of valid paths, node forms, required
descendants, list identities, leaf types, and enum values.
_Avoid_: JSON schema, grammar, config definition

**Configuration Tree**:
An opaque parsed representation of configuration that conforms to a
Configuration Schema.
_Avoid_: JSON model, syntax tree, config object

**Strict JSON Decoding**:
Parsing exactly one UTF-8 JSON value and rejecting malformed syntax, trailing
content, duplicate object keys, unknown fields, wrong shapes, wrong types,
invalid identities, and other schema violations.
_Avoid_: JSON loading, lenient parsing

**Completeness Validation**:
Checking that every schema node marked required is present. It is separate from
strict decoding so consumers can choose when to perform it.
_Avoid_: full validation, required parsing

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
A Consumer callback that checks semantics the schema cannot express, such as
address syntax, ranges, or cross-field relationships.
_Avoid_: custom validator, business rule

**Result**:
A library-owned diagnostic containing a stable status, message, and optional
Path.
_Avoid_: error object, status response

