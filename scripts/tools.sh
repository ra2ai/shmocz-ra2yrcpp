#!/usr/bin/bash

set -o nounset
set -e
: ${BUILDDIR="cbuild"}
: ${BUILDER:="builder"}
: ${CMAKE_BUILD_TYPE:="Release"}
: ${CMAKE_EXTRA_ARGS=""}
: ${CMAKE_TARGET:="all"}
: ${CMAKE_TOOLCHAIN_FILE="toolchains/mingw-w64-i686.cmake"}
: ${CXXFLAGS:="-Wall -Wextra"}
: ${NPROC:=$(nproc)}
: ${TAG_NAME:=""}

TC_ID="$(basename "$CMAKE_TOOLCHAIN_FILE" .cmake)"
BASE_DIR="$BUILDDIR/$TC_ID-$CMAKE_BUILD_TYPE"
BUILD_DIR="$BASE_DIR/build"
VERSION="SOFT_VERSION-$(git rev-parse --short HEAD)"
set +e

export CXXFLAGS NPROC CMAKE_TOOLCHAIN_FILE BUILDDIR TAG_NAME CMAKE_BUILD_TYPE CMAKE_TARGET CMAKE_EXTRA_ARGS

function lint() {
    cpplint \
        --quiet \
        --config=CPPLINT.cfg \
        --recursive \
        src/ tests/
}

function lintfix() {
    I="$(lint 2>&1)"

    # Fix "already" included
    echo "$I" | grep -Po '^\K[^\s]+(?=:\s+.+\[build/include\].*)' |
        tr ':' '\t' | while read fname line; do
        sed -i "${line}d" $fname
    done

    # Fix c-style cast
    echo "$I" | grep -P '\[readability/casting\].*' | while read line; do
        # get fname, pattern and sub
        echo $line | perl -p -e 's/([^:]+):(\d+):.+\s+(\w+)_cast<(.+)>.+$/$1 $2 $4 $3/g'
    done | while read fname line patt cast_t; do
        patt="$(echo "$patt" | sed 's/\*/\\*/g')"
        S='s/(.+)\(('"$patt"')\)([^;,]+)(.+)/$1'"$cast_t"'_cast<$2>($3)$4/g if $. == '"$line"
        perl -i -pe "$S" "$fname"
    done

    # Single param ctors
    echo "$I" | grep -P '\[runtime/explicit\].*' | while read line; do
        # get fname and lineno
        echo $line | perl -p -e 's/([^:]+):(\d+):.+$/$1 $2/g'
    done | while read fname line; do
        S='s/(\s*)(\w+)(\(.+)/$1explicit $2$3/g if $. == '"$line"
        perl -i -pe "$S" "$fname"
    done

    # No newline
    echo "$I" | grep -P '\[whitespace/ending_newline\].*' | while read line; do
        # get fname and lineno
        echo $line | perl -p -e 's/([^:]+):(\d+):.+$/$1 $2/g'
    done | while read fname line; do
        S='s/(\s*)(\w+)(\(.+)/$1explicit $2$3/g if $. == '"$line"
        G="$(cat "$fname")"
        printf "%s\n" "$G" >"$fname"
    done
}

function cmake-config() {
    if grep -q -z -P '(^|\s)-[DU]\s*RA2YRPROTO_SOURCE_DIR([:=\s]|$)' <<< "$CMAKE_EXTRA_ARGS"; then
        echo 'Error: Set RA2YRPROTO_SOURCE_DIR as an environment variable, not in CMAKE_EXTRA_ARGS.' >&2
        exit 1
    fi
    mkdir -p "$1" || return 1
    CMAKE_TOOLCHAIN_FILE="$(realpath "$CMAKE_TOOLCHAIN_FILE")" \
        cmake \
        -DCMAKE_INSTALL_PREFIX="$BASE_DIR/pkg" \
        -DRA2YRCPP_VERSION=$VERSION \
        "-DRA2YRPROTO_SOURCE_DIR=${RA2YRPROTO_SOURCE_DIR:-$PWD/src/protocol/ra2yrproto}" \
        $CMAKE_EXTRA_ARGS \
        -G "Unix Makefiles" \
        -S . -B "$1"
}

