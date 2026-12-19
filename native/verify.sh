#!/usr/bin/env bash
# Run from WSL. Only the build output is writable in the container.
set -euo pipefail

evo=$(cd "${1:?Pass the EVO checkout directory}" && pwd -P)
root=$(cd "$(dirname "$0")/.." && pwd -P)
profile=${2:-full}
case "$profile" in
    full) prefix=build ;;
    --app-host) prefix=views ;;
    *) echo "Use full or --app-host" >&2; exit 2 ;;
esac
image=sha256:e8e3130a2d0a1d630c6e834f54e5569b43b721403fc52a4792ec582d9abf3f66
revision=e94b9306f3a18f4aef6369e80f11644ea7f53992
ui=47f4b9868c33264716b2e92922b0d2c9d0f2ab0f

test "$(git -C "$evo" rev-parse HEAD)" = "$revision"
test "$(git -C "$evo/third_party/ps5-homebrew-ui" rev-parse HEAD)" = "$ui"
git -C "$evo" diff --exit-code HEAD -- projects/evoplayer
git -C "$evo/third_party/ps5-homebrew-ui" diff --exit-code HEAD -- third_party/fonts
test "$(git -C "$evo" rev-parse HEAD:third_party/ps5-homebrew-ui)" = "$ui"
docker volume inspect evoplayer_ps5_sdk >/dev/null
docker image inspect "$image" >/dev/null
bash "$root/native/host-media.sh"
mkdir -p "$root/.local/native"
out=$(mktemp -d "$root/.local/native/$prefix.XXXXXXXX")
echo "Output: $out"

docker run --rm --pull=never --network=none --read-only --user "$(id -u):$(id -g)" \
    -e "HN_PROFILE=$profile" \
    --mount "type=bind,src=$HOME/hnps5-host-ffmpeg-7.1.1/prefix,dst=/hostff,readonly" \
    --mount "type=bind,src=$evo/third_party/ps5-homebrew-ui/third_party/fonts,dst=/fonts,readonly" \
    --tmpfs /tmp:rw,nosuid,size=256m --mount type=volume,src=evoplayer_ps5_sdk,dst=/opt/ps5-payload-sdk,readonly \
    --mount "type=bind,src=$root/native,dst=/src,readonly" \
    --mount "type=bind,src=$evo/projects/evoplayer,dst=/evo,readonly" \
    --mount "type=bind,src=$out,dst=/out" -w /src -i "$image" bash -seu <<'BUILD' 2>&1 | tee "$out/build.log"
set -o pipefail
sdk=/opt/ps5-payload-sdk
ports=$sdk/target/user/homebrew
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -I. -isystem /evo/core/include)
sources=(media.cpp watch_store.cpp evo_playback.cpp transfer.cpp download_queue.cpp storage_posix.cpp integrity.cpp)
clang++ --version
# Use the SDK public library headers without replacing the host system headers.
mkdir /tmp/headers
cp "$ports/include/sqlite3.h" /tmp/headers/
ln -s "$ports/include/openssl" /tmp/headers/openssl
hostlibs=(-l:libsqlite3.so.0 -l:libcrypto.so.3)
if [[ "$HN_PROFILE" == --app-host ]]; then
    source /src/app/build.sh
    exit 0
fi
clang++ "${flags[@]}" -isystem /tmp/headers "${sources[@]}" tests/media_test.cpp \
    "${hostlibs[@]}" -o /out/media_test
/out/media_test /tmp/watch-fixture.sqlite
clang++ "${flags[@]}" media.cpp transfer.cpp storage_posix.cpp tests/transfer_test.cpp \
    -o /out/transfer_test
/out/transfer_test
clang++ "${flags[@]}" -isystem /tmp/headers media.cpp transfer.cpp storage_posix.cpp download_queue.cpp \
    integrity.cpp tests/queue_test.cpp "${hostlibs[@]}" -o /out/queue_test
/out/queue_test /tmp/queue-fixture.sqlite /tmp/queue-fixture.part
clang++ "${flags[@]}" -isystem /tmp/headers "${sources[@]}" tests/link_probe.cpp \
    "${hostlibs[@]}" -o /out/link_probe
/out/link_probe
echo "PASS: watch and download checkpoints in a shared SQLite DB"
for source in "${sources[@]}"; do
    "$sdk/bin/prospero-clang++" "${flags[@]}" -DHN_SDK_STATFS -isystem "$ports/include" \
        -O2 -c "$source" -o "/out/${source%.cpp}.o"
done
# The storage probe stays outside the core archive. The app also needs
# inspectPartial for the integrity object, but does not call probeSpace.
llvm-ar rcs /out/libhn_media.a /out/media.o /out/watch_store.o /out/evo_playback.o /out/transfer.o /out/download_queue.o
ld.lld -r /out/storage_posix.o "$sdk/target/lib/libc.a" -o /tmp/storage-linked.o
llvm-nm --undefined-only /tmp/storage-linked.o > /out/storage-imports.txt
if grep -E '[[:space:]]stat(v)?fs$' /out/storage-imports.txt; then
    echo "Missing storage API" >&2
    exit 1
fi
echo "SDK statfs: partial link passed"
llvm-ar t /out/libhn_media.a
# Resolve SQLite references against the exact target archive, without
# pretending that a relocatable link proves the app's runtime imports.
ld.lld -r /out/watch_store.o /out/download_queue.o "$ports/lib/libsqlite3.a" -o /tmp/watch-linked.o
llvm-nm --undefined-only /tmp/watch-linked.o > /out/watch-imports.txt
if grep -E '[[:space:]]sqlite3_' /out/watch-imports.txt; then
    echo "Unresolved SQLite calls" >&2
    exit 1
fi
echo "SQLite target archive: partial link passed"
# Standalone link check only. No packaging or execution of the target ELF.
"$sdk/bin/prospero-clang++" "${flags[@]}" -isystem "$ports/include" -O2 \
    tests/link_probe.cpp -Wl,--whole-archive /out/libhn_media.a -Wl,--no-whole-archive \
    /out/storage_posix.o /out/integrity.o "$ports/lib/libsqlite3.a" "$ports/lib/libcrypto.a" \
    -lm -lc++ -lc++abi -lpthread \
    -o /out/link_probe.elf
llvm-readelf -h -d /out/link_probe.elf > /out/elf-info.txt
llvm-nm --undefined-only /out/link_probe.elf > /out/elf-imports.txt
echo "Target ELF linked (not executed)"
sha256sum /out/*.o /out/*.a /out/link_probe.elf
source /src/app/build.sh
BUILD
