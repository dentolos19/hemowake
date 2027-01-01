environment := ""

setup:
    blood toolchain install 0.0.30
    blood pkg fetch

start:
    blood run hemowake.main

build:
    blood build hemowake.main --release -o hemowake

# Installs the app for the current user.
install: build
    uv run --script scripts/publishing.py install

# Builds the installers and the archive for this system into `dist/`. The `App Build` workflow releases them.
package: build
    uv run --script scripts/publishing.py package

check:
    blood check && blood lint

test:
    blood test
