#!/bin/sh
set -eu

cd "$(dirname "$0")"
bin="$PWD"
csarc="$bin/csarc"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"

reject() {
    status=0
    "$csarc" "$@" >/dev/null 2>&1 || status=$?
    if [ "$status" -ne 1 ]; then
        echo "Expected exit 1, got $status: csarc $*" >&2
        exit 1
    fi
}

mkdir -p input/empty
printf 'hello\n' > input/a
touch input/z
"$csarc" a -r mix.csa input/
"$csarc" x -o out mix.csa
diff -r input out/input

reject x -o
reject a missing.csa missing
reject a -m6 bad.csa input/a
reject a -t10 bad.csa input/a
reject a -p256 bad.csa input/a
reject a -d4097m bad.csa input/a
reject a mix.csa input/a
reject a -f input/a input/a
cmp input/a out/input/a

dd if=/dev/zero of=input/data.bin bs=1048576 count=3 2>/dev/null
printf 'end' >> input/data.bin
"$csarc" a -t3 -p3 split.csa input/data.bin
"$csarc" t -t2 split.csa
"$csarc" x -t3 -o split split.csa
cmp input/data.bin split/input/data.bin

printf 'one\n' > input/1.txt
printf 'two\n' > 'input/2 text.txt'
"$csarc" a -t2 -r all.csa input
"$csarc" t -t2 all.csa
"$csarc" l all.csa '*.txt' | grep -q '2 text.txt'
"$csarc" x -o selected all.csa 'input/2*'
cmp 'input/2 text.txt' 'selected/input/2 text.txt'
test ! -e selected/input/1.txt
"$csarc" x -t2 -o full all.csa
diff -r input full/input

head -c 30 all.csa > short.csa
reject l short.csa
cp mix.csa broken.csa
printf '\000\000\000\000' | dd of=broken.csa bs=1 seek=24 conv=notrunc 2>/dev/null
reject t broken.csa
cp mix.csa legacy.csa
printf '1' | dd of=legacy.csa bs=1 seek=7 conv=notrunc 2>/dev/null
reject l legacy.csa
mkdir safe
ln -s ../input safe/input
reject x -o safe mix.csa
cmp input/a out/input/a

awk 'BEGIN { for (i=0; i<5000; i++) print "the other side of the road and the end of the line", i }' > book
for level in 1 2 3 4 5; do
    "$bin/csc" c "-m$level" -d32k book book.csc
    "$bin/csc" d book.csc unpacked
    cmp book unpacked
done
"$bin/decomp" book.csc decoded
cmp book decoded
head -c 16 book.csc > short.csc
if "$bin/decomp" short.csc decoded; then
    echo "Truncated CSC stream accepted" >&2
    exit 1
fi
echo "CSArc tests passed"
