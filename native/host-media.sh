#!/usr/bin/env bash
# One-time Linux test tools. Only the dedicated host cache is writable.
set -euo pipefail
cache="$HOME/hnps5-host-ffmpeg-7.1.1"
image=sha256:e8e3130a2d0a1d630c6e834f54e5569b43b721403fc52a4792ec582d9abf3f66
mkdir -p "$cache"
if [[ -x "$cache/prefix/bin/ffmpeg" && -f "$cache/complete" ]]; then exit 0; fi
docker run --rm --pull=never --network=none --read-only --user "$(id -u):$(id -g)" \
    --mount type=volume,src=evoplayer_ffmpeg_build,dst=/original,readonly \
    --mount "type=bind,src=$cache,dst=/cache" -w /cache -e TMPDIR=/cache -i "$image" bash -seu <<'BUILD'
archive=/original/evo-baseline/third_party/ffmpeg/ffmpeg-7.1.1.tar.xz
echo "733984395e0dbbe5c046abda2dc49a5544e7e0e1e2366bba849222ae9e3a03b1  $archive" | sha256sum -c -
if [[ ! -f ffmpeg-7.1.1/configure ]]; then tar -xf "$archive"; fi
cd ffmpeg-7.1.1
./configure --prefix=/cache/prefix --disable-autodetect --disable-network --disable-doc \
    --disable-debug --disable-everything --disable-ffplay --disable-ffprobe --enable-ffmpeg \
    --enable-protocol=file --enable-indev=lavfi --enable-demuxer=mov,wav \
    --enable-muxer=mp4,wav --enable-parser=aac,mpeg4video,h264 \
    --enable-decoder=mpeg4,aac,h264,hevc,pcm_s16le,wrapped_avframe \
    --enable-encoder=mpeg4,aac,pcm_s16le \
    --enable-filter=testsrc2,sine,scale,aresample,aformat,format,trim,atrim,anull,null \
    > /cache/configure.log
make -j6 > /cache/make.log
make install > /cache/install.log
/cache/prefix/bin/ffmpeg -version
touch /cache/complete
BUILD
