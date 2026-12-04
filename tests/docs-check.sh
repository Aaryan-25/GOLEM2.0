#!/bin/sh
# The guides (recipe/docs/) are all there and work (the Council, 4 Dec): see tests/docs-check.py.
cd "$(dirname "$0")/.." && exec python3 tests/docs-check.py
