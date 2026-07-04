# Project overview

## Mission

`link` is a lightweight, secure remote communication tool for personal
infrastructure. It is being built to connect a small set of personally
owned machines — a laptop, a Raspberry Pi, a couple of Linux servers, a
NAS — with a smaller, more modern, more auditable codebase than a full
SSH implementation.

`link` is explicitly **not** an SSH replacement. It does not aim for
protocol compatibility, RFC-standard status, or broad third-party
adoption. It aims to be well-engineered enough that its author trusts it
for daily use, and clean enough that it could later be shared as an
open-source utility if it earns that.

## Non-goals

These are deliberate exclusions, not oversights:

- **Not a drop-in SSH replacement.** No SFTP compatibility, no
  SSH-agent protocol, no interoperability with existing SSH
  infrastructure.
- **Not Windows-supported.** POSIX only, Linux-first, macOS-compatible.
- **Not a general-purpose framework.** No plugin system, no scripting
  layer, no attempt to be everything to everyone.
- **Not cryptographically novel.** No custom ciphers, no custom hash
  functions, no "we rolled our own crypto" anywhere in the codebase.

## Who this is for

Right now: one person, running a handful of personal machines. The
design targets low-end hardware (Raspberry Pi class devices) explicitly,
which shapes several decisions documented in `docs/DECISIONS.md` —
small buffers, no heavyweight dependencies, careful memory use.

If the project matures to the point of a stable protocol and a security
review, it may be published as open source. Until then, every design
decision optimizes for correctness and auditability by a single
maintainer, not for onboarding contributors.

## Relationship to other documents

- `docs/PLAN.md` — the roadmap from today's state to v1.0.
- `docs/ARCHITECTURE.md` — how the codebase is layered and why.
- `docs/PROTOCOL.md` — the wire protocol design (not yet implemented).
- `docs/SECURITY.md` — current security posture and threat model.
- `docs/API.md` — the internal C API surface between layers.
- `docs/DECISIONS.md` — ADR-style log of specific design decisions.
- `docs/STYLE_GUIDE.md` — coding conventions enforced in this codebase.
