# Sourced by verify.sh after the core regression tests in the same container.
python3 -B app/profile.py
cp /fonts/Inter-LICENSE.txt /out/
cp "$ports/include/"{png.h,pngconf.h,pnglibconf.h} /tmp/headers/
cat >/tmp/hn/font.S <<'ASM'
.section .rodata
.global hn_font, hn_font_end
hn_font:
.incbin "/fonts/Inter-SemiBold.ttf"
hn_font_end:
.section .note.GNU-stack,"",@progbits
ASM
clang -c /tmp/hn/font.S -o /tmp/hn/font.o
appflags=("${flags[@]}" -O2 -I/tmp/hn -isystem /evo/ui/include -isystem "$ports/include/freetype2")
appsrc=(/tmp/hn/{lifecycle,router,screen}.cpp app/application.cpp app/view.cpp app/session.cpp app/local_player.cpp)
avflags=(-I/evo/media/include -I/evo/pp/include -I/evo/include -I/evo/ui/include)
appflags+=("${avflags[@]}")
avlibs=(-lavformat -lavcodec -lswresample -lswscale -lavutil)
for file in media/src/{evo_vdec_ffmpeg,evo_vdec_native,evo_dovi,evo_audio_resample}.c pp/src/pp_audio_clock.c; do
    name=$(basename "$file" .c)
    clang -O2 "${avflags[@]}" -I/hostff/include -c "/evo/$file" -o "/tmp/hn/host-$name.o"
    if [[ "$HN_PROFILE" == full ]]; then
        "$sdk/bin/prospero-clang" -O2 "${avflags[@]}" -I"$ports/include" -c "/evo/$file" -o "/tmp/hn/ps5-$name.o"
    fi
done
/hostff/bin/ffmpeg -v error -f lavfi -i 'testsrc2=size=320x180:rate=24:duration=6' \
    -f lavfi -i 'sine=frequency=440:sample_rate=48000:duration=6' -c:v mpeg4 -threads 1 \
    -g 12 -bf 0 -q:v 5 -c:a aac -b:a 96k -fflags +bitexact -flags:v +bitexact -flags:a +bitexact \
    -map_metadata -1 /out/check.mp4
