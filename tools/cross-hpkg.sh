#!/bin/sh
# Builds Inkwell's Haiku packages on Linux, in Haiku's cross-compiler images:
#   x86_64  packaging/inkwell-VERSION-1-x86_64.hpkg       for 64-bit Haiku
#   x86     packaging/inkwell_x86-VERSION-1-x86_gcc2.hpkg  for 32-bit Haiku
# Usage: tools/cross-hpkg.sh [x86_64] [x86]   (both when none is named)
# Needs git, Docker and the network. Haiku's source, Haiku's build tools for
# Linux and the web view's packages are kept in build/cross/. It runs
# tools/make-hpkg.sh, with stand-ins for the Haiku commands it uses.
# CROSS_DOCKER_OPTIONS adds options to docker run, such as a proxy's.
set -e

root=$(cd "$(dirname "$0")/.." && pwd)
cache=build/cross
haikuBranch=r1beta5
haikuports=https://eu.hpkg.haiku-os.org/haikuports/master

if [ "$1" != --inside ]; then
	cd "$root"
	mkdir -p "$cache"
	if [ ! -d "$cache/haiku" ]; then
		git clone --depth 1 --branch "$haikuBranch" https://github.com/haiku/haiku \
			"$cache/haiku"
	fi
	[ $# -gt 0 ] || set -- x86_64 x86
	for arch in "$@"; do
		case $arch in
			x86_64) image=x86_64 ;;
			x86) image=x86_gcc2h ;;
			*) echo "Unknown architecture $arch: use x86_64 or x86." >&2; exit 1 ;;
		esac
		# shellcheck disable=SC2086
		docker run --rm -v "$root:/inkwell" -w /inkwell \
			-e OWNER="$(id -u):$(id -g)" $CROSS_DOCKER_OPTIONS \
			"ghcr.io/haiku/cross-compiler:$image-$haikuBranch" \
			sh tools/cross-hpkg.sh --inside "$arch"
	done
	exit 0
fi

# In the container, as root. What it makes belongs to whoever ran the script,
# also when the build fails.
arch=$2
cd /inkwell
if [ -n "$OWNER" ]; then
	trap 'chown -R "$OWNER" build "objects.$arch" packaging help/build help/en 2> /dev/null' EXIT
fi
case $arch in
	x86_64)
		primary=x86_64
		compiler=/tools/cross-tools-x86_64/bin/x86_64-unknown-haiku
		webkit=haikuwebkit
		headers=/system/develop/headers
		;;
	x86)
		primary=x86_gcc2
		compiler=/tools/cross-tools-x86/bin/i586-pc-haiku
		webkit=haikuwebkit_x86
		headers=/system/develop/headers/x86
		;;
esac

# Haiku's own tools, built for Linux, once. They keep a file's attributes
# under an ID in its extended attributes (XATTR_REF), so that a new file never
# gets those of an old one, as it could by inode.
tools=$cache/tools
bin=$tools/objects/linux/x86_64/release/tools
lib=$tools/objects/linux/lib
if [ ! -x "$bin/package_repo/package_repo" ]; then
	mkdir -p "$tools"
	(cd "$tools" && /inkwell/$cache/haiku/configure --host-only \
		&& jam -q -j"$(nproc)" -sHAIKU_HOST_USE_XATTR_REF=1 \
			'<build>rc' '<build>xres' '<build>resattr' '<build>mimeset' \
			'<build>addattr' '<build>package' '<build>package_repo')
fi

# Of Haiku's MIME database, the type that mimeset needs to know a program by.
# (jam builds the database only with a compiler for Haiku.)
mimedb=$tools/mime_db
if [ ! -d "$mimedb/application" ]; then
	types=$cache/haiku/src/data/mime_db
	mkdir -p "$mimedb/application"
	export LD_LIBRARY_PATH=$lib
	"$bin/rc/rc" -o "$tools/application.rsrc" "$types/application.super"
	"$bin/resattr/resattr" -O -o "$mimedb/application" "$tools/application.rsrc"
	"$bin/rc/rc" -o "$tools/executable.rsrc" "$types/application/x-vnd.be-elfexecutable"
	"$bin/resattr/resattr" -O -o "$mimedb/application/x-vnd.be-elfexecutable" \
		"$tools/executable.rsrc"
	unset LD_LIBRARY_PATH
