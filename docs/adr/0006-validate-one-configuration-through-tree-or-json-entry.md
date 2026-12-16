# Validate one configuration without shell or target concerns

The configurator and translator need the same answer about whether a
configuration is valid, but they encounter that configuration at different
points. The configurator already holds an editable tree, while the translator
can begin with JSON and needs the decoded configuration afterward. Coupling
validation to edit transactions or target capabilities would make it unusable
for one of them.

`libjuconf-c` therefore exposes validation over one configuration. The primary
operation validates an existing Configuration Tree. A second entry accepts
JSON, performs strict decoding, validates the resulting tree, and returns that
tree on success so a caller need not decode it again. Validation checks
completeness and reusable domain rules, follows an explicit deterministic
order, and returns the first failure with its path and message. Decoding
failures retain their specific statuses, while incomplete or semantically
invalid configurations report a validation failure.

## Considered Options

- Attach shared validation to the shell's edit, commit, and recovery stages.
- Have consumers validate JSON and translate or store it without using a
  shared typed tree.
- Validate an existing tree directly and offer a combined JSON entry that
  returns the validated tree.

## Consequences

- Shell state, previous values, and committed configurations are outside the
  shared validator.
- Translator capabilities such as unsupported match or action types are
  checked after configuration validity and produce their own result.
- A JSON consumer that only needs a verdict may discard the returned tree; a
  translator can use it directly.
- Configuration structure and domain callbacks are shared without coupling
  consumers to a particular JSON envelope or persistence format.
