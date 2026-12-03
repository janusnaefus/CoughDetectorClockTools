#!/bin/sh
set -eu
cd -- "$(dirname -- "$0")"
chmod u+x ./detector-update-linux-x86_64
exec ./detector-update-linux-x86_64 "$@"
