# Separate strict decoding from completeness validation

> _Clarified to reflect the validation boundary accepted in ADR-0008._

Consumers need different validation timing. A validating application must
reject an incomplete input immediately, while an editing application permits
containers and required descendants to be created during editing and checks
required descendants before commit.

Strict JSON decoding and structural schema conformance are always enforced.
Required-descendant validation is exposed as a separate completeness operation.

## Considered Options

- Always require every required descendant during JSON decoding.
- Never check required descendants in the shared library.
- Add consumer-specific strictness flags to decoding.
- Separate strict decoding from an explicit completeness validation operation.

## Consequences

- Duplicate JSON keys, invalid UTF-8, trailing content, unknown fields, wrong
  shapes, wrong storage types, structurally invalid values, invalid map keys,
  and invalid or duplicate list identities are rejected during decoding.
- Requiredness, enum membership, limits, and callbacks are validation rules
  checked by the validation module, not by decoding or tree edits.
- Required descendant presence can be checked when the Consumer chooses.
- A validating Consumer can invoke strict decoding and completeness validation
  together.
- An editing Consumer can invoke completeness validation at commit or another
  final-check point.
- Validation policies do not require per-consumer mode flags in the parser.

