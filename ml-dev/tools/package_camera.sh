#!/usr/bin/env bash
# Run from the repository root after build_fork.sh, in a clean CI checkout.
# Package one platform. Only the 60D produces a release directory.
set -euo pipefail
target=$1
version=$(tr -d ' \r\n' < VERSION)
[[ "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "Invalid VERSION"; exit 1; }
card="ml-dev/out/fork-$target"
if [[ "$target" == EOSM.202 ]]; then card=ml-dev/out/fork; fi
test -s "$card/autoexec.bin"
test -s "$card/ML/modules/filmos.mo"

cp ml-dev/CAMERA-README.txt "$card/M-FILM-README.txt"
cp LICENSE "$card/LICENSE.txt"
cp THIRD_PARTY.md "$card/THIRD_PARTY.md"
cp ml-dev/filmos/fonts/OFL.txt "$card/Barlow-OFL.txt"
cp ml-dev/films/spektra/SPEKTRAFILM_LICENSE.txt "$card/"
cp ml-dev/films/spektra/CHANGELOG.txt "$card/SPEKTRAFILM_CHANGELOG.txt"
if [[ "$target" == 1300D.110 ]]; then
    bash ml-dev/tools/mlinstall.sh "$card/mlinstall-for-your-computer"
fi

if [[ "$target" != 60D.111 ]]; then
    mkdir -p ml-dev/out/experiments
    variant=
    if [[ "$target" == 6D.116-nodark ]]; then variant=nodark; fi
    zip=$(python3 ml-dev/tools/zipname.py camera "${target%-nodark}" "$variant")
    path="$PWD/ml-dev/out/experiments/$zip"
    test ! -e "$path"
    (cd "$card" && zip -q -r "$path" .)
    exit 0
fi

# Keep the boot file, camera symbols and module from this one full build.
test -s "$card/ML/modules/60D_111.sym"
test -s "$card/ML-SETUP.FIR"
test -f "$card/ML/SETTINGS/filmos.en"
test -s "$card/ML/data/FOSFILMS.BIN"
cp ml-dev/out/TABLES.txt "$card/"
cp docs/60D-DIGITAL.md "$card/"
cp CHANGELOG.md "$card/CHANGES.md"
cp ml-dev/README-60D.txt "$card/"
(
    cd "$card"
    awk '/^LOOK/ {print $NF "  ML/DARKROOM/" $1}' TABLES.txt | sha256sum --check --quiet
    find . -type f ! -name SHA256SUMS -printf '%P\0' | LC_ALL=C sort -z | xargs -0 sha256sum > SHA256SUMS
    sha256sum --check --quiet SHA256SUMS
)
out="$PWD/ml-dev/out/$version"
base="filmwerk-eos-60d-111-$version"
mkdir -p "$out"
test ! -e "$out/$base.zip"
(cd "$card" && zip -q -r "$out/$base.zip" .)
unzip -tq "$out/$base.zip"

# The matching source archive includes the unmodified ML base and downloaded
# Film-Luts inputs as well as the tracked fork sources and their build scripts.
src=$(mktemp -d)
ml="$HOME/ml/magiclantern_simplified"
git archive --prefix=filmwerk-eos/ HEAD VERSION ml-dev .github/workflows/camera.yml \
    LICENSE THIRD_PARTY.md README.md CHANGELOG.md TESTING.md docs/60D-DIGITAL.md | tar -x -C "$src"
git -C "$ml" archive --prefix=magiclantern_simplified/ HEAD | tar -x -C "$src"
mkdir -p "$src/filmwerk-eos/ml-dev/films/luts"
cp -R ml-dev/films/luts/filmluts "$src/filmwerk-eos/ml-dev/films/luts/"
{
    echo "FilmwërkEOS $version for Canon EOS 60D 1.1.1"
    echo "FilmwërkEOS $(git rev-parse HEAD)"
    echo "Magic Lantern $(git -C "$ml" rev-parse HEAD)"
    echo "See filmwerk-eos/.github/workflows/camera.yml for dependencies and checkout instructions."
    echo "The build needs a dedicated git checkout of the listed Magic Lantern revision."
    echo "From filmwerk-eos, run bash ml-dev/build_fork.sh 60D.111"
} > "$src/BUILD.txt"
tar -czf "$out/$base-source.tar.gz" -C "$src" BUILD.txt filmwerk-eos magiclantern_simplified
sha256sum "$out/$base.zip" "$out/$base-source.tar.gz"