function build-docs() {
    doxygen Doxyfile
}

function build-protobuf() {
    build_dir="$1"
    mkdir -p "$build_dir"
    CMAKE_TOOLCHAIN_FILE="$(realpath "$CMAKE_TOOLCHAIN_FILE")" \
        cmake \
        -DCMAKE_INSTALL_PREFIX="$BASE_DIR/pkg" \
        "$CMAKE_EXTRA_ARGS" \
        -G "Unix Makefiles" \
        -Dprotobuf_BUILD_LIBPROTOC=ON \
        -Dprotobuf_WITH_ZLIB=ON \
        -DProtobuf_USE_STATIC_LIBS=ON \
        -Dprotobuf_MSVC_STATIC_RUNTIME=OFF \
        -Dprotobuf_BUILD_EXAMPLES=OFF \
        -Dprotobuf_INSTALL=ON \
        -Dprotobuf_BUILD_TESTS=OFF \
        -DZLIB_LIB=/usr/i686-w64-mingw32/lib \
        -DZLIB_INCLUDE_DIR=/usr/i686-w64-mingw32/include \
        -S "3rdparty/protobuf" -B "$build_dir"
    cmake --build "$build_dir" -j $NPROC
    cmake --build "$build_dir" --config "$CMAKE_BUILD_TYPE" --target install
}

function check-build() {
    local warnings
    local ignored='Wunknown-pragmas|Wcomment|#pragma\s+warning|\.proto|xbyak\.h'
    [[ -f $1 ]] || return 1

    if warnings=$(grep -P "^(?!.*($ignored)).*warning" -- "$1"); then
        echo "build check failed:"
        echo "$warnings"
        return 1
    else
        # Only grep status 1 means no warnings; read errors must fail the build.
        [[ $? == 1 ]]
    fi
}

function run-format-check-with-hint() {
    "$@" || {
        echo 'For tracked files, run ./scripts/tools.sh docker-format or ./scripts/tools.sh format-project.' >&2
        echo 'Format untracked files manually or stage them before running either command.' >&2
        return 1
    }
}

