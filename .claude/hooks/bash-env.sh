# Copyright (c) 2026 Helen Allien Poe. See LICENSE-CONTENT.md.
# Sourced by every bash the agent starts (BASH_ENV in .claude/settings.json).
# A pipeline reports the first failing command, not the last filter: without this,
# `./build.cmd | tail -20 && ./test.cmd` runs the tests after a failed build.
set -o pipefail
