# Security

## Current status

**`link` currently provides no confidentiality, integrity, or
authentication.** Traffic is plaintext TCP. Any party able to observe or
intercept the connection can read or modify it undetected.

`link` in its current state must not be exposed to any network you do
not fully trust, including the open internet, shared Wi-Fi, or any
network with untrusted devices on it. It is safe today only on a link
you already trust for other reasons (e.g. a wired connection between two
machines you own, or an existing VPN/tunnel you trust independently).

This status will change as `docs/PLAN.md` Phases 5 and 6 (encryption,
authentication) are completed, and this document will be updated
alongside that work — not after it.

## Threat model

### In scope (what `link` is being built to resist, once Phases 5–6 land)

- **Passive network eavesdropping** — an attacker who can observe
  traffic between client and server but not modify it. Mitigated by
  encryption (Phase 5).
- **Active network tampering** — an attacker who can modify, inject, or
  replay packets in transit. Mitigated by authenticated encryption
  (AEAD) and protocol-level replay resistance (Phase 5).
- **Unauthorized connection attempts** — a party who can reach the
  `linkd` port but should not be able to open a session. Mitigated by
  public-key authentication (Phase 6).
- **Malformed or malicious frames from an already-connected peer** — a
  peer that has passed earlier handshake stages but sends invalid,
  oversized, or adversarial frame data, whether due to a bug or malice.
  Mitigated by strict frame validation (length bounds, type checking)
  designed into the protocol layer (Phase 3) and by fuzz testing before
  v1.0 (Phase 9).

### Explicitly out of scope

- **Compromise of an endpoint itself.** If the client or server machine
  is already compromised (malware, physical access, compromised OS),
  `link` cannot protect the session running on it. This is true of
  essentially all remote-access tools, including SSH.
- **Denial of service via network flooding.** `link` is not designed to
  resist a determined DoS attacker with more bandwidth than the target
  link. Basic resource limits (connection caps, frame size limits) are
  in scope; surviving a volumetric attack is not.
- **Side-channel attacks against the underlying cryptographic library**
  (timing attacks, cache attacks, etc.). This is the responsibility of
  whichever established library is chosen (Phase 5) and is explicitly
  not something this project attempts to defend against at the
  application level.
- **Physical security** of either endpoint.

## Design principles

1. **Never invent cryptography.** No custom ciphers, no custom hash
   functions, no "simplified" reimplementations of standard primitives.
   See ADR-003 in `docs/DECISIONS.md`.
2. **Fail closed, fail loud.** A version mismatch, an auth failure, a
   malformed frame — all of these should terminate the connection and
   log clearly, never silently degrade to a less-secure mode or attempt
   to "be helpful" by guessing intent.
3. **No stage-skipping.** The protocol's lifecycle (version negotiation
   → encryption → authentication → channels, see `docs/PROTOCOL.md`) has
   no path that reaches channels without passing through authentication,
   and no path that reaches authentication without an established
   encrypted transport. This ordering is itself a security property, not
   just a design convenience.
4. **Minimize trusted code.** Cryptographic operations happen inside a
   single `link/crypto` module (planned, Phase 5) wrapping an established
   library. The rest of the codebase never touches raw key material or
   implements cryptographic logic directly — it calls into `link/crypto`
   and nothing else needs to be reviewed with the same intensity.
5. **Default to the safer option when a choice exists.** Where a
   cryptographic library offers multiple algorithm choices, prefer the
   one the library's own documentation recommends as a default, not the
   one with the best benchmark numbers.

## Cryptography plan (Phase 5)

Not yet implemented. Current leading candidates, to be finalized when
Phase 5 begins:

- **libsodium** — primary candidate. Small, audited, opinionated API
  that makes unsafe misuse difficult (e.g. it doesn't expose raw AES
  primitives for developers to misuse; it exposes complete, safe
  constructions like `crypto_box` and `crypto_secretbox`). Fits the
  project's "small, predictable, hard to misuse" philosophy well.
- **OpenSSL (EVP interface)** — fallback if a specific requirement
  (e.g. a specific curve or cipher mode libsodium doesn't expose) isn't
  met by libsodium. More flexible, correspondingly larger API surface
  and larger attack surface if misused.

Whichever is chosen, it is wrapped behind a `link/crypto` interface (see
`docs/API.md`) so the rest of the codebase depends on `link`'s own
function names, not the underlying library's, keeping a future library
swap contained to one module.

Expected primitives (subject to the library evaluation above):
- **Key exchange:** an authenticated Diffie-Hellman construction
  (e.g. X25519, if libsodium is chosen) run once per connection during
  the handshake stage.
- **Transport encryption:** an AEAD cipher (e.g. ChaCha20-Poly1305 or
  AES-256-GCM) applied per-frame, providing both confidentiality and
  integrity in one operation — no separate MAC step to forget.
- **Replay resistance:** a monotonically increasing per-direction
  sequence number, included in the AEAD's associated data so a replayed
  frame fails authentication rather than being silently accepted.

## Authentication plan (Phase 6)

Not yet implemented. Expected model: public-key authentication,
conceptually similar to SSH's, but scoped down for the personal-
infrastructure use case:

- **Server identity:** the client pins the server's public key on first
  connect (trust-on-first-use, like SSH's `known_hosts`), with a warning
  and refusal to connect if the key changes without the user's explicit
  approval.
- **Client identity:** the server holds a list of authorized client
  public keys (like SSH's `authorized_keys`), and rejects connections
  from any key not on that list.
- **No password authentication.** Given the personal-infrastructure
  scope, there is no requirement to support password-based login, and
  supporting it would only add attack surface (credential stuffing,
  weak-password risk) without a corresponding benefit.

## Reporting a vulnerability

This project does not yet have a public release or a dedicated security
contact process. Until it does, treat any security-relevant finding as
something to raise directly with the maintainer rather than filing
publicly, given the project's current single-maintainer, pre-release
status (see `docs/PROJECT.md`).
