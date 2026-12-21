#!/bin/bash
set -eu
cd "$(dirname "$0")"
mkdir -p build/libc
flags=()
for f in strlen strcpy strncpy strcat strcmp strncmp strchr strdup tolower toupper isdigit isspace isalpha isalnum abs getenv strtoul strtol atoi qsort vsnprintf snprintf vsprintf sprintf vfprintf fprintf printf fputs sscanf; do flags+=("-D$f=hp_$f"); done
gcc -O2 -fno-builtin -std=gnu99 -Iinclude "${flags[@]}" -c src/libc_more.c -o build/libc/libc_more.o
gcc -O2 src/test_libc.c build/libc/libc_more.o -o build/libc/test
build/libc/test
