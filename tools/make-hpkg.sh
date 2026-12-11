#!/bin/sh
# Builds the Haiku package inkwell-VERSION-1-x86_64.hpkg that a user can open
# from the browser to install Inkwell. Run it on Haiku, from any folder.
# The package is written to packaging/ and attached to a GitHub release.
set -e

root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"

major=$(sed -n 's/^[[:space:]]*major[[:space:]]*=[[:space:]]*\([0-9]*\),/\1/p' Inkwell.rdef)
middle=$(sed -n 's/^[[:space:]]*middle[[:space:]]*=[[:space:]]*\([0-9]*\),/\1/p' Inkwell.rdef)
minor=$(sed -n 's/^[[:space:]]*minor[[:space:]]*=[[:space:]]*\([0-9]*\),/\1/p' Inkwell.rdef)
version="$major.$middle.$minor"
revision=1
arch=$(getarch)

make OBJ_DIR=objects
program=objects/Inkwell
[ -f "$program" ] || program=$(ls objects.*/Inkwell | head -n 1)

staging=$(mktemp -d "${TMPDIR:-/tmp}/inkwell-package.XXXXXX")
trap 'rm -rf "$staging"' EXIT

mkdir -p "$staging/apps" \
	"$staging/data/Inkwell/dictionaries" \
	"$staging/data/Inkwell/preview" \
	"$staging/data/Inkwell/samples" \
	"$staging/data/deskbar/menu/Applications" \
	"$staging/documentation/packages/inkwell/help"
cp "$program" "$staging/apps/"
cp dictionaries/* "$staging/data/Inkwell/dictionaries/"
cp preview/* "$staging/data/Inkwell/preview/"
cp -r samples/* "$staging/data/Inkwell/samples/"
sh "$staging/data/Inkwell/samples/beos-type/set-beos-types.sh"
cp -r help/en "$staging/documentation/packages/inkwell/help/"
ln -s ../../../../apps/Inkwell "$staging/data/deskbar/menu/Applications/Inkwell"

cat > "$staging/.PackageInfo" <<INFO
name			inkwell
version			$version-$revision
architecture		$arch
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
	inkwell = $version
	app:Inkwell = $version
}
requires {
	haiku
	haikuwebkit
}
INFO

package="packaging/inkwell-$version-$revision-$arch.hpkg"
rm -f "$package"
package create -C "$staging" "$package"
package list "$package" > /dev/null
echo "Built $package"
