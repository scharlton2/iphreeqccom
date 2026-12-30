# SignPath Foundation setup

This is the maintainer checklist for free Authenticode signing of official
IPhreeqcCOM installers. Repository files required by SignPath Foundation are
already in place: [LICENSE.md](../LICENSE.md), [README.md](../README.md), and
[CODE_SIGNING_POLICY.md](../CODE_SIGNING_POLICY.md).

## Apply

1. Enable multi-factor authentication on GitHub for every committer, reviewer,
   and approver.
2. Confirm the official repository `https://github.com/phreeqc-dev/iphreeqccom`
   builds tagged releases with [`.github/workflows/dist.yml`](../.github/workflows/dist.yml)
   on GitHub-hosted runners.
3. Apply at <https://signpath.org/apply.html> only after this branch is on
   official `master`, so the homepage, license, and code signing policy are
   visible. Suggested answers:

   | Field | Value |
   | --- | --- |
   | Project Name | IPhreeqcCOM |
   | Repository URL | `https://github.com/phreeqc-dev/iphreeqccom` |
   | Homepage URL | `https://github.com/phreeqc-dev/iphreeqccom` |
   | Download URL | `https://github.com/phreeqc-dev/iphreeqccom/releases` |
   | Privacy Policy URL | `https://github.com/phreeqc-dev/iphreeqccom/blob/master/CODE_SIGNING_POLICY.md` |
   | Wikipedia URL | `https://en.wikipedia.org/wiki/Geochemical_modeling` |
   | Tagline | Windows COM server for the USGS PHREEQC geochemical model |
   | Category | Science / Education, or the closest available option |
   | Description | IPhreeqcCOM is the Windows COM interface to IPhreeqc, a USGS library based on PHREEQC. It lets Excel, Python, MATLAB, and other COM clients run aqueous geochemical calculations. Official builds are 32-bit and 64-bit MSI installers produced by GitHub Actions. |
   | Reputation | USGS PHREEQC is long-running public scientific software. IPhreeqcCOM is documented in Charlton and Parkhurst, 2011, Computers & Geosciences, https://doi.org/10.1016/j.cageo.2011.02.005, and is distributed from https://www.usgs.gov/software/phreeqc-version-3. |
   | Maintainer Type | Government / research, or the closest available option |
   | Build System | GitHub Actions |
   | First / Last Name / Email | The maintainer who will own the SignPath account |

   License evidence is [LICENSE.md](../LICENSE.md) (The Unlicense) plus
   third-party notices. SignPath Foundation decides whether to accept the project.

## After approval

1. Create a SignPath organization/project for `phreeqc-dev/iphreeqccom`.
2. Install the SignPath GitHub App on that repository.
3. Link the GitHub.com trusted build system to the project.
4. Create a signing policy such as `release-signing` that requires manual approval.
5. Add an artifact configuration from
   [`docs/signpath-artifact-configuration.xml`](signpath-artifact-configuration.xml).
   After the first unsigned MSI build, upload a sample installer and confirm
   SignPath finds `IPhreeqcCOM.dll` and does not try to sign `ZedGraph.dll` or
   Microsoft CRT files.
6. In GitHub **Settings > Secrets and variables > Actions**:
   - Secret: `SIGNPATH_API_TOKEN`
   - Variables:
     - `SIGNPATH_ORGANIZATION_ID`
     - `SIGNPATH_PROJECT_SLUG`
     - `SIGNPATH_SIGNING_POLICY_SLUG` (for example `release-signing`)
     - `SIGNPATH_ARTIFACT_CONFIGURATION_SLUG`

Do not store a PFX or private key in GitHub. SignPath keeps the signing key on
its HSM.

## Release flow

Pull-request and branch distribution builds stay unsigned.

When `SIGNPATH_ORGANIZATION_ID` is set, a tagged `v*` release:

1. Builds unsigned MSIs.
2. Uploads those MSIs as a GitHub Actions artifact.
3. Submits a SignPath signing request and waits for approval.
4. Verifies Authenticode signatures on the MSIs and nested `IPhreeqcCOM.dll`.
5. Writes SHA-256 checksums for the signed MSIs and `IPhreeqcCOM.chm`.
6. Generates GitHub build-provenance attestations for those published files.
7. Publishes only the signed installers.

Approve the signing request in the SignPath UI while the workflow is waiting.
