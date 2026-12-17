# Use a versioned descriptor ABI and modular single-header components

> _Amended to include the validation module accepted in ADR-0008 and to
> require rebuilding when changing library versions._

`libjuconf-c` exposes versioned static C schema descriptors, opaque handles,
header-only component modules with guarded implementations, strict C99 public
declarations, and a private `json-c` dependency.

The public modules are `result`, `schema`, `tree`, `validate`, the opt-in
`edit` module, and the opt-in `junos` layer. The validation module owns
completeness and configuration validation over an existing tree or JSON. The
Junos layer uses the same descriptors, tree types, and validation contracts as
any consumer-defined schema.

## Considered Options

- Expose `json-c` or another runtime object model directly.
- Use a conventional `.c`/`.h` pair for every internal responsibility.
- Put the schema and tree in one monolithic public header.
- Put configuration validation into the schema or tree module.
- Put Junos declarations in the domain-neutral schema and tree modules.
- Use versioned descriptors and guarded single-header conventions with
  domain-neutral names.

## Consequences

- Public descriptors begin with `abi_version` and reject unsupported versions.
- Consumers rebuild against matching headers when changing library versions;
  binary compatibility across library versions is not promised.
- A public descriptor or compiled-interface layout change increments
  `JUCONF_ABI_VERSION`.
- Public trees, paths, values, and results remain opaque.
- Declaration-only inclusion compiles as strict C99 and does not require
  `json-c`.
- Configuration validation has its own `<juconf/validate.h>` module and depends
  on `tree`; `tree` and `edit` never depend on validation behavior.
- The normal build emits all implementations from one translation unit while
  standalone header-only builds include only the selected modules and the
  modules they depend on.
- Core validation builds can omit the optional `edit` and `junos` modules; the
  Junos layer depends on the core and validation modules rather than the other
  way around.
- Installed headers must match the ABI version of the installed library.

