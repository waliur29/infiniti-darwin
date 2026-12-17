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
- Update `STATUS.md` and `CHANGELOG.md` with every probe result.
