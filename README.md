# IPhreeqcCOM

IPhreeqcCOM is the Windows COM server for
[IPhreeqc](https://github.com/phreeqc-dev/iphreeqc), a library built on the
USGS geochemical model [PHREEQC](https://www.usgs.gov/software/phreeqc-version-3).
It lets Excel, VBScript, PowerShell, Python, and other COM clients run PHREEQC
calculations.

This repository contains the COM wrapper, Windows installer sources, examples,
and documentation for IPhreeqcCOM.

## Download

Official Windows installers are published on the
[GitHub Releases](https://github.com/phreeqc-dev/iphreeqccom/releases) page
and on the [USGS PHREEQC software page](https://www.usgs.gov/software/phreeqc-version-3).
Tagged GitHub Release installers are the artifacts submitted for Authenticode
signing. Free code signing provided by SignPath.io, certificate by SignPath Foundation.

Each release provides:

- `IPhreeqcCOM-<version>-<revision>-win32.msi`
- `IPhreeqcCOM-<version>-<revision>-x64.msi`
- `IPhreeqcCOM.chm`

Tagged GitHub Release MSIs and `IPhreeqcCOM.chm` include GitHub
build-provenance attestations. After download, verify a file with:

```bash
gh attestation verify IPhreeqcCOM-<version>-<revision>-x64.msi -R phreeqc-dev/iphreeqccom
```

On 64-bit Windows, install both the 32-bit and 64-bit packages so 32-bit and
64-bit COM clients can both load IPhreeqcCOM.

## Install

1. Download the MSI files for the current release.
2. Double-click each MSI and follow the installer prompts.
3. The default install location is under `C:\Program Files\USGS\` or
   `C:\Program Files (x86)\USGS\`.

After installation, COM clients can create `IPhreeqcCOM.Object`. Examples are
installed with the package under the `examples` directory. Additional usage
notes are in [`phreeqc3-doc/README.IPhreeqc.TXT`](phreeqc3-doc/README.IPhreeqc.TXT).

## Uninstall

IPhreeqcCOM is a standard Windows Installer package and can be removed without
leaving the COM registration behind.

1. Open **Settings > Apps > Installed apps** (or **Control Panel > Programs and Features**).
2. Uninstall **IPhreeqcCOM** and, if present, **IPhreeqcCOM x64**.
3. Confirm that the corresponding folders under `USGS` are removed.

You can also uninstall from an elevated command prompt:

```bat
msiexec /x IPhreeqcCOM-<version>-<revision>-win32.msi
msiexec /x IPhreeqcCOM-<version>-<revision>-x64.msi
```

## Build

GitHub Actions builds the COM DLLs, help file, and MSI installers:

- [`.github/workflows/ci.yml`](.github/workflows/ci.yml) builds and smoke-tests the COM server.
- [`.github/workflows/dist.yml`](.github/workflows/dist.yml) builds the Windows installers on GitHub-hosted runners and publishes tagged releases.

Local Windows builds need Visual Studio 2026, WiX Toolset 3.14, HTML Help Workshop, and Python.

## Code signing policy

See [CODE_SIGNING_POLICY.md](CODE_SIGNING_POLICY.md).

Free code signing provided by SignPath.io, certificate by SignPath Foundation.

## Privacy

This program will not transfer any information to other networked systems
unless specifically requested by the user or the person installing or operating it.

## License

USGS-authored IPhreeqcCOM sources are released under [The Unlicense](LICENSE.md).
See also the USGS [User Rights Notice](phreeqc3-doc/NOTICE.TXT).
