# Share canonical configuration validity, not consumer capabilities

Both the configurator and the translator need to agree on whether a Junos-like
configuration is valid, and a reusable configuration library is the natural
owner of that meaning. Validating only generic node mechanics would still
allow the two consumers to disagree about CIDR syntax, cross-field
dependencies, or references. Letting a consumer narrow validity to what it
supports would also turn a translator limitation into a claim that a valid
configuration is malformed.

`libjuconf-c` therefore keeps a domain-neutral core and layers canonical Junos
schema declarations and reusable semantic rules on top of it. Configuration
validity is determined by that shared configuration model, independently of
whether a consumer can act on the configuration. Each consumer describes
support and translation capabilities separately. Workflow state, target
mapping, diagnostics policy, persistence, and external behavior remain
consumer-owned.

## Considered Options

- Share only schema and validation mechanics and leave domain rules to every
  consumer.
- Let each consumer restrict the shared schema and redefine validity for its
  supported subset.
- Share canonical configuration validity while keeping consumer capabilities
  separate.

## Consequences

- The domain-neutral core remains unaware of Junos.
- The Junos layer owns reusable validity declarations and rules, not shell,
  translation, daemon, or host behavior.
- The configurator and translator can apply the same validation to the same
  configuration.
- A valid configuration that a translator cannot translate is reported as
  unsupported, not invalid.
- Shared validation is independent of edit history or commit transactions so
  both consumers can use it.
