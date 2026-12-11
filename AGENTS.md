# AGENTS.md: start here

This repository is `libfile`, one of the owner's C libraries. Read `README.md` first.

Five rules for every AI that works here:
1. Never commit to `main`.
2. Never work without a claimed issue.
3. Never write in another AI's working tree.
4. Never print or store a token.
5. While planning mode is on, change only documents.

## Build and test
From the repository's root, `.github/build.sh` builds the library and its test program
into `bin/`, then runs the tests; CI runs the same script
(`.github/workflows/unit-tests.yml`). If a library it depends on is not installed, the
script first installs it system-wide with `sudo` (`.github/install_from_remote.sh`).
