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
appsrc=(/tmp/hn/{lifecycle,router,screen}.cpp app/application.cpp app/view.cpp app/session.cpp)
clang -O2 -I/evo/ui/include -c /evo/ui/src/evo_input.c -o /tmp/hn/input.o
clang++ "${appflags[@]}" -DHN_TEST_FIXTURES -isystem /tmp/headers "${appsrc[@]}" tests/app_test.cpp \
    media.cpp download_queue.cpp transfer.cpp watch_store.cpp evo_playback.cpp /tmp/hn/{input,font}.o \
    -l:libsqlite3.so.0 -l:libfreetype.so.6 -l:libpng16.so.16 -o /out/app_test
/out/app_test
"$sdk/bin/prospero-clang" -O2 -I/evo/ui/include -c /evo/ui/src/evo_input.c -o /tmp/hn/pad.o
"$sdk/bin/prospero-clang++" "${appflags[@]}" -isystem "$ports/include/SDL2" -isystem "$ports/include" \
    "${appsrc[@]}" app/ps5.cpp /tmp/hn/{pad,font}.o /out/libhn_media.a \
    -Wl,--start-group -lSDL2 -lsqlite3 -lfreetype -lharfbuzz -lpng16 -lz -lbz2 -liconv -Wl,--end-group \
    -lSceKeyboard -lSceImeDialog \
    -lSceUserService -lScePad -lSceSystemService -lSceVideoOut -lSceAudioOut -lm -lc++ -lc++abi -lpthread \
    -o /out/Home-Netflix-PS5.elf
elf=/out/Home-Netflix-PS5.elf
llvm-readelf -h -d "$elf" > /out/app-info.txt
llvm-nm --demangle --defined-only "$elf" > /out/app-symbols.txt
for symbol in 'evo::HomeApplication::run(' 'evo::ScreenManager::navigateTo(' 'hn::Canvas::draw(' \
    'hn::PlaybackSession::sample(' 'hn::resumeLocal(' 'hn::playLocal(' \
    'hn::WatchStore::read(' 'hn::DownloadQueue::pending(' ' evo_input_update' ' SDL_CreateWindow'; do
    grep -Fq "$symbol" /out/app-symbols.txt
done
sha256sum "$elf" /out/*.png
echo "PASS: Home-Netflix-PS5 linked, application symbols present (target not executed)"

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
