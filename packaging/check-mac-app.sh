#!/bin/bash
# Checks that the portable Mac version starts: unzips build/macos/K-MIDI-<version>-mac.zip somewhere else, opens a template
# with it, and waits for its window. Run packaging/make-mac-portable.sh first.
#
# It says nothing about VoiceOver: see testing.md.

set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"
pid=""
trap '[ -z "$pid" ] || kill "$pid" 2>/dev/null || true; rm -rf "$work"' EXIT

ditto -x -k "$root"/build/macos/K-MIDI-*-mac.zip "$work"
codesign --verify --deep --strict "$work/K-MIDI.app"

# Prints the sizes of a program's ordinary windows
cat > "$work/windows.swift" <<'SWIFT'
import CoreGraphics
import Foundation
let pid = Int(CommandLine.arguments[1])!
let all = CGWindowListCopyWindowInfo([.optionOnScreenOnly], kCGNullWindowID) as? [[String: Any]] ?? []
for window in all where window[kCGWindowOwnerPID as String] as? Int == pid && window[kCGWindowLayer as String] as? Int == 0 {
    let bounds = window[kCGWindowBounds as String] as? [String: Double] ?? [:]
    print("\(Int(bounds["Width"] ?? 0)) by \(Int(bounds["Height"] ?? 0))")
}
SWIFT
swiftc -o "$work/windows" "$work/windows.swift"

check() {  # check <architecture>
    echo "== Start the app ($1)"
    arch "-$1" "$work/K-MIDI.app/Contents/MacOS/K-MIDI" "$root/templates/Moog Voyager.kmt" > "$work/output.txt" 2>&1 &
    pid=$!
    local found=""
    for _ in $(seq 1 60); do
        kill -0 "$pid" 2>/dev/null || break
        found="$("$work/windows" "$pid")"
        [ -z "$found" ] || break
        sleep 1
    done
    sleep 3  # long enough for a fault just after the window appears
    if [ -z "$found" ] || ! kill -0 "$pid" 2>/dev/null; then
        echo "K-MIDI didn't start, or stopped again. It printed:" >&2
        cat "$work/output.txt" >&2
        exit 1
    fi
    echo "It is running. Its windows: $found"
    kill "$pid"
    wait "$pid" 2>/dev/null || true
    pid=""
}

check arm64
if arch -x86_64 /usr/bin/true 2>/dev/null; then
    check x86_64
else
    echo "(Intel version not started: this Mac can't run Intel programs)"
fi
