#!/usr/bin/env fish

set -l root (realpath (dirname (status filename))/..)

begin
    for file in (find "$root/src" -type f \( -name '*.cpp' -o -name '*.hpp' \) | sort)
        printf '\n===== %s =====\n' (string replace "$root/" '' "$file")
        cat "$file"
    end
end > "$root/stuff.txt"

echo "Wrote $root/stuff.txt"
