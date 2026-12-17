# Provide a domain-neutral configuration core

> _Amended to include shared validation knowledge as accepted in ADR-0005._

Applications need consistent rules for Configuration Schemas, Configuration
Trees, paths, named-list identities, strict JSON decoding, completeness
validation, and diagnostics. If each application implements those mechanics
separately, equivalent input can be accepted or rejected differently.

Putting Junos assumptions directly into the shared mechanics would also make
the model less useful for non-Junos configuration and would couple every
application to one domain.

`libjuconf-c` therefore provides a domain-neutral core as its foundation.
Junos schema declarations and reusable validation knowledge belong in a
separate optional layer on top of that core, as recorded in
[ADR-0005](0005-canonical-configuration-validity-is-shared.md).

## Considered Options

- Make the public schema and tree model Junos-specific.
- Leave the schema, tree, parsing, and identity rules to each Consumer.
- Replace the typed model with a generic JSON DOM.
- Provide a domain-neutral configuration core with optional domain layers.

## Consequences

- The domain-neutral core has no dependency on Junos or other domain
  semantics.
- Applications using the core share one schema, tree, parser, and validation
  implementation.
- Applications that work with Junos configuration can opt in to the Junos
  layer without forcing it on non-Junos users.
- Domains that do not share a library layer keep their own validation rules,
  and Consumer behavior, persistence, result envelopes, and external effects
  remain consumer-owned.
- Consumers rebuild against matching headers when package or ABI versions
  change.

