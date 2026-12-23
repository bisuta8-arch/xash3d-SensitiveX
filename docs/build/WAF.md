# Waf Build Tool

## Selected version

SensitiveX currently targets **Waf 2.1.9** as its initial build-system baseline.

- Official project site: https://waf.io/
- Official download page: https://waf.io/
- Official source repository: https://gitlab.com/ita1024/waf
- Version reference: https://waf.io/apidocs/Context.html
- License: BSD, as stated by the official Waf project.

## Distribution policy

The Waf launcher is intentionally not vendored yet. Before adding it to this repository:

1. Download the 2.1.9 executable or source archive from the official Waf site.
2. Verify the published signature using the verification instructions from the official site.
3. Preserve the upstream license and required notices.
4. Record the exact artifact, version, and verification result in this document.

Do not substitute an unverified mirror, unrelated GitHub fork, or a different Waf version without reviewing and documenting the change.

## SensitiveX build scope

SensitiveX uses Waf only as its project build orchestrator. The project keeps its own small wscript; it does not copy the Xash3D FWGS build graph.

The initial build checks C++20 compiler support, builds the independent Foundation static library, and builds a small standalone smoke-test program. No renderer, window system, Android layer, or Xash3D runtime is required at this stage.

## Current status

- [x] Select initial Waf version: 2.1.9.
- [x] Record official source and BSD license policy.
- [ ] Add and verify the official Waf launcher.
- [ ] Run configure and build on Windows.
- [ ] Run configure and build on Linux.
