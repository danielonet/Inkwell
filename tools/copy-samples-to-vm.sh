#!/bin/sh
# Copies samples/ to a Haiku machine over ssh and gives the beos-type-* files
# their BEOS:TYPE attribute there, which copying does not keep.

usage="usage: $0 [--replace] user@host [folder on Haiku]"

replace=no
if [ "$1" = "--replace" ]; then
	replace=yes
	shift
fi
if [ $# -lt 1 ] || [ $# -gt 2 ]; then
	echo "$usage" >&2
	exit 2
fi
host=$1
folder=${2:-/boot/home/Desktop/Inkwell-samples}
samples=$(cd "$(dirname "$0")/../samples" && pwd) || exit 1

# For the shell on the other side.
quoted="'$(printf '%s' "$folder" | sed "s/'/'\\\\''/g")'"

# Files there may have been edited while trying the app.
if [ $replace = no ]; then
	ssh "$host" "test ! -e $quoted"
	case $? in
		0) ;;
		1)
			echo "$folder exists on $host. Name another folder, or use --replace to" >&2
			echo "overwrite the samples in it." >&2
			exit 1
			;;
		*)
			exit 1
			;;
	esac
fi

tar -cf - -C "$samples" --exclude='.~lock*' . \
	| ssh "$host" "mkdir -p $quoted && cd $quoted && tar -xf - && sh beos-type/set-beos-types.sh" \
	|| exit 1
echo "Samples copied to $host:$folder"
