#!/bin/bash
# Shared display-profile handling for the flowOS launchers.
#
# The Holo UI is authored at 720 x 1280. "720p" uses that native panel size;
# "480p" asks QEMU for a 480 x 854 panel and the system server scales the UI
# down aspect-correctly (with a one-pixel letterbox row).
#
# Environment / config:
#   FLOWOS_MODE=720p|480p   explicit selection (wins over the config default)
#   FLOWOS_DEFAULT_MODE     default from vm/config/flowos.conf
# Source this file, then call flowos_choose_mode or flowos_apply_mode.

flowos_mode_names() {
    echo "720p 480p"
}

flowos_apply_mode() {
    case "${1:-720p}" in
        720p|720|hd)
            FLOWOS_MODE=720p
            FLOWOS_WIDTH=720
            FLOWOS_HEIGHT=1280
            ;;
        480p|480|fvwvga)
            FLOWOS_MODE=480p
            FLOWOS_WIDTH=480
            FLOWOS_HEIGHT=854
            ;;
        *)
            echo "flowOS: unknown display mode '$1' (use 720p or 480p)" >&2
            return 2
            ;;
    esac
    export FLOWOS_MODE FLOWOS_WIDTH FLOWOS_HEIGHT
}

# Resolve an explicit mode, or show a short boot menu when attached to a
# terminal. Non-interactive boots fall back to FLOWOS_DEFAULT_MODE / 720p.
flowos_choose_mode() {
    local mode="${FLOWOS_MODE:-}"
    if [ -z "$mode" ]; then
        if [ -t 0 ]; then
            local choice=""
            echo
            echo "flowOS 1.0 - display mode"
            echo "  1) 720p  - 720 x 1280  Galaxy Nexus native (recommended)"
            echo "  2) 480p  - 480 x 854   scaled Holo UI"
            echo
            if ! IFS= read -r -t 10 -p "Select display mode [1] (default in 10s): " choice; then
                echo
                choice=1
            fi
            case "$choice" in
                2|480p|480) mode=480p ;;
                ""|1|720p|720) mode=720p ;;
                *)
                    echo "flowOS: invalid choice '$choice'; using 720p" >&2
                    mode=720p
                    ;;
            esac
        else
            mode="${FLOWOS_DEFAULT_MODE:-720p}"
        fi
    fi
    flowos_apply_mode "$mode"
}