fi

# The web view, as HaikuPorts has it now, unpacked over the system folder.
packages=$cache/packages/$primary
mkdir -p "$packages"
curl -sSfL -o "$packages/repo" "$haikuports/$primary/current/repo"
LD_LIBRARY_PATH=$lib "$bin/package_repo/package_repo" list -v "$packages/repo" \
	> "$packages/repo.txt"
for name in "$webkit" "${webkit}_devel"; do
	version=$(awk -v name="$name" '$1 == "name:" { found = ($2 == name) }
		found && $1 == "version:" { print $2; exit }' "$packages/repo.txt")
	file="$name-$version-$primary.hpkg"
	if [ ! -f "$packages/$file" ]; then
		curl -sSfL -o "$packages/$file.part" "$haikuports/$primary/current/packages/$file"
		mv "$packages/$file.part" "$packages/$file"
	fi
	LD_LIBRARY_PATH=$lib "$bin/package/package" extract -C /system "$packages/$file"
done

# The Haiku commands that make-hpkg.sh and the makefile-engine call.
shims=$(mktemp -d)
mkdir -p "$shims/engine/etc"
cp "$cache/haiku/data/develop/makefile-engine" "$shims/engine/etc/"
for tool in rc/rc xres mimeset addattr/addattr package/package; do
	options=
	[ "$tool" = mimeset ] && options="--mimedb /inkwell/$mimedb"
	cat > "$shims/$(basename "$tool")" <<EOF
#!/bin/sh
LD_LIBRARY_PATH=/inkwell/$lib exec /inkwell/$bin/$tool $options "\$@"
EOF
done
cat > "$shims/getarch" <<EOF
#!/bin/sh
if [ "\$1" = -p ]; then echo $primary; else echo $arch; fi
EOF
cat > "$shims/findpaths" <<EOF
#!/bin/sh
exists=
package=
while [ \$# -gt 0 ]; do
	case \$1 in
		-e) exists=1 ;;
		-r) package=\$2; shift ;;
		-*) ;;
		*) break ;;
	esac
	shift
done
case \$1 in
	B_FIND_PATH_DEVELOP_DIRECTORY) folder=/system/develop
		[ "\$package" = makefile_engine ] && folder=$shims/engine ;;
	B_FIND_PATH_HEADERS_DIRECTORY) folder=$headers ;;
	*) echo "findpaths: \$1 is not known here" >&2; exit 1 ;;
esac
path=\$folder\${2:+/\$2}
[ -z "\$exists" ] || [ -e "\$path" ] || exit 0
echo "\$path"
EOF
# Programs are linked as by Haiku's own gcc, which takes the unwinder from
# libgcc_s; this one would copy it in. The web view needs libraries that the
# build's system folder does not have: they are found when Inkwell starts.
cat > "$shims/haiku-gcc" <<EOF
#!/bin/sh
for argument; do
	case \$argument in -c|-E) exec $compiler-gcc "\$@" ;; esac
done
exec $compiler-gcc "\$@" -lgcc_s -Wl,--allow-shlib-undefined
EOF
chmod +x "$shims"/*

# The manual is built with Linux's compilers, before CC names Haiku's. The
# package is put together in the project folder, whose file system keeps the
# extended attributes that Haiku's tools need; the container's /tmp may not.
make -C help
mkdir -p "$cache/tmp"
PATH="$shims:$PATH" CC="$shims/haiku-gcc" CXX="$compiler-g++" TMPDIR="/inkwell/$cache/tmp" \
	sh tools/make-hpkg.sh
