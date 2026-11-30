#!/usr/bin/env bash
set -euo pipefail

# All destinations are inside the devcontainer's persistent tool volume.
tool_dir=/opt/fpga
repo_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
vendor_dir="$repo_dir/tooling"
quartus_installer=QuartusLiteSetup-25.1std.0.1129-linux.run
cyclone_package=cyclone-25.1std.0.1129.qdz

shopt -s nullglob
supra_archives=("$vendor_dir"/Supra-*-all.tar.gz)
if [[ ! -f "$vendor_dir/$quartus_installer" || ! -f "$vendor_dir/$cyclone_package" ]] || (( ${#supra_archives[@]} != 1 )); then
    echo "Skipping optional FPGA tool installation. To enable RTL builds, add these three files to $vendor_dir:" >&2
    printf '  %s\n' "$quartus_installer" "$cyclone_package" 'Supra-<version>-all.tar.gz (exactly one archive)' >&2
    echo 'Then rerun bash .devcontainer/setup-fpga.sh inside the container.' >&2
    exit 0
fi

mkdir -p "$tool_dir"
supra_archive="${supra_archives[0]}"
supra_hash="$(sha256sum "$supra_archive" | cut -d ' ' -f 1)"
echo "Supra archive SHA-256 (locally calculated; no vendor checksum available): $supra_hash"

work_dir="$(mktemp -d "$tool_dir/.setup-XXXXXX")"
trap 'rm -rf -- "$work_dir"' EXIT

# Check whether this archive is already installed before replacing it.
if [[ ! -f "$tool_dir/supra/.archive-sha256" ]] || \
   [[ $(cat "$tool_dir/supra/.archive-sha256") != "$supra_hash" ]] || \
   [[ ! -x "$tool_dir/supra/bin/af" ]]; then
    python3 "$repo_dir/.devcontainer/extract-supra.py" "$supra_archive" "$work_dir/supra"
    printf '%s\n' "$supra_hash" > "$work_dir/supra/.archive-sha256"
    if [[ -e "$tool_dir/supra" ]]; then
        echo 'Supra archive differs from the installed copy; keeping the previous installation as supra.previous.'
        if [[ -e "$tool_dir/supra.previous" ]]; then
            echo 'Move /opt/fpga/supra.previous aside before replacing Supra again.' >&2
            exit 1
        fi
        mv "$tool_dir/supra" "$tool_dir/supra.previous"
    fi
    mv "$work_dir/supra" "$tool_dir/supra"
else
    echo 'Supra archive is already installed.'
fi

if [[ ! -x "$tool_dir/quartus/quartus/bin/quartus_sh" ]]; then
    # Copy inputs so setup never chmods or changes files in the workspace.
    cp "$vendor_dir/$quartus_installer" "$work_dir/$quartus_installer"
    ln -s "$vendor_dir/$cyclone_package" "$work_dir/$cyclone_package"
    chmod u+x "$work_dir/$quartus_installer"
    "$work_dir/$quartus_installer" \
        --mode unattended --unattendedmodeui none --accept_eula 1 \
        --installdir "$tool_dir/quartus" \
        --disable-components quartus_help,arria_lite,cyclone10lp,cyclonev,max,max10,riscfree,questa_fse,questa_fe,quartus_update
fi

printf '%s  %s\n' "$supra_hash" "$(basename -- "$supra_archive")" > "$tool_dir/supra-archive.sha256"
echo 'FPGA tools installed.'
