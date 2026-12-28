# libjuconf-c

`libjuconf-c` is a reusable C99 library for applications that need a typed,
schema-driven configuration model. It provides
[structural schema](GLOSSARY.md#structural-schema) declarations, strict JSON
decoding, configuration validation, paths, typed values, read-only
configuration trees, and optional controlled mutation.

The library separates three concerns:

- a **domain-neutral core** for configuration structure and validation;
- an optional **Junos layer** for canonical validity of published
  [Original Junos](GLOSSARY.md#original-junos) configuration and an optional
  derived [Junos Extended Schema](GLOSSARY.md#junos-extended-schema); and
- an optional **edit module** for structurally checked mutation and canonical
  JSON serialization.

The core does not know about Junos. The Junos layer supplies reusable Original
Junos declarations, rules, and Validation Sections through the same core
mechanisms as any other schema. It does not introduce a second configuration
tree, parser, validator, or result model.

## Project status

The initial 0.1.0 library is implemented as guarded public headers with one
aggregate implementation unit. It can be consumed directly from source, as
installed shared or static libraries, or through CMake and pkg-config metadata.
The public contract and architecture are defined in [`SPEC.md`](SPEC.md),
[`GLOSSARY.md`](GLOSSARY.md), and [`docs/adr/`](docs/adr/).

Applications can use the domain-neutral core by itself, add the Junos layer
when they work with Junos-shaped configuration, opt in to the Linux-facing
extended schema, and choose whether to enable the edit module. Standalone
header-only builds can include only the needed modules and their dependencies.

## Design principles

### Structural invariants are separate from configuration validity

Strict JSON decoding and tree edits enforce structure: known fields, node
shapes, storage types, valid identities, and identity uniqueness. They do not
require all required descendants to be present or enforce enum membership,
limits, or domain rules.

A [Configuration Tree](GLOSSARY.md#configuration-tree) can therefore be
structurally valid while incomplete or semantically invalid. The separate
[Configuration Validator](GLOSSARY.md#configuration-validator) checks
completeness, value rules, limits, and Domain Validators when the Consumer asks
it to. Validation is available for an existing tree or directly for JSON; the
JSON entry returns the validated tree on success.

Validation rules are organized into
[Validation Sections](GLOSSARY.md#validation-section). A Consumer can validate
one section or the whole configuration. A section rule may read elsewhere in
the read-only tree for context, but validating one section does not invoke
rules from another section. Validation follows the schema's declared order and
stops at the first failure with its status, message, and path.

### Shared validity is separate from Consumer Support

[Configuration Validity](GLOSSARY.md#configuration-validity) is conformance to
the selected Configuration Schema and every applicable shared and extension
rule. It does not depend on whether a Consumer can translate, execute, or
otherwise act on the configuration.

[Consumer Support](GLOSSARY.md#consumer-support) describes that capability. A
valid configuration outside a Consumer's supported set is unsupported, not
invalid. Consumer capability declarations do not narrow the shared schema and
do not redefine validity.

The Junos layer therefore owns reusable Original Junos domain rules as well as
structure. For example, the shared Junos validator decides whether a source
address has valid CIDR syntax. A translator separately decides whether it
supports that address family and how to translate it.

### Structure and validation rules are versioned separately

The [Configuration Schema Version](GLOSSARY.md#configuration-schema-version)
identifies node names, nesting, node kinds, identity rules, and leaf types. It
changes only when structural shape changes.

The [Validator Version](GLOSSARY.md#validator-version) identifies the
requiredness and value rules applied to that structure. Shared rule sets follow
the library release version; Consumer-supplied extension rules follow the
Consumer's version. Fixing or changing a rule does not require a new
Configuration Schema Version.

The package release version, public C ABI version, Configuration Schema
Version, Validator Version, and any Consumer-owned JSON format version are
independent.

### Schemas compose at source level

Consumers compose shared Junos declarations and their own
[Consumer Extensions](GLOSSARY.md#consumer-extensions) in C source to produce
one ordinary static Configuration Schema. There is no runtime schema merge or
schema inheritance.

Shared Original Junos declarations and rules remain unchanged. A Consumer
Extension may add nodes, rules, or Validation Sections, but it cannot remove,
weaken, or redefine shared validity. A Consumer that adds Linux-specific
options, such as a firewall-backend setting under `system`, describes those
options in a derived schema rather than treating them as Original Junos.

The optional `<juconf/junos-extended.h>` module is one such derived schema. It
uses the same public fragments available to any Consumer to add
`/system/firewall-backend` and
`/interfaces/interface[]/bind-mac-address`. Original Junos does not depend on
it and continues to reject both fields.

## Capabilities

- Versioned C descriptor schemas for objects, maps, ordered named lists, and
  typed leaves.
- Direct schema-path lookup that resolves a literal segment sequence to a
  leaf's declared storage type without constructing a Configuration Tree.
- Strict structural decoding of UTF-8 JSON, including rejection of duplicate
  object keys, duplicate list identities, unknown fields, wrong shapes, wrong
  storage types, and invalid identities.
- A separate validation module that supports completeness validation and
  configuration validation over an existing Configuration Tree or directly
  over JSON.
- Requiredness, enum membership, limits, cross-field rules, references, and
  synchronous Domain Validators.
- Section-scoped and whole-configuration validation with deterministic
  first-failure statuses, messages, and normalized paths.
- Opaque paths, typed values, and read-only Configuration Trees.
- An optional edit module with transactional mutations and deterministic
  canonical JSON output. Edits preserve structural invariants but do not run
  validation rules.
- An optional Junos layer supplying reusable Original Junos structural
  declarations, shared validation rules, and Validation Sections.
- An optional Junos Extended Schema that keeps Linux-facing fields separate
  from Original Junos while reusing the same tree and validation contracts.
- Source-level composition of Consumer Extensions without changing Original
  Junos validity.
- Installed shared and optional static libraries plus standalone header-only
  builds containing only the needed modules and their dependencies.
- Strict C99 declaration-only headers that never expose `json-c`.

## Scope boundaries

The domain-neutral core does not know about Junos, firewalls, routing,
translation targets, shells, edit history, persistence, or host state.

The Junos layer adds canonical validity for the Original Junos declarations it
publishes, but `libjuconf-c` still does not own:

- complete Junos OS compatibility, including its CLI, XML, RPC, device
  management, or every statement from every Junos release;
- a Consumer's supported-feature set or whether it can translate a valid
  configuration;
- firewall policy interpretation, routing daemon behavior, target-specific
  translation, or generated output;
- shell commands, Candidates, commits, revisions, edit history, rollback, or
  recovery;
- file I/O, state directories, locks, daemons, or host discovery;
- process-global streams, mutable global state, or an event loop; or
- a general-purpose JSON DOM or an implementation of JSON Schema.

Consumer-facing libraries retain their own result models, capability
declarations, extensions, persistence, and external behavior. They use the
shared Configuration Validator for shared validity instead of duplicating or
redefining Original Junos rules.

## Example configuration

The core is not limited to Junos-shaped configurations. A Consumer can define a
schema and validation rules for an application configuration such as:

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
list identified by `name`, and each leaf has a declared storage type. Strict
decoding checks that structure. The Consumer's
[validation declarations](GLOSSARY.md#validation-declaration) decide
requiredness, allowed enum values, limits, and semantic rules, and the shared
Configuration Validator checks whether the document is valid.

The shared model is intentionally narrower than arbitrary JSON:

- the root is an object;
- lists contain objects with a unique identity leaf;
- scalar arrays, positional lists, unions, defaults, and implicit values are
  deferred; and
- optionality is represented by absence, not a special JSON `null` leaf.

The Junos layer uses this same model. For a published Original Junos subset, it
can declare that `firewall.family.inet.filter` and the `term` nodes inside a
filter are ordered named lists identified by `name`, that an
`interfaces.interface` item and its `unit` items use the same identity form,
and that a source address has string storage with shared CIDR validation. A
Consumer records separately which valid parts of that configuration it
supports.

The optional Junos Extended Schema uses the same tree and adds
`/system/firewall-backend` and
`/interfaces/interface[]/bind-mac-address`. Interface names remain the
ordered-list identity. A Linux-facing Consumer can inspect each interface
item's configured name and MAC binding, then locate the corresponding live
device separately from validation.

## Package identity

| Item | Value |
| --- | --- |
| Repository/package | `libjuconf-c` |
| Release version | `0.1.0`, following Semantic Versioning |
| Public ABI version | `1` |
| Public symbol prefix | `juconf_` |
| Public headers | `<juconf/result.h>`, `<juconf/schema.h>`, `<juconf/tree.h>`, `<juconf/validate.h>`, optional `<juconf/edit.h>`, `<juconf/junos.h>`, and `<juconf/junos-extended.h>` |
| Umbrella header | `<juconf/juconf.h>` |
| Shared library | `libjuconf` with SOVERSION `1` |
| Optional static library | `libjuconf.a` |
| CMake package | `juconf-c` |
| CMake targets | `juconf::juconf`, optional `juconf::juconf_static` |
| pkg-config module | `libjuconf-c` |

The `result`, `schema`, `tree`, and `validate` modules form the read-only
dependency core. `edit` is optional and independent of validation. `junos` is
optional, depends on the validation core, and never depends on `edit`.
`junos-extended` is optional, depends on `junos`, and never changes or hides
the Original Junos schema.

Consumers are expected to rebuild against the matching headers when changing
`libjuconf-c` versions. Binary compatibility across library versions is not
promised.

## Requirements

Building and testing require:

- a C99 compiler;
- CMake 3.16 or newer;
- `json-c` for the compiled library or header-only implementations that parse
  or serialize JSON; and
- `pkg-config` only when consuming the installed module through pkg-config.

Installed declaration-only headers do not require `json-c` and do not
expose `json-c` types.

## Building and testing

The default build produces the shared `libjuconf` library and can be built and
tested directly from a source checkout without installing anything:

```sh
cmake -S . -B build
cmake --build build
cmake -E chdir build ctest --output-on-failure
```

Enable `JUCONF_BUILD_STATIC=ON` to produce `libjuconf.a` from the same object
code. `JUCONF_BUILD_SHARED` defaults to `ON`; a static-only build can be made
with:

```sh
cmake -S . -B build-static \
  -DJUCONF_BUILD_SHARED=OFF \
  -DJUCONF_BUILD_STATIC=ON
cmake --build build-static
cmake -E chdir build-static ctest --output-on-failure
```

Install the enabled libraries, public headers, CMake package files, and
pkg-config module with:

```sh
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/path/to/prefix
cmake --build build
cmake --install build
```

## Consuming libjuconf-c

### Complete header-only mode

For a complete header-only build, define `JUCONF_IMPLEMENTATION` in exactly one
translation unit before including the umbrella header:

```c
#define JUCONF_IMPLEMENTATION
#include <juconf/juconf.h>
```

Add the source or installed `include` directory to the compiler's include
path and link `json-c`. No `libjuconf` library or installation step is needed.

### Selected header-only modules

Selected modes include only the component headers they use. Define each
implementation macro in exactly one translation unit and include the required
dependency macros:

| Mode | Implementation macros | Public header |
| --- | --- | --- |
| Structural tree | `result`, `schema`, `tree` | `<juconf/tree.h>` |
| Core validation | structural plus `validate` | `<juconf/validate.h>` |
| Editing | structural plus `edit`; no `validate` | `<juconf/edit.h>` |
| Read-only Junos | core validation plus `junos`; no `edit` | `<juconf/junos.h>` |
| Extended Junos | core validation plus `junos` and `junos-extended`; no `edit` | `<juconf/junos-extended.h>` |

Each macro has the form `JUCONF_<MODULE>_IMPLEMENTATION`, for example
`JUCONF_TREE_IMPLEMENTATION`. In selected mode, omit the umbrella header so an
unused optional component's header is not required. Implementations that parse
or serialize JSON still link `json-c`.

### CMake package

An external CMake project can import the installed package:

```cmake
find_package(juconf-c 0.1 CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE juconf::juconf)
```

When the static library was enabled at build and install time,
`juconf::juconf_static` is available as well:

```cmake
target_link_libraries(my_app PRIVATE juconf::juconf_static)
```

A source checkout added as a CMake subdirectory exposes the same in-build
targets without an install step:

```cmake
add_subdirectory(path/to/libjuconf-c)
target_link_libraries(my_app PRIVATE juconf::juconf)
```

### pkg-config

The installed `libjuconf-c` pkg-config module supplies compiler and linker
flags for the shared library:

```sh
cc -std=c99 my_app.c $(pkg-config --cflags --libs libjuconf-c)
```

Use `pkg-config --static --cflags --libs libjuconf-c` when linking the static
library. Set `PKG_CONFIG_PATH` to
`<prefix>/<CMAKE_INSTALL_LIBDIR>/pkgconfig` when the install prefix is not in
pkg-config's default search path.

## Documentation

- [`SPEC.md`](SPEC.md): normative 0.1.0 design and public contract
- [`GLOSSARY.md`](GLOSSARY.md): shared vocabulary
- [`docs/adr/`](docs/adr/): architectural decisions, including
  [shared canonical validity](docs/adr/0005-canonical-configuration-validity-is-shared.md),
  [tree and JSON validation](docs/adr/0006-validate-one-configuration-through-tree-or-json-entry.md),
  [separate versioning](docs/adr/0007-version-structure-separately-from-validation-rules.md),
  [structural operations versus validation](docs/adr/0008-separate-structural-tree-operations-from-validation.md),
  and [section-scoped validation](docs/adr/0009-validate-configuration-by-section.md)
- [`AGENTS.md`](AGENTS.md): repository guidance
- [`docs/agents/`](docs/agents/): issue-tracker and domain-doc conventions
