#!/bin/bash
set -euo pipefail

bcapacity_file="/sys/class/power_supply/BAT0/capacity"
bstatus_file="/sys/class/power_supply/BAT0/status"
[[ -r "$bcapacity_file" && -r "$bstatus_file" ]] || exit 0

bcapacity="$(<"$bcapacity_file")"
bstatus="$(<"$bstatus_file")"

install_dir="$HOME/.local/bin/lobotomy-trumpets"
executable="$install_dir/lobotomy-trumpet"
assets_dir="$install_dir/assets"
state_file="${XDG_RUNTIME_DIR:-/tmp}/lobotomy-trumpets.level"

if [[ "$bstatus" != "Discharging" ]]; then
    rm -f "$state_file"
    systemctl --user stop "lobotomy-trumpet-alert.service" 2>/dev/null || true
    exit 0
fi

last_level=0
[[ -r "$state_file" ]] && last_level="$(<"$state_file")"

level=0
if (( $bcapacity <= 5 )); then
    level=3
elif (( $bcapacity <= 10 )); then
    level=2
elif (( $bcapacity <= 20 )); then
    level=1
fi

if (( $level > $last_level )); then
    printf "%s" "$level" > "$state_file"
    systemctl --user stop "lobotomy-trumpet-alert.service" 2>/dev/null || true
    systemd-run --user --collect --unit="lobotomy-trumpet-alert" \
        "$executable" "$level" "$assets_dir"
fi
