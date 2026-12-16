# Validate configuration by section

> _Clarified to state the first-failure boundary accepted in ADR-0006._

Different parts of a configuration change and fail independently. During an
interactive edit, the shell often needs to recheck interfaces without
rechecking firewall filters, and a translator may want to validate the
sections it consumes separately. Whole-tree-only validation either repeats
unrelated work or reports failures outside the part the caller asked about.

`libjuconf-c` therefore lets a Configuration Schema designate validation
sections. A caller supplies one complete Configuration Tree and selects either
one section or the whole configuration. Section validation checks completeness
and value rules belonging to that section, using the same deterministic order
and returning the first failure. A section validator may read elsewhere in the
read-only tree to resolve a reference, but it does not invoke validators from
other sections. Whole-configuration validation puts every section in scope and
evaluates them in order until the first failure.

## Considered Options

- Offer only whole-configuration validation.
- Give each section a separate schema and isolated configuration tree.
- Validate one shared tree while allowing section-scoped evaluation.

## Consequences

- The shell can validate only the section affected by an edit.
- The translator can validate the sections it will consume independently of
  unrelated sections.
- A failure outside the selected section does not prevent that section from
  being evaluated, provided strict structural decoding already succeeded.
- Cross-section references remain expressible because section callbacks
  receive the whole read-only tree, but each rule belongs to the section where
  it is declared.
