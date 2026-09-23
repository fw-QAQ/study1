# CodeFix-Agent V1.0 Release Candidate Report

- Candidate decision: `passed`
- Publication decision: `blocked`
- Version: `1.0.0`
- Archive SHA-256: `001432dd1ceeded99fd24e11ca607bb55b24ffe123cc1391f2f4f807f71dec86`

## Acceptance

| Check | Passed |
|---|---|
| stage65_passed | true |
| stage65_non_production_boundary_preserved | true |
| version_matches | true |
| required_inputs_present | true |
| packaged_cli_health_passed | true |
| package_secret_scan_passed | true |
| service_version_matches | true |
| junit_gate_passed | true |
| clean_source_provenance | true |
| model_canary_remains_disabled | true |
| public_distribution_remains_disabled | true |

## Publication Blockers

- explicit_commit_push_tag_release_approval_missing

The release candidate is an auditable build artifact. It is not a Git tag or GitHub Release,
does not authorize model Canary, and is not approved for public distribution while the license
and reviewed clean source revision are unresolved.
