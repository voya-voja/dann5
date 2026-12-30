#!/usr/bin/env bash
# Where the dann5 environment lives, and where this repository is.
# Sourced by every other script in this folder; it sets no options of its
# own, so that sourcing it into an interactive shell is harmless.
#
# DANN5_VENV overrides the location, e.g.
#       export DANN5_VENV=/opt/envs/dann5

# the folder holding this file, following links
_d5_this="${BASH_SOURCE[0]}"
while [ -L "$_d5_this" ]; do
    _d5_dir="$(cd -P "$(dirname "$_d5_this")" && pwd)"
    _d5_this="$(readlink "$_d5_this")"
    case "$_d5_this" in /*) ;; *) _d5_this="$_d5_dir/$_d5_this" ;; esac
done
DANN5_SCRIPTS="$(cd -P "$(dirname "$_d5_this")" && pwd)"
DANN5_ROOT="$(cd -P "$DANN5_SCRIPTS/.." && pwd)"
unset _d5_this _d5_dir

: "${DANN5_VENV:=$HOME/Envs/dann5}"

DANN5_ACTIVATE="$DANN5_VENV/bin/activate"
DANN5_PYTHON="$DANN5_VENV/bin/python"

export DANN5_SCRIPTS DANN5_ROOT DANN5_VENV
