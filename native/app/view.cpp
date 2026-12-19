#include "app/view.hpp"
#include "app/local_player.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <algorithm>
#include <cmath>
#include <cstring>
#include <new>

extern "C" const unsigned char hn_font[], hn_font_end[];

namespace hn {
namespace {
constexpr uint32_t White = 0xfffaf9fb, Muted = 0xffc7c6ce, Red = 0xffff4051;
uint32_t mix(uint32_t a, uint32_t b, unsigned alpha) {
    auto channel = [&](int n) {
        return ((((a >> n) & 255) * (255-alpha) + ((b >> n) & 255)*alpha) / 255) << n;
    };
    return 0xff000000u | channel(16) | channel(8) | channel(0);
}

// A film strip receding into a red pool of light. Rendered once per boot.
void backdrop(uint32_t* pixels) {
    for (int x = 0; x < Width; ++x) {
        const double t = (x - 1460) / 620.0;
        const double center = 385 - 240*t + 105*std::sin(3.2*t);
        const double size = 136 + 60*t;
        const double light = std::exp(-2.2*t*t);
        for (int y = 0; y < Height; ++y) {
            const double h = (y-360) / 420.0;
            uint32_t c = mix(0xff0c0d12, 0xffaf172c, unsigned(196*light*std::exp(-2*h*h)));
            const double d = std::abs(y-center);
            if (size > 0 && d < size && x > 705) {
                const double opacity = std::min(1.0, (x-705) / 640.0);
                const bool hole = d > size-23 && d < size-11 && x%33 < 18;
                const bool frame = d < size-36 && (x+54)%296 > 15;
                if (!hole) {
                    const auto fill = (d > size-3) ? 0xfffb525e :
                        (frame ? mix(0xff240f1c, 0xffd71934,
                            unsigned(light*(80+115*((x+54)%296)/296.0))) : 0xff120b14);
                    c = mix(c, fill, unsigned(210*opacity));
                }
            }
            pixels[y*Width+x] = c;
        }
    }
}

std::string caption(const Row& row, size_t index) {
    const auto& id = row.key.id;
    // Keep provider URLs, paths and credential-shaped IDs out of the UI.
    const auto code = id.size() <= 20 && id.find_first_not_of("0123456789-") == std::string::npos
        ? id : std::to_string(index+1);
    return std::string(row.key.type == "movie" ? "Film  " : "Episodio  ") + code;
}
} // namespace

bool Canvas::open() {
    image_.reset(new (std::nothrow) uint32_t[Width*Height]);
    background_.reset(new (std::nothrow) uint32_t[Width*Height]);
    const auto bytes = reinterpret_cast<uintptr_t>(hn_font_end)-reinterpret_cast<uintptr_t>(hn_font);
    if (!image_ || !background_ || FT_Init_FreeType(&library_) ||
        FT_New_Memory_Face(library_, hn_font, bytes, 0, &face_)) return false;
    backdrop(background_.get());
    return true;
}

void Canvas::close() {
    if (face_) FT_Done_Face(face_);
    if (library_) FT_Done_FreeType(library_);
    face_ = nullptr;
    library_ = nullptr;
    image_.reset();
    background_.reset();
}

void Canvas::rect(int x, int y, int w, int h, int r, uint32_t color) {
    if (w <= 0 || h <= 0 || x < 0 || y < 0 || x+w > Width || y+h > Height) return;
    r = std::min({r, w/2, h/2});
    for (int i = 0; i < h; ++i) {
        const int d = std::max(0, r-1-std::min(i, h-1-i));
        const int inset = r - static_cast<int>(std::sqrt(r*r-d*d));
        auto* start = pixels()+(y+i)*Width+x;
        std::fill(start+inset, start+w-inset, color);
    }
}

void Canvas::text(int x, int y, int size, uint32_t color, const std::string& value) {
    if (FT_Set_Pixel_Sizes(face_, 0, size)) return;
    // Static Italian strings and numeric labels. Decode UTF-8 Latin-1 accents.
    for (size_t i = 0; i < value.size(); ++i) {
        unsigned code = static_cast<unsigned char>(value[i]);
        if ((code == 0xc2 || code == 0xc3) && i+1 < value.size())
            code = ((code & 31) << 6) | (value[++i]&63);
        if (FT_Load_Char(face_, code, FT_LOAD_RENDER)) continue;
        const auto g = face_->glyph;
        const auto& b = g->bitmap;
        for (unsigned j = 0; j < b.rows; ++j) {
            const int py = y - g->bitmap_top + static_cast<int>(j);
            if (py < 0 || py >= Height) continue;
            for (unsigned k = 0; k < b.width; ++k) {
                const int px = x + g->bitmap_left + static_cast<int>(k);
                if (px < 0 || px >= Width) continue;
                auto& p = pixels()[py*Width+px];
                p = mix(p, color, b.buffer[j*b.pitch+k]);
            }
        }
        x += g->advance.x >> 6;
    }
}

void Canvas::video(LocalPlayer& player) {
    using State = evo::PlaybackState;
    auto state = player.getPlaybackState();
    if (!player.copyFrame(pixels())) std::fill_n(pixels(),Width*Height,0xff08090cu);
    if (state == State::Error) {
        std::memcpy(pixels(),background_.get(),Width*Height*sizeof(uint32_t));
        const char* message = "Decodifica interrotta";
        switch (player.error()) {
            case MediaError::File: message = "Video di prova non disponibile"; break;
            case MediaError::Output: message = "Uscita audio non disponibile"; break;
            case MediaError::Format: message = "File danneggiato o formato non supportato"; break;
            case MediaError::Seek: message = "Posizione non raggiungibile"; break;
            default: break;
        }
        text(110,410,27,Red,"PROVA AUDIO E VIDEO");
        text(108,501,53,White,message);
        text(110,600,29,Muted,"O     Torna alla Home");
        return;
    }
    rect(96,889,1728,128,18,0xff121219);
    rect(130,916,1660,6,3,0xff46454f);
    rect(130,916,int(16.6*player.getPercentage()),6,3,Red);
    text(130,977,29,White,state == State::Opening ? "Apertura..." :
         player.isPaused() ? "X     Riprendi" : state == State::Seeking ? "Ricerca..." : "X     Pausa");
    text(530,977,27,Muted,"Sinistra / Destra     ± 1 s                O     Torna alla Home");
    text(1510,977,25,White,"VIDEO DI PROVA");
}

void Canvas::draw(const Snapshot& data, int focus, bool home, size_t index) {
    std::memcpy(pixels(), background_.get(), Width*Height*sizeof(uint32_t));
    rect(108, 76, 11, 45, 4, Red);
    rect(139, 76, 11, 45, 4, Red);
    rect(116, 94, 26, 10, 4, Red);
    text(172, 113, 41, White, "Home Netflix");
#ifdef HN_TEST_FIXTURES
    text(525, 109, 24, Muted, "DATI DI PROVA");
#endif
    const bool error = data.storage == Storage::Error;
    text(1510, 110, 26, White, error ? "Archivio non disponibile" :
         data.storage == Storage::Local ? "Archivio locale" : "Memoria temporanea");

    if (error) {
        text(108, 440, 68, White, "Archivio non disponibile");
        text(110, 526, 31, Muted, "Controlla lo spazio e i permessi di accesso, poi riavvia l'app.");
        return;
    }
    const char* names[] = {"Continua a guardare", "Download"};
    if (home) {
        text(112, 307, 26, Red, "LA TUA RACCOLTA");
        text(102, 431, 106, White, "Bentornato.");
        text(112, 508, 34, Muted, "Ritrova le tue visioni e controlla i download.");
        for (int i=0; i<2; ++i) {
            const int x = 108+i*868, y = 654;
            const size_t count = i ? data.downloads.size() : data.watching.size();
            rect(x,y,836,230,24,i==focus ? Red : 0xff3a3944);
            const int b = i==focus ? 5 : 2;
            rect(x+b,y+b,836-2*b,230-2*b,24-b,i==focus ? 0xff321c26 : 0xff191a21);
            const auto ink = i==focus ? Red : Muted;
            if (i==0) {
                for (int k=0;k<34;++k) rect(x+48+k,y+64-(34-k)*2/3,1,1+2*((34-k)*2/3),0,ink);
            } else {
                rect(x+61,y+41,6,31,2,ink);
                for (int k=0; k<17; ++k) rect(x+47+k,y+58+k,34-2*k,5,0,ink);
                rect(x+43,y+84,42,5,2,ink);
            }
            text(x+43,y+146,42,White,names[i]);
            text(x+45,y+195,28,Muted,count ? std::to_string(count)+(i ? " in coda" : " in corso")
                                           : (i ? "Nessun download" : "Nessuna visione in corso"));
        }
        text(110, 982, 27, Muted, "Sinistra / Destra     Seleziona                  X     Apri");
        if (data.checkError) text(845,982,26,Red,"Errore di avvio o salvataggio della prova");
        else if (data.checkEnabled) text(845,982,27,White,"Quadrato     Prova audio e video");
    } else {
        const auto& rows = focus ? data.downloads : data.watching;
        text(106, 273, 65, White, names[focus]);
        if (rows.empty()) {
            text(112, 425, 35, Muted, focus ? "La coda dei download è vuota." : "Nessuna visione da riprendere.");
        }
        const auto first = index/5*5;
        for (size_t i=first; i<rows.size() && i<first+5; ++i) {
            const int y = 343 + static_cast<int>(i-first)*114;
            const auto& row = rows[i];
            rect(108,y,1704,98,16,i==index ? 0xff49202b : 0xff191a21);
            if (i==index) rect(108,y+15,7,68,3,Red);
            text(148,y+61,32,White,caption(row,i));
            text(900,y+61,29,Muted,row.detail);
            if (row.percent) {
                rect(1270,y+45,342,8,4,0xff55525b);
                rect(1270,y+45,342*(*row.percent)/100,8,4,Red);
                text(1650,y+61,29,White,std::to_string(*row.percent)+"%");
            }
        }
        text(110,982,27,Muted,rows.size()>1 ? "Su / Giù     Scorri                  O     Indietro" : "O     Indietro");
        if (!rows.empty())
            text(1570,982,27,Muted,std::to_string(index+1)+" / "+std::to_string(rows.size()));
    }
    if (data.limited) text(1000,982,24,Muted,"Vista limitata a 512 elementi per elenco");
}
} // namespace hn
