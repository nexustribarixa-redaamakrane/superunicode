# SUSICL4*4* Architecture — Multi-Language, Multi-Environment Variants

**Status:** Architecturally prepared (0.1.0)
**Scope:** SuperUnicode ICU counterpart language/environment variants
**Applies To:** SuperUnicode 0.1.0 forward-looking design
**Last Updated:** 2026-12-13

## Overview

SUSICL4*4* defines 12 implementation variants across 3 language families
and 4 environment profiles. The naming pattern is:

**SUSICL4<L><E>**

where `<L>` is the language family and `<E>` is the environment profile.

## Language Families

| Designator | Language | Description |
|------------|----------|-------------|
| `SUSICL4C` | C | Native C implementation (freestanding C99, zero heap) |
| `SUSICL4J` | Java | Idiomatic Java implementation (JVM, native types) |
| `SUSICL4R` | Rust | Idiomatic Rust implementation (Cargo crate, `no_std` capable) |

## Environment Profiles

| Suffix | Meaning | Constraints |
|--------|---------|-------------|
| (none) | General | No environment-specific restrictions |
| `U` | Userspace | Standard userspace OS services available |
| `K` | Kernel | Kernel execution: no heap, no XML, no filesystem, no blocking |
| `NSU` | Non-SuperUnicode | Operates without requiring the full SuperUnicode ecosystem |

## The 12 Variants

| # | Designator | Language | Environment | Status (0.1.0) |
|---|------------|----------|-------------|----------------|
| 1 | `SUSICL4C` | C | General | Architecturally prepared |
| 2 | `SUSICL4U` | C | Userspace | Architecturally prepared |
| 3 | `SUSICL4K` | C | Kernel | Architecturally prepared |
| 4 | `SUSICL4NSU` | C | Non-SuperUnicode | Architecturally prepared |
| 5 | `SUSICL4J` | Java | General | Architecturally prepared |
| 6 | `SUSICL4J4U` | Java | Userspace | Architecturally prepared |
| 7 | `SUSICL4J4K` | Java | Kernel | Architecturally prepared |
| 8 | `SUSICL4J4NSU` | Java | Non-SuperUnicode | Architecturally prepared |
| 9 | `SUSICL4R` | Rust | General | Architecturally prepared |
| 10 | `SUSICL4R4U` | Rust | Userspace | Architecturally prepared |
| 11 | `SUSICL4R4K` | Rust | Kernel | Architecturally prepared |
| 12 | `SUSICL4R4NSU` | Rust | Non-SuperUnicode | Architecturally prepared |

## Environment Meanings

### U — Userspace
Full userspace operating system services are available. Standard library
allocations, file I/O, and networking may be used where appropriate,
though the core SUSICL algorithms remain zero-allocation.

### K — Kernel
Kernel execution environment. Must respect:
- No uncontrolled heap allocation (pre-allocated or stack-only)
- No runtime XML parsing (all data must be pre-compiled/immutable)
- No filesystem dependencies
- No blocking operations
- No incompatible OS runtime facilities

### NSU — Non-SuperUnicode
Operates without requiring the complete SuperUnicode ecosystem. Provides
adapters for external character representations, locale data, and encoding
interfaces. Components that depend on unavailable SuperUnicode subsystems
must degrade gracefully or be explicitly excluded.

## Shared Architecture

All variants share:
- Specifications (this document and domain specifications)
- Algorithms where appropriate
- Generated Unicode data (tables generated once, shared read-only)
- Test vectors (same normalization/collation/bidi test data)
- Conformance expectations (same pass/fail criteria)

Language-specific implementations and environment adapters are used as
necessary to avoid unnecessary duplicated codebases.

## C Variants — `SUSICL4C` / `SUSICL4U` / `SUSICL4K` / `SUSICL4NSU`

The C family is the reference implementation. `SUSICL4C` is the general
freestanding C99 library (this release's `libsustdic.a` / `libstdic.a`).
Environment-specific headers and build targets adapt it for userspace,
kernel, and non-SuperUnicode deployment.

## Java Variants — `SUSICL4J` / `SUSICL4J4U` / `SUSICL4J4K` / `SUSICL4J4NSU`

Idiomatic Java APIs with native Java types, package organization, and
build integration (Maven/Gradle). Not mere JNI bindings over the C
library; genuine Java implementations of the algorithms.

## Rust Variants — `SUSICL4R` / `SUSICL4R4U` / `SUSICL4R4K` / `SUSICL4R4NSU`

Idiomatic Rust crates with modules, types, and error handling (`Result`),
Cargo integration. `no_std`-capable for kernel targets. Genuine Rust
implementations, not FFI wrappers.

## Status

All 12 variants are **architecturally prepared** in SuperUnicode 0.1.0.
None are fully implemented in this release. The C reference implementation
(`libsustdic.a`) provides the algorithmic foundation that language and
environment variants will build upon.