function format-files() {
    local mode=$1 file
    local -a scope=(--cached) files=() cmake_files=() cpp_files=()

    # Check untracked files too, but only rewrite and recheck tracked files.
    if [[ $mode == check ]]; then
        scope+=(--others --exclude-standard)
    fi
    mapfile -d '' -t files < <(git ls-files -z "${scope[@]}")
    wait "$!" || return 1  # Propagate Git errors before running any formatter.

    for file in "${files[@]}"; do
        [[ -f $file && ! -L $file ]] || continue
        case "$file" in
            3rdparty/*|*.pb.cc|*.pb.h) continue ;;
            *.cpp|*.hpp|*.c|*.h|*.cc|*.hh|*.cxx|*.hxx) cpp_files+=("./$file") ;;
            CMakeLists.txt|*/CMakeLists.txt) cmake_files+=("./$file") ;;
        esac
    done

    if [[ $mode == write ]]; then
        if ((${#cmake_files[@]})); then
            cmake-format -i -c .cmake-format.yml -- "${cmake_files[@]}" || return 1
        fi
        if ((${#cpp_files[@]})); then
            clang-format -i -- "${cpp_files[@]}" || return 1
        fi
    fi

    if ((${#cmake_files[@]})); then
        run-format-check-with-hint cmake-format --check -c .cmake-format.yml -- "${cmake_files[@]}" || return 1
    fi
    if ((${#cpp_files[@]})); then
        run-format-check-with-hint clang-format --dry-run --Werror -- "${cpp_files[@]}" || return 1
    fi
}

function format-project() {
    format-files write
}

function cpp-check() {
    # example override: cppcheck="docker run --user $UID:$UID --rm -v "$(pwd)":/mnt -w /mnt shmocz/cppcheck-action cppcheck"
    : ${CPPCHECK:="cppcheck"}
    : ${CPPCHECK_BUILD_DIR:="cppcheck-work"}

    mkdir -p "$CPPCHECK_BUILD_DIR" || return 1

    $CPPCHECK -q --platform=win32W --error-exitcode=1 \
        --check-level=exhaustive \
        --cppcheck-build-dir="$CPPCHECK_BUILD_DIR" \
        --enable=warning,style,performance,portability,unusedFunction \
        -I src/ \
        --template='{file}:{line},{severity},{id},{message}' \
        --inline-suppr \
        --suppress=passedByValue \
        --suppress=noExplicitConstructor:src/utility/scope_guard.hpp \
        --suppress=unusedStructMember:src/commands_yr.cpp \
        --suppress=unusedFunction:tests/*.cpp \
        --suppress=uninitMemberVar:src/ra2/objects.cpp \
        --suppress=shadowVar:src/commands_yr.cpp \
        --suppress=constParameter:src/utility/sync.hpp \
        src/ tests/
}

function lint-project() {
    local CPPCHECK_BUILD_DIR="$BASE_DIR/cppcheck-work"
    format-files check || return 1
    lint || return 1  # cpplint
    cpp-check         # Cppcheck
}

function run-tests() {
    tests="$(find tests/ -iname 'test_*.cpp')" || return 1
    for t in $tests; do
        wineboot -s || return 1
        p="${t/tests/bin}"
        p="${p/.cpp/.exe}"
        wine "$BASE_DIR"/pkg/$p || return 1
    done
}

function build-cpp() (
    set -o pipefail
    local build_log="$BASE_DIR/build.log"
    lint-project || return 1

    mkdir -p "$BASE_DIR" || return 1
    # TODO: if using custom targets on mingw, the copied libs arent marked as deps!
    {
        cmake-config "$BUILD_DIR" &&
            cmake --build "$BUILD_DIR" --config $CMAKE_BUILD_TYPE --target $CMAKE_TARGET -j $NPROC &&
            cmake --build "$BUILD_DIR" --config $CMAKE_BUILD_TYPE --target install/fast
    } 2>&1 | tee "$build_log" || return 1

    check-build "$build_log"
)

function create-release() {
    build-cpp || return 1

    if [ ! -z "$TAG_NAME" ]; then
        TAG_NAME="ok-$(git rev-parse --short HEAD)"
        echo "using tag $TAG_NAME"
    fi

    # Execute tests
    run-tests || return 1

    # Execute integration tests (if applicable)

    # Prepare package
    rp="$(realpath "$BASE_DIR")"
    # Remove any old package and MinGW DLLs because we cant distribute them
    rm -f "$rp/ra2yrcpp.zip" "$BASE_DIR/pkg/bin/"{libgcc_s_dw2-1.dll,libstdc++-6.dll,libwinpthread-1.dll}
    cd "$BASE_DIR/pkg/bin" && 7z a "$rp/ra2yrcpp.zip" . && cd -

    # Create OK status tag if needed
    if [ ! -z "$TAG_NAME" ]; then
        git tag "$TAG_NAME"
    fi
}

function compose-cmd() {
    docker compose run \
        -u $UID:$UID \
        --rm \
        -e BUILDDIR \
        -e CMAKE_BUILD_TYPE \
        -e CMAKE_EXTRA_ARGS \
        -e CMAKE_TARGET \
        -e CMAKE_TOOLCHAIN_FILE \
        -e CXXFLAGS \
        -e HOME="/home/user" \
        -e NPROC \
        -e TAG_NAME \
        -e WINEARCH="win32" \
        -e WINEPREFIX="/home/user/.wine" \
        $BUILDER \
        "$@"
}

function docker-release() {
    compose-cmd ./scripts/tools.sh create-release
}

function docker-build() {
    compose-cmd ./scripts/tools.sh build-cpp
}

function docker-format() {
    compose-cmd ./scripts/tools.sh format-project
}

function docker-lint() {
    compose-cmd ./scripts/tools.sh lint-project
}

"$@"
