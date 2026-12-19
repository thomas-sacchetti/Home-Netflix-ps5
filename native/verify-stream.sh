#!/usr/bin/env bash
# Independent host probe. No changes to the verified application artifacts.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd -P)
evo=$(cd "${1:?Pass the EVO checkout directory}" && pwd -P)
build=$(cd "${2:?Pass a verified build directory}" && pwd -P)
test "$(git -C "$evo" rev-parse HEAD)" = e94b9306f3a18f4aef6369e80f11644ea7f53992
git -C "$evo" diff --exit-code HEAD -- projects/evoplayer
test "$(dirname "$build")" = "$root/.local/native"
image=sha256:e8e3130a2d0a1d630c6e834f54e5569b43b721403fc52a4792ec582d9abf3f66
out=$(mktemp -d "$root/.local/native/stream.XXXXXXXX")
echo "Test output: $out"
docker run --rm --pull=never --network=none --read-only --user "$(id -u):$(id -g)" \
    --tmpfs /tmp:rw,nosuid,size=128m --mount type=volume,src=evoplayer_ps5_sdk,dst=/sdk,readonly \
    --mount "type=bind,src=$HOME/hnps5-host-ffmpeg-7.1.1/prefix,dst=/hostff,readonly" \
    --mount "type=bind,src=$evo/projects/evoplayer,dst=/evo,readonly" \
    --mount "type=bind,src=$root/native,dst=/src,readonly" \
    --mount "type=bind,src=$build,dst=/out,readonly" \
    --mount "type=bind,src=$out,dst=/result" -w /tmp -i "$image" bash -seu <<'PROBE' 2>&1 | tee "$out/test.log"
set -o pipefail
umask 077
sha256sum --strict -c /out/application.sha256
openssl version
openssl req -x509 -newkey rsa:2048 -nodes -days 1 -subj /CN=fixture.invalid \
    -addext subjectAltName=DNS:fixture.invalid -keyout key.pem -out cert.pem 2>/tmp/keygen.log
/hostff/bin/ffmpeg -v error -i /out/check.mp4 -map 0 -c copy -movflags +faststart stream.mp4
mkdir headers
ln -s /sdk/target/user/homebrew/include/openssl headers/openssl
incs=(-I/evo/media/include -I/evo/pp/include -I/evo/include -I/evo/ui/include -isystem /hostff/include)
for file in evo_vdec_ffmpeg evo_vdec_native evo_dovi; do
    clang -O2 "${incs[@]}" -c "/evo/media/src/$file.c" -o "$file.o"
done
clang++ -std=c++17 -Wall -Wextra -Werror -O2 "${incs[@]}" -isystem headers /src/tests/stream_test.cpp \
    evo_*.o -L/hostff/lib -Wl,--start-group -lavformat -lavcodec -lswresample -lswscale -lavutil \
    -Wl,--end-group -l:libssl.so.3 -l:libcrypto.so.3 -lm -pthread -o /result/stream_test
sha256sum /result/stream_test stream.mp4
timeout 15 /result/stream_test
PROBE
