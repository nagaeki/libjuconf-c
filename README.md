# libjuconf-c

`libjuconf-c` is a reusable C99 library for applications that need a typed,
schema-driven configuration model. It provides strict JSON decoding, schema
validation, paths, typed values, read-only configuration trees, and optional
controlled mutation.

The library is organized in two layers:

- a **domain-neutral core** that works with objects, maps, ordered named lists,
  leaves, and consumer-defined schemas; and
- an optional **Junos layer** built on the core that provides shared Junos
  knowledge, including the shape of the final Junos configuration tree.

The core does not know about Junos. The Junos layer adds Junos-specific paths,
node forms, list identities, leaf types, and reusable schema declarations
without introducing a second configuration tree or parser. It describes shared
configuration shape; it does not own firewall policy meaning, translation
plans, shells, commits, routing daemon behavior, or host state.

## Project status

This repository is at the initial documentation milestone. The public contract
and architecture are defined in [`SPEC.md`](SPEC.md) and [`docs/adr/`](docs/adr/);
the library and packaging are not implemented yet.

The library is standalone. Applications can use the domain-neutral core by
itself, add the Junos layer when they work with Junos-shaped configuration, and
choose the read-only or editable interface they need.

## Design principles

The public model is built from static, versioned C descriptors and opaque
handles. Schema and tree implementations remain separate from consumer
semantics, and strict decoding is separate from completeness validation.

Junos-specific structural knowledge is expressed through the same descriptors
and tree representation. The core stays usable for non-Junos schemas, while
Junos-facing applications start from common declarations for the final
configuration tree instead of defining incompatible versions of that structure.

## Planned capabilities

- Versioned C descriptor schemas for objects, maps, ordered named lists, and
  typed leaves.
- Strict decoding of UTF-8 JSON, including rejection of duplicate object keys,
  duplicate list identities, unknown fields, wrong shapes, and wrong types.
- Stable diagnostic statuses, messages, and configuration paths.
- Opaque paths, typed values, and read-only configuration trees.
- Separate completeness validation for required descendants, so a validating
  translator can reject immediately while an editor can check at commit time.
- An optional, separately declared edit module for editors.
- Deterministic canonical JSON output in the mutable module.
- An optional Junos layer, expressed as reusable core schema declarations and
  helpers, that defines the published shape of a final Junos configuration
  tree: paths, containers, list identities, leaf forms, and shared schema
  fragments.
- Junos-facing consumers can use those declarations as a starting point,
  restrict them to a supported profile, and add their own domain validators
  without introducing a separate tree representation.
- Installed shared and optional static libraries plus header-only component
  modes.
- Strict C99 declaration-only headers that never expose `json-c`.

## Scope boundaries

The domain-neutral core does not know about Junos, firewalls, routing,
translation targets, shells, persistence, or host state.

The Junos layer adds shared Junos configuration structure, but `libjuconf-c`
still does not own:

- complete Junos OS compatibility, including its CLI, XML, RPC, device
  management, or every statement from every Junos release;
- firewall policy interpretation, routing daemon behavior, target-specific
  translation semantics, or generated output;
- shell commands, Candidates, commits, revisions, history, rollback, or
  recovery;
- file I/O, state directories, locks, daemons, or host discovery;
- process-global streams, mutable global state, or an event loop;
- a general-purpose JSON DOM or an implementation of JSON Schema.

Domain validation remains with the consumer. For example, the Junos layer can
say that an address is a string leaf and where it appears in the final tree,
while the firewall module checks IPv4 CIDR syntax and whether a port is allowed
with a protocol.

## Example configuration

The core is not limited to Junos-shaped configurations. A consumer can define a
schema for an application configuration such as:

```json
{
  "server": {
    "host": "localhost",
    "port": 8080
  },
  "environment": {
    "LOG_LEVEL": "debug"
  },
  "plugin": [
    {
      "name": "metrics",
      "enabled": true
    },
    {
      "name": "tracing",
      "enabled": false
    }
  ]
}
```

Here `server` is an object, `environment` is a map, `plugin` is an ordered named
list identified by `name`, and each leaf has a declared type. The schema, not
the library, determines whether that JSON document is valid.

The shared model is intentionally narrower than arbitrary JSON:

- the root is an object;
- lists contain objects with a unique identity leaf;
- scalar arrays, positional lists, unions, defaults, and implicit values are
  deferred;
- optionality is represented by absence, not a special JSON `null` leaf.

The Junos layer uses this same model. For a supported Junos profile, it can
declare, for example, that `firewall.family.inet.filter` and the `term` nodes
inside a filter are ordered named lists identified by `name`, and that an
`interfaces.interface` item and its `unit` items have the same identity form.
That is structural knowledge shared by Junos-facing consumers; the decision
that a particular consumer supports only a small subset of those nodes remains
with that consumer.

## Planned package identity

| Item | Planned value |
| --- | --- |
| Repository/package | `libjuconf-c` |
| Release version | `0.1.0`, following Semantic Versioning |
| Public ABI version | `1` |
| Public symbol prefix | `juconf_` |
| Public headers | `<juconf/result.h>`, `<juconf/schema.h>`, `<juconf/tree.h>`, optional `<juconf/edit.h>` and `<juconf/junos.h>` |
| Umbrella header | `<juconf/juconf.h>` |
| Shared library | `libjuconf` with SOVERSION `1` |
| Optional static library | `libjuconf.a` |
| CMake package | `juconf-c` |
| CMake targets | `juconf::juconf`, optional `juconf::juconf_static` |
| pkg-config module | `libjuconf-c` |

The package and release version, public ABI version, and any consumer-owned
JSON configuration version are independent.

## Requirements and build plan

The planned implementation requires:

- a C99 compiler;
- CMake 3.16 or newer;
- `json-c` for the compiled library or header-only implementations that parse
  or serialize JSON;
- `pkg-config` only when consuming the installed module through pkg-config.

Installed declaration-only headers will not require `json-c` and will not
expose `json-c` types.

Once implementation lands, the normal build will be:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Documentation

- [`SPEC.md`](SPEC.md): normative 0.1.0 design and public contract
- [`GLOSSARY.md`](GLOSSARY.md): shared vocabulary
- [`docs/adr/`](docs/adr/): architectural decisions
- [`AGENTS.md`](AGENTS.md): repository guidance
- [`docs/agents/`](docs/agents/): issue-tracker and domain-doc conventions

