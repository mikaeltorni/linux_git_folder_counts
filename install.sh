#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ISC_REPO_NAME=linux_git_folder_counts
ISC_REPO_LABEL="Git folder counts"
ISC_LOG_DIR=${ISC_LOG_DIR:-/dev/null}
source "$SCRIPT_DIR/.installer-support/bootstrap.sh"
isc_activate_components
if (( EUID == 0 )) && [[ -n ${SUDO_USER:-} && $SUDO_USER != root ]]; then
    TARGET_USER=$SUDO_USER
    TARGET_HOME=$(getent passwd "$TARGET_USER" | cut -d: -f6)
    RUNTIME_DIR="/run/user/$(id -u "$TARGET_USER")"
    USER_BUS="unix:path=$RUNTIME_DIR/bus"
    DISPLAY_VALUE=${DISPLAY:-:0}
    ISC_RECEIPT_DIR=/dev/null
    isc_load_helpers
fi
source "$SCRIPT_DIR/installer/components.sh"
component_main "$@"
