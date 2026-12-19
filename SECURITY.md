# Security Policy

## Supported Versions

AbyssEngine follows a `yyyy.mm` versioning scheme. Security updates are provided for the latest release only.

| Version | Supported |
|---------|-----------|
| 2026.12 | ✅ Yes |
| < 2026.12 | ❌ No |

## Reporting a Vulnerability

We take security seriously. If you discover a security vulnerability in AbyssEngine, please report it responsibly.

### How to Report

1. **Do not** create a public GitHub issue for security vulnerabilities.
2. Email the maintainer directly at: **security@abyssengine.dev** (or open a private security advisory on GitHub).
3. Include the following in your report:
   - A clear description of the vulnerability
   - Steps to reproduce (including code snippets if applicable)
   - The affected version(s) of AbyssEngine
   - Any potential mitigations or workarounds
   - Your contact information

### What to Expect

- **Acknowledgment:** We will acknowledge receipt of your report within 72 hours.
- **Triage:** We will triage and validate the report within 7 business days.
- **Resolution:** We will provide an estimated timeline for a fix and keep you updated throughout the process.
- **Credit:** Upon request, we will credit you in our security advisories and release notes.

### Scope

In scope:
- AbyssEngine core library (`source/abyss/`)
- Ferrite transpiler (`ferrite/`)
- Memory system, physics, renderer, anticheat subsystems

Out of scope:
- Third-party components (Vulkan SDK, GLFW, GLM, Dear ImGui) — report those to their respective maintainers
- Issues requiring physical access to the developer's machine
- Social engineering or phishing

## Anticheat Hardening

AbyssEngine includes an anticheat subsystem (`include/abyss/anticheat/`) designed to raise the cost of cheating in multiplayer contexts. It is **not** a perfect security boundary and should not be relied upon as the sole anti-cheat mechanism for competitive online games. Recommended hardening layers:

- Server-authoritative validation of all gameplay-critical state
- Input delta clamping and sanity checks (already included)
- Obfuscation of critical globals (already included via `abyss::anticheat::Obfuscated<T>`)
- Periodic integrity checksums of protected values (already included)
- Code-section signature scanning (stubbed — implement per-platform)

## Vulnerability Disclosure Timeline

| Milestone | Target |
|-----------|--------|
| Initial acknowledgment | 72 hours |
| Triage and validation | 7 business days |
| Fix development | 14–30 days (depending on severity) |
| Public disclosure | After fix is released, with reporter credit |

## Contact

- **Email:** security@abyssengine.dev
- **GitHub Security Advisories:** [https://github.com/lightlybyte/AbyssEngine/security/advisories](https://github.com/lightlybyte/AbyssEngine/security/advisories)