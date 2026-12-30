# Code signing policy

Free code signing provided by SignPath.io, certificate by SignPath Foundation.

Official Windows installers for IPhreeqcCOM are built from this repository by
GitHub Actions and, once SignPath Foundation accepts the project, Authenticode
signed before they are published. Windows will show **SignPath Foundation** as
the publisher of those signed files.

## What is signed

Tagged GitHub Releases from `phreeqc-dev/iphreeqccom` submit:

- `IPhreeqcCOM.dll` built from this repository (32-bit and 64-bit)
- `IPhreeqcCOM-<version>-<revision>-win32.msi`
- `IPhreeqcCOM-<version>-<revision>-x64.msi`

The following files may be present in a signed MSI and are not signed with the
project certificate:

- `ZedGraph.dll`, a third-party LGPL library
- Microsoft Visual C++ runtime files from the VC145 merge modules
- documentation files such as `IPhreeqcCOM.chm`

Only artifacts produced by the GitHub Actions distribution workflow on
GitHub-hosted runners are submitted for signing. Locally built binaries are not
signed with the project certificate.

## Team roles

- Committers and reviewers: [scharlton2](https://github.com/scharlton2), [dlparkhurst](https://github.com/dlparkhurst)
- Approvers: [scharlton2](https://github.com/scharlton2)

Each signing request must be approved by an approver before SignPath signs the
release artifacts. Pull requests from people who are not committers are reviewed
before merge.

All committers, reviewers, and approvers must use multi-factor authentication
for GitHub and SignPath.

## Privacy policy

This program will not transfer any information to other networked systems
unless specifically requested by the user or the person installing or operating it.

## Verification

After downloading a release MSI, confirm the Authenticode signature in
PowerShell:

```powershell
Get-AuthenticodeSignature .\IPhreeqcCOM-<version>-<revision>-x64.msi
```

The signer should be SignPath Foundation, and the signature status should be
`Valid`.

Tagged GitHub Release MSIs and `IPhreeqcCOM.chm` also have GitHub
build-provenance attestations. Those records show that the downloaded file was
produced by this repository's GitHub Actions distribution workflow. They do not
replace Authenticode. Verify a downloaded file with the GitHub CLI:

```bash
gh attestation verify IPhreeqcCOM-<version>-<revision>-x64.msi -R phreeqc-dev/iphreeqccom
```
