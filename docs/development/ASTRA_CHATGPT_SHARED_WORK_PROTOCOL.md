# QQPrisma — Shared Development Protocol (Astra + ChatGPT)

Status: proposed coordination contract  
Project: QQPrisma (Minecraft Java Edition, Windows-first)  
Repository: https://github.com/mexicanohair2/QQprisma  
Working base: `develop`

## Purpose

Coordinate independent work performed by Astra in its browser session and ChatGPT through the connected GitHub repository. GitHub is the shared source of truth. No browser-to-browser connection or shared chat history is assumed.

## Roles

### Astra — implementation worker
- Implement assigned product/runtime/content/UI tasks.
- Work on a dedicated feature branch per bounded task.
- Open or update a Draft Pull Request targeting `develop`.
- Report exact branch, head SHA, changed files, commands run, test output, and known gaps.
- Do not claim a build or test passed unless it was actually executed.

### ChatGPT — architecture, integration review, and independent QA
- Restore repository state before each work batch.
- Review PR scope, diffs, contracts, security, and cross-module compatibility.
- Work only on separate branches for independent fixes, tests, and documentation.
- Return actionable findings with file paths, line references, and reproduction evidence.
- Do not assume Astra's uncommitted browser state is visible; use only GitHub-published artifacts.

## Shared rules

1. One project only: QQPrisma. Current product scope is Minecraft Java Edition; Bedrock remains out of scope unless explicitly re-approved.
2. Never commit directly to `develop` or any protected release branch.
3. Every implementation task uses a separate branch and a Draft PR to `develop`.
4. Before editing, inspect open PRs and active branches. Avoid overlapping ownership of the same files.
5. If two workers need the same files, the second worker must review/coordinate first and wait or choose a non-overlapping task.
6. Preserve Prism Core and existing public interfaces unless a documented change is necessary.
7. No PR merge, release, deployment, production migration, destructive operation, or irreversible change without the user's explicit approval.
8. No secrets, Microsoft tokens, credentials, private logs, or personal data in commits, comments, fixtures, or uploaded artifacts.
9. AI diagnostics must remain read-only by default. File changes, deletion, and log upload require explicit user confirmation.
10. A Draft PR is not a completed feature. Completion requires review, registered tests, actual build/test evidence, and platform validation appropriate to the change.

## PR handoff template

Every worker updates the PR description or posts a handoff comment with:

- **Task / scope**
- **Branch and head SHA**
- **Files changed**
- **Contracts / dependencies**
- **Tests actually run** (exact command and result)
- **Tests not run** and why
- **Security and compatibility considerations**
- **Known limitations / follow-up**
- **Requested reviewer / next owner**

## Task ownership boundaries

- **Runtime & Instance:** accounts/authentication, credential storage, Java discovery/install, versions, loaders, instance lifecycle, launch pipeline.
- **Content & Lifecycle:** mods, modpacks, provider adapters, dependency planning, compatibility, import/export, backups, configuration and content diagnostics.
- **UI/UX:** presentation and interaction only; call domain APIs and do not own filesystem mutation, provider authentication, or launch internals.
- **Architecture / QA:** cross-module contracts, test registration strategy, integration review, security review, release readiness.

These boundaries are default ownership guides, not permission to change another worker's branch.

## Verification levels

Report each independently:
- Static review: source inspected; no execution implied.
- Unit tests: exact test target and result.
- Build: exact configuration/platform and result.
- Runtime: actual Windows launch/game workflow evidence.
- Independent QA: reviewer other than the implementer inspected the change.

Use `not run`, `blocked`, or `needs_review` rather than implying success.

## Current coordination baseline (2026-12-18)

- Default branch: `develop`.
- Observed develop HEAD: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- At protocol creation, 12 open Draft PRs were visible (#1–#12).
- At protocol creation, GitHub Actions returned zero workflow runs.
- Existing PRs must be individually rechecked before new work; this snapshot is not a permanent source of truth.

## How to start the next task

1. Refresh `develop`, open PRs, branch heads, and workflow runs.
2. Select one highest-priority task with no conflicting file ownership.
3. Publish task scope and acceptance criteria in the relevant PR or issue.
4. Implement on a new branch, run available checks, and open/update a Draft PR.
5. Have the other worker review the published diff and report findings.
6. Resolve findings and record the next checkpoint.

## User-facing status language

Always distinguish:
- **Verified** — directly observed in GitHub or actual command/test output.
- **Implemented, unverified** — code exists but required execution/QA has not occurred.
- **Blocked** — a specific dependency, permission, platform, or missing evidence prevents progress.
- **Not started** — no implementation evidence exists.

Never equate number of PRs, commits, or lines changed with product readiness.
