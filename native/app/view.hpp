#pragma once
#include "download_queue.hpp"
#include "watch_store.hpp"
#include <memory>
#include <vector>

struct FT_LibraryRec_;
struct FT_FaceRec_;

namespace hn {
class LocalPlayer;

constexpr int Width = 1920, Height = 1080;
enum class Storage { Local, Temporary, Error };
struct Row {
    MediaKey key;
    std::string detail;
    std::optional<int> percent;
};
struct Snapshot {
    Storage storage = Storage::Error;
    std::vector<Row> watching;
    std::vector<Row> downloads;
    bool limited = false;
    bool checkEnabled = false, checkError = false;
};

class Canvas {
public:
    bool open();
    void close();
    ~Canvas() { close(); }
    uint32_t* pixels() { return image_.get(); }
    void draw(const Snapshot& data, int focus, bool home, size_t index);
    void video(LocalPlayer& player);
private:
    std::unique_ptr<uint32_t[]> image_;
    std::unique_ptr<uint32_t[]> background_;
    FT_LibraryRec_* library_ = nullptr;
    FT_FaceRec_* face_ = nullptr;
    void rect(int x, int y, int w, int h, int r, uint32_t color);
    void text(int x, int y, int size, uint32_t color, const std::string& value);
};

} // namespace hn
