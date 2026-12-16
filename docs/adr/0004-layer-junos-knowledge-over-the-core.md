# Layer Junos knowledge over the domain-neutral core

Applications need generic schema and tree operations, and Junos-facing
applications also need a shared description of how a final Junos configuration
tree is shaped. Leaving all Junos structure in each Consumer would duplicate
paths, node forms, and list identities and allow incompatible descriptions to
develop. Moving Junos concepts into the core would make every schema carry
domain assumptions and would prevent the core from being a clean reusable
configuration model.

## Decision

Keep the core domain-neutral and provide an optional Junos layer on top of it.
The Junos layer expresses shared Junos knowledge through the core's existing
schema descriptors and tree model. It defines the published shape of a final
Junos configuration tree: its paths, which nodes are objects, maps, ordered
named lists, or leaves, how lists identify their items, and reusable shared
schema fragments.

A consumer starts from the relevant Junos declarations, restricts them to the
profile it supports, and supplies semantic validation and behavior. A Junos
configuration tree remains an ordinary core tree; there is no parallel Junos
tree, parser, or result model.

## Considered Options

- Keep every Junos definition in each Consumer.
- Put Junos structural definitions into the domain-neutral core.
- Create a separate Junos configuration library.
- Keep a domain-neutral core and add an optional Junos layer to `libjuconf-c`.

## Consequences

- The dependency is one-way: the Junos layer depends on the core, and the core
  never depends on or recognizes Junos.
- Applications with non-Junos schemas can use the core without enabling the
  Junos layer.
- Junos-facing consumers share one definition of the final configuration-tree
  shape, including paths, node forms, list identities, and leaf types.
- Consumers still decide which Junos features a profile accepts and own
  semantic validation, firewall or routing behavior, translation, commands,
  persistence, and live host state.
- The Junos layer describes published configuration structure, not complete
  compatibility with every Junos release, CLI, XML, RPC, or device behavior.
- Public Junos declarations follow the same versioned descriptor ABI and guarded
  single-header conventions as the core.
