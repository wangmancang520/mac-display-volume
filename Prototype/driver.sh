#!/bin/bash
set -eu
# Run through the adjacent install/restore commands, or sudo this script directly.
[[ $(id -u) == 0 ]] || { echo "需要管理员权限"; exit 1; }
live=/Library/Audio/Plug-Ins/HAL/MacDisplayVolumeAudio.driver
backup=/Library/Audio/DisplayFollow-Original.driver
src="$(cd "$(dirname "$0")" && pwd)/MacDisplayVolumeAudio.driver"
[[ ! -L "$live" && ! -L "$backup" ]] || exit 1
temp=$(mktemp -d /Library/Audio/.displayfollow.XXXXXX)
trap 'rmdir "$temp" 2>/dev/null || true' EXIT
case "${1:-}" in
install)
    [[ -d "$live" && ! -e "$backup" ]] || { echo "缺少原驱动或已有备份，请先检查安装状态"; exit 1; }
    ditto "$src" "$temp/new.driver"
    chown -R root:wheel "$temp/new.driver"
    chmod -R go-w "$temp/new.driver"
    codesign --verify --strict "$temp/new.driver"
    [[ $(/usr/libexec/PlistBuddy -c 'Print CFBundleIdentifier' "$temp/new.driver/Contents/Info.plist") == tech.soit.MacDisplayVolume.AudioServerPlugIn ]]
    mv "$live" "$backup"
    if ! mv "$temp/new.driver" "$live"; then mv "$backup" "$live"; exit 1; fi
    ;;
restore)
    [[ -d "$backup" ]] || { echo "找不到备份"; exit 1; }
    if [[ -d "$live" ]]; then mv "$live" "$temp/test.driver"; fi
    if ! mv "$backup" "$live"; then mv "$temp/test.driver" "$live"; exit 1; fi
    if [[ -d "$temp/test.driver" ]]; then rm -rf "$temp/test.driver"; fi
    ;;
*) exit 2 ;;
esac
/usr/bin/killall coreaudiod
