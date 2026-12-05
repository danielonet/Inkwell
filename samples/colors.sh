#!/bin/sh
# Comments, keywords, strings and variables
set -e
NAME="Inkwell"
count=0

greet() {
    echo "Hello from $NAME, ${USER:-someone}"
}

for file in *.txt; do
    if [ -f "$file" ]; then
        count=$((count + 1))
    fi
done

greet
cat <<END
Found $count text files.
END