/hostff/bin/ffmpeg -v error -i /out/check.mp4 -vn -c:a copy /tmp/audio.mp4
sha256sum /out/check.mp4
printf 'invalid mp4' > /tmp/damaged.mp4
for pair in Check:/out/check.mp4 Damaged:/tmp/damaged.mp4 Audio:/tmp/audio.mp4; do
    path=${pair#*:}
    printf 'constexpr uint64_t %sSize = %s;\n' "${pair%:*}" "$(stat -c %s "$path")"
    printf 'constexpr char %sDigest[] = "%s";\n' "${pair%:*}" "$(sha256sum "$path" | cut -d' ' -f1)"
done > /tmp/hn/fixture.hpp
clang -O2 -I/evo/ui/include -c /evo/ui/src/evo_input.c -o /tmp/hn/input.o
clang++ "${appflags[@]}" -DHN_TEST_FIXTURES -isystem /tmp/headers "${appsrc[@]}" tests/app_test.cpp \
    media.cpp download_queue.cpp transfer.cpp watch_store.cpp evo_playback.cpp /tmp/hn/{input,font}.o \
    -isystem /hostff/include /tmp/hn/host-*.o -L/hostff/lib -Wl,--start-group "${avlibs[@]}" -Wl,--end-group \
    integrity.cpp storage_posix.cpp -lm -pthread "${hostlibs[@]}" -l:libfreetype.so.6 -l:libpng16.so.16 -o /out/app_test
timeout 40 /out/app_test
if [[ "$HN_PROFILE" == --app-host ]]; then
    sha256sum /out/*.png /out/app_test
    return 0
fi
"$sdk/bin/prospero-clang" -O2 -I/evo/ui/include -c /evo/ui/src/evo_input.c -o /tmp/hn/pad.o
"$sdk/bin/prospero-clang++" "${appflags[@]}" -isystem "$ports/include/SDL2" -isystem "$ports/include" \
    "${appsrc[@]}" app/ps5.cpp /tmp/hn/{pad,font}.o /out/{integrity,storage_posix}.o /out/libhn_media.a \
    /tmp/hn/ps5-*.o -Wl,--start-group "${avlibs[@]}" -ldav1d -lssl -lcrypto -lxml2 -llzma -lzstd \
    -lSDL2 -lsqlite3 -lfreetype -lharfbuzz -lpng16 -lz -lbz2 -liconv -Wl,--end-group \
    -lSceKeyboard -lSceImeDialog \
    -lSceUserService -lScePad -lSceSystemService -lSceVideoOut -lSceAudioOut -lm -lc++ -lc++abi -lpthread \
    -o /out/Home-Netflix-PS5.elf
elf=/out/Home-Netflix-PS5.elf
llvm-readelf -h -d "$elf" > /out/app-info.txt
llvm-nm --demangle --defined-only "$elf" > /out/app-symbols.txt
for symbol in 'evo::HomeApplication::run(' 'evo::ScreenManager::navigateTo(' 'hn::Canvas::draw(' \
    'hn::PlaybackSession::sample(' 'hn::resumeLocal(' 'hn::playLocal(' 'hn::LocalPlayer::worker(' \
    ' evo_vdec_receive' ' pp_audio_clock_media_us' ' av_read_frame' ' SDL_QueueAudio' \
    ' ff_mov_demuxer' ' ff_mpeg4_decoder' ' ff_aac_decoder' ' hn_font' 'hn::verifyFile(' \
    'hn::WatchStore::read(' 'hn::DownloadQueue::pending(' ' evo_input_update' ' SDL_CreateWindow'; do
    grep -Fq "$symbol" /out/app-symbols.txt
done
llvm-nm --undefined-only "$elf" > /out/app-imports.txt
grep -E ' (ff_(https_protocol|tls_protocol|hls_demuxer|dash_demuxer)|SSL_set1_host|SSL_CTX_set_verify)$' \
    /out/app-symbols.txt > /out/network-symbols.txt || true
sha256sum "$elf" /out/*.png
echo "PASS: Home-Netflix-PS5 linked, application symbols present (target not executed)"
sha256sum /out/Home-Netflix-PS5.elf /out/check.mp4 /out/Inter-LICENSE.txt > /out/application.sha256

# Compile the adapted service separately. No placeholder services at link time.
(
    cd /evo
    "$sdk/bin/prospero-clang++" -std=c++17 -O2 -fno-exceptions -fno-rtti \
        -DEVO_TARGET_PS5=1 -DEVO_APP_MODULE=1 -DPP_4K_PRODUCT_STAGE=4 \
        -Icore/include -Iinclude -Ipp/include -Iui/include -Iui_rml/include -Iui_kit/include \
        -Imedia/include -Iaddons/include -I"$ports/include" \
        -c /tmp/hn/library_controller.cpp -o /out/LibraryPlaybackController.o
)
llvm-nm --undefined-only --demangle /out/LibraryPlaybackController.o > /out/controller-imports.txt
if grep -Fq 'evo::Application::getInstance()' /out/controller-imports.txt; then
    echo "Unexpected dependency on the upstream singleton"
    exit 1
fi
ld.lld -r /out/LibraryPlaybackController.o /out/evo_playback.o \
    --start-group "$ports"/lib/lib{avformat,avcodec,swresample,avutil,swscale,dav1d}.a \
    --end-group -o /tmp/hn/controller-media.o
llvm-nm --undefined-only --demangle /tmp/hn/controller-media.o > /out/media-imports.txt
sha256sum /out/LibraryPlaybackController.o
echo "PASS: isolated EVO controller and partial media link, not in application ELF"
