# Contributing

- Fork the repo, branch from `main`, open a PR with a clear summary.
- Evidence rule: claim progress only from build logs, device logs,
  photos or video. Mark unproven behavior as unknown.
- Never commit firmware, IPSW/system images, private packages,
  binaries (loader/FD/boot images), tokens, credentials, personal
  files or probe logs.
- Keep device/board config separate from generic launcher code.
- Boot-test packages: one consolidated package in a fresh folder,
  all fixes together, SHA256SUMS verified after zip extraction,
  script dry-checked. RAM-only unless explicitly approved otherwise.
- Update `STATUS.md`, `CHANGELOG.md` and `README.md` (usage,
  proven state, warnings) with every probe result; report
  each version as problem found + fix made.
- No auto reboot at the end of probe scripts (owner
  instruction, 2026-12-18); recovery is Power force-restart.
- Repository cleanup is part of **every** update: audit the full
  file tree in the same push and remove duplicate, stale or
  superseded files (old probe doc folders, temporary/unused
  files, build artifacts). Keep README/STATUS/CHANGELOG/
  CONTRIBUTING, needed source, build scripts, CI, templates,
  board config and the current probe docs. When in doubt, keep
  the file; never break README/STATUS links. Verify the tree
  with a read-back after pushing.
