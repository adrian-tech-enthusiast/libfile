# AGENTS.md: start here

This repository is `libfile`, one of the owner's C libraries. Read `README.md` first.

Five rules for every AI that works here:
1. Never commit to `main`.
2. Never work without a claimed issue.
3. Never write in another AI's working tree.
4. Never print or store a token.
5. While planning mode is on, change only documents.

## Build and test
From any folder, `.github/build.sh` builds the library and its test program into
`bin/`, then runs the tests. `.github/build.sh sanitizers`, `valgrind` and `analyzer`
run the other checks. CI runs all four (`.github/workflows/unit-tests.yml`).

The scripts are shared by the C libraries and come from
[c-library-ci](https://github.com/adrian-tech-enthusiast/c-library-ci), at the commit `build.sh`
names. `.github/library.conf` holds what is particular to this library.
