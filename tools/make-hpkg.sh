#!/bin/sh
# Builds the Haiku package that a user can open from the browser to install
# Inkwell: inkwell-VERSION-1-x86_64.hpkg on 64-bit Haiku, and
# inkwell_x86-VERSION-1-x86_gcc2.hpkg on 32-bit Haiku. Run it on Haiku, from
# any folder. The package is written to packaging/ and attached to a GitHub
# release. tools/cross-hpkg.sh runs it on Linux to build both.
set -e

# 32-bit Haiku compiles C++11 only with its second compiler, for x86.
if [ "$(getarch)" = x86_gcc2 ]; then
	exec setarch x86 sh "$0" "$@"
fi

root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"

major=$(sed -n 's/^[[:space:]]*major[[:space:]]*=[[:space:]]*\([0-9]*\),/\1/p' Inkwell.rdef)
middle=$(sed -n 's/^[[:space:]]*middle[[:space:]]*=[[:space:]]*\([0-9]*\),/\1/p' Inkwell.rdef)
minor=$(sed -n 's/^[[:space:]]*minor[[:space:]]*=[[:space:]]*\([0-9]*\),/\1/p' Inkwell.rdef)
version="$major.$middle.$minor"
revision=1
arch=$(getarch)
primary=$(getarch -p)
# A package for the second compiler is named after it, as in HaikuPorts.
suffix=
[ "$arch" = "$primary" ] || suffix="_$arch"
name="inkwell$suffix"

make OBJ_DIR="objects.$arch"
program="objects.$arch/Inkwell"

staging=$(mktemp -d "${TMPDIR:-/tmp}/inkwell-package.XXXXXX")
trap 'rm -rf "$staging"' EXIT

mkdir -p "$staging/apps" \
	"$staging/data/Inkwell/dictionaries" \
	"$staging/data/Inkwell/preview" \
	"$staging/data/Inkwell/samples" \
	"$staging/data/deskbar/menu/Applications" \
	"$staging/documentation/packages/inkwell/help"
cp "$program" "$staging/apps/"
# Its type, signature and icon, from its resources, where cp drops attributes.
mimeset -f "$staging/apps/Inkwell"
cp dictionaries/* "$staging/data/Inkwell/dictionaries/"
cp preview/* "$staging/data/Inkwell/preview/"
cp -r samples/* "$staging/data/Inkwell/samples/"
sh "$staging/data/Inkwell/samples/beos-type/set-beos-types.sh"
cp -r help/en "$staging/documentation/packages/inkwell/help/"
ln -s ../../../../apps/Inkwell "$staging/data/deskbar/menu/Applications/Inkwell"

cat > "$staging/.PackageInfo" <<INFO
name			$name
version			$version-$revision
architecture		$primary
summary			"A text editor for Markdown, RTF, plain text and code"
description		"Inkwell is a native Haiku text editor built around a sidebar of \
linked files and folders. Files open in tabs, with support for Markdown with \
live preview, rich text, plain text and many kinds of source and data files, \
with syntax colors, spell checking, line numbers, a status bar and selectable \
color themes."
packager		"Daniel Dreichlinger"
vendor			"Inkwell"
copyrights {
	"2026 Daniel Dreichlinger"
}
licenses {
	"MIT"
	"BSD (3-clause)"
}
urls {
	"https://github.com/danielonet/Inkwell"
}
provides {
	$name = $version
	app:Inkwell = $version
}
requires {
	haiku$suffix
	haikuwebkit$suffix
}
INFO

package="packaging/$name-$version-$revision-$primary.hpkg"
rm -f "$package"
package create -C "$staging" "$package"
# Without its signature in an attribute, Haiku cannot find the program to open files with.
if ! package list -a "$package" | grep -q "BEOS:APP_SIG"; then
	echo "$package: apps/Inkwell has no BEOS:APP_SIG attribute." >&2
	exit 1
fi
echo "Built $package"
