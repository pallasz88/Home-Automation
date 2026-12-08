#!/bin/sh
set -eu

if [ ! -s coverage/summary.md ]; then
    printf '%s\n' 'Coverage report summary is missing.' >&2
    exit 1
fi
