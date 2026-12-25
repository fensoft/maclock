#!/bin/sh
set -eu
exec python3 "$(dirname "$0")/check_control_panel.py" "$@"
