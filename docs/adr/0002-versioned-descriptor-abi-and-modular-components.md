# Use a versioned descriptor ABI and modular single-header components

`libjuconf-c` exposes versioned static C schema descriptors, opaque handles,
header-only component modules with guarded implementations, strict C99 public
declarations, and a private `json-c` dependency.

The public modules are `result`, `schema`, `tree`, the opt-in `edit` module, and
the opt-in `junos` layer. The Junos layer uses the same descriptors and tree
types as any consumer-defined schema.

## Considered Options

- Expose `json-c` or another runtime object model directly.
- Use a conventional `.c`/`.h` pair for every internal responsibility.
- Put the schema and tree in one monolithic public header.
- Put Junos declarations in the domain-neutral schema and tree modules.
- Use versioned descriptors and guarded single-header conventions with
  domain-neutral names.

## Consequences

- Public schema and callback descriptors begin with `abi_version` and
  `struct_size` and can grow compatibly.
- Public trees, paths, values, and results remain opaque.
- Declaration-only inclusion compiles as strict C99 and does not require
  `json-c`.
- The normal build emits all implementations from one translation unit while
  selected header-only builds enable an explicit dependency closure.
- Core-only builds can omit the Junos implementation; the Junos layer depends
  on the core rather than the other way around.
- Installed headers are part of the stable ABI and must preserve compatibility
  within ABI version `1`.

