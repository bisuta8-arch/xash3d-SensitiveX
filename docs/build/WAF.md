# Waf Build Tool

## Selected version

SensitiveX pins **Waf 2.1.9** as its initial build-system baseline.

- Official project/download page: https://waf.io/
- Official signed executable: https://waf.io/waf-2.1.9
- Official source repository: https://gitlab.com/ita1024/waf
- Official executable signature verifier: https://gitlab.com/ita1024/waf/-/raw/master/utils/verify-sig.py
- Official project public key: https://gitlab.com/ita1024/waf/-/raw/master/utils/pubkey.asc
- License: BSD for Waf source code, as stated by the official project.

The public key published from the official Waf download page has this primary-key fingerprint:

`8C7E B2F9 3B0C 45F5 732F E5D1 1BAC 571D CD77 2295`

Always compare the fingerprint when importing the key; do not trust a key merely because it was downloaded.

## Verification procedure

The official Waf page documents verification of the embedded signature in the executable:

```sh
curl -fL https://waf.io/waf-2.1.9 -o waf
curl -fL https://gitlab.com/ita1024/waf/-/raw/master/utils/verify-sig.py -o verify-sig.py
curl -fL https://gitlab.com/ita1024/waf/-/raw/master/utils/pubkey.asc -o waf-pubkey.asc

gpg --import waf-pubkey.asc
gpg --fingerprint "Waf Project"
python3 verify-sig.py waf
```

The fingerprint printed by GPG must match the fingerprint above. The verification script extracts the embedded detached signature and invokes GPG to verify it.

Do not add the executable to this repository until signature verification succeeds in a trusted local environment. Record the verification date and result when it is completed.

## Distribution policy

The Waf launcher is intentionally not vendored yet. Before adding it to this repository:

1. Download the exact 2.1.9 executable from the official Waf site.
2. Verify its embedded signature using the official verifier and the independently checked public-key fingerprint above.
3. Preserve the upstream license and required notices.
4. Record the exact artifact, version, and verification result in this document.

Do not substitute an unverified mirror, unrelated GitHub fork, or a different Waf version without reviewing and documenting the change.

## SensitiveX build scope

SensitiveX uses Waf only as its project build orchestrator. The project keeps its own small `wscript`; it does not copy the Xash3D FWGS build graph.

The initial build checks C++20 compiler support, builds the independent Foundation static library, and builds a small standalone smoke-test program. No renderer, window system, Android layer, or Xash3D runtime is required at this stage.

## Current status

- [x] Select initial Waf version: 2.1.9.
- [x] Record official source, license policy, and verification procedure.
- [x] Record the official public-key fingerprint.
- [ ] Download and verify the official Waf launcher in a trusted local environment.
- [ ] Add the verified launcher to the repository.
- [ ] Run configure and build on Windows.
- [ ] Run configure and build on Linux.
