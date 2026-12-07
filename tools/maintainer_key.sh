# maintainer_key.sh - sourced by the build and package scripts: UCMR is built by its maintainer only.
# The build goes on only with the maintainer key: the file UCMR_MAINTAINER_KEY_FILE names (the CI writes it from the
# secret UCMR_MAINTAINER_KEY), or maintainer-tools/maintainer.key in a folder above this repository (the maintainer's own
# tools). tools/maintainer_key.sha256 holds its SHA-256; tools/maintainer_key.cmake does the same for CMake.
# Everyone else changes UCMR through pull requests (CONTRIBUTING.md); the maintainer builds and releases them.
ucmr_require_maintainer_key() {
    local root dir key=${UCMR_MAINTAINER_KEY_FILE:-} want got=
    root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
    if [[ -z $key ]]; then
        dir=$root
        while :; do
            if [[ -f $dir/maintainer-tools/maintainer.key ]]; then key=$dir/maintainer-tools/maintainer.key; break; fi
            [[ $(dirname -- "$dir") == "$dir" ]] && break
            dir=$(dirname -- "$dir")
        done
    fi
    want=$(tr -d ' \r\n' < "$root/tools/maintainer_key.sha256")
    if [[ -n $key && -f $key ]]; then
        if command -v sha256sum > /dev/null 2>&1; then got=$(sha256sum < "$key"); else got=$(shasum -a 256 < "$key"); fi
        got=${got%% *}
    fi
    if [[ $got != "$want" ]]; then
        echo "UCMR is built by its maintainer only: the maintainer key is missing or wrong." >&2
        echo "To change UCMR, send a pull request (see CONTRIBUTING.md); the maintainer builds and releases it." >&2
        exit 1
    fi
}
ucmr_require_maintainer_key
