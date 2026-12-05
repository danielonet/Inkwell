#!/bin/sh
# Gives the beos-type-* samples their BEOS:TYPE attribute, which git and most
# downloads do not keep. Run it on Haiku, in a folder you can write to.
cd "$(dirname "$0")" || exit 1
addattr -t mime BEOS:TYPE text/markdown beos-type-notes
addattr -t mime BEOS:TYPE text/rtf beos-type-letter
addattr -t mime BEOS:TYPE text/x-email beos-type-message
addattr -t mime BEOS:TYPE text/x-source-code beos-type-source
addattr -t mime BEOS:TYPE text/plain beos-type-script
addattr -t mime BEOS:TYPE text/x-patch beos-type-changes
addattr -t mime BEOS:TYPE text/calendar beos-type-event
addattr -t mime BEOS:TYPE text/x-jamfile beos-type-build
addattr -t mime BEOS:TYPE application/json beos-type-data.dat
