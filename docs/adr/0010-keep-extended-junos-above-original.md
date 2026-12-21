# Keep an optional extended Junos schema above Original Junos

Linux-facing Consumers need configuration fields that Original Junos does not
define, such as a firewall backend and an interface MAC binding. Interface
names cannot serve as stable schema nodes because Linux network-device names
can change across boots.

`libjuconf-c` therefore keeps `<juconf/junos.h>` limited to Original Junos and
provides `<juconf/junos-extended.h>` as an optional derived Configuration
Schema above it. The extended schema composes Original Junos through the same
public fragments available to every Consumer, adds Linux-specific fields only
in its own nodes, reuses the Original Junos Validation Sections, and has its
own schema identifier and Configuration Schema Version.

## Considered Options

- Add Linux-specific options directly to Original Junos.
- Leave the Linux schema local to one Consumer.
- Provide an optional extended schema above an unchanged Original Junos
  schema.

## Consequences

- Original Junos remains usable on its own and continues to reject
  Linux-specific fields.
- Consumers that want the bundled Linux-facing shape can opt in to
  `junos-extended` without changing core or Original Junos behavior.
- Further Consumer customizations compose from the same public fragments
  rather than creating a second tree, parser, validator, or result model.
- Runtime device discovery, MAC-to-device resolution, firewall execution, and
  other host behavior remain outside `libjuconf-c`.
