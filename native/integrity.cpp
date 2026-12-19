#include "integrity.hpp"
#include <cerrno>
#include <memory>
#include <new>
#include <openssl/evp.h>
#include <unistd.h>
#include <sys/stat.h>

namespace hn {
namespace {
int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
} // namespace

DigestResult verifyFile(int fd, Bytes size, const std::string& expected_sha256) {
    if (expected_sha256.empty()) return DigestResult::MissingReference;
    unsigned char expected[32];
    if (expected_sha256.size() != 2 * sizeof expected) return DigestResult::InvalidReference;
    for (size_t i = 0; i < sizeof expected; ++i) {
        const auto high = hexDigit(expected_sha256[2 * i]);
        const auto low = hexDigit(expected_sha256[2 * i + 1]);
        if (high < 0 || low < 0) return DigestResult::InvalidReference;
        expected[i] = static_cast<unsigned char>(16 * high + low);
    }

    const auto correctSize = [=] {
        struct stat st{};
        return fstat(fd,&st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0 &&
               static_cast<Bytes>(st.st_size) == size;
    };
    if (!correctSize()) return DigestResult::FileError;
    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> hash(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    constexpr size_t block = 32 * 1024;
    std::unique_ptr<unsigned char[]> buffer(new (std::nothrow) unsigned char[block]);
    if (!hash || !buffer || EVP_DigestInit_ex(hash.get(), EVP_sha256(), nullptr) != 1)
        return DigestResult::HashError;

    Bytes offset = 0;
    while (offset < size) {
        const auto left = size - offset;
        const auto n = pread(fd, buffer.get(), left < block ? left : block, static_cast<off_t>(offset));
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return DigestResult::FileError;
        if (EVP_DigestUpdate(hash.get(), buffer.get(), static_cast<size_t>(n)) != 1)
            return DigestResult::HashError;
        offset += static_cast<Bytes>(n);
    }
    if (!correctSize()) return DigestResult::FileError;
    unsigned char actual[EVP_MAX_MD_SIZE];
    unsigned int length = 0;
    if (EVP_DigestFinal_ex(hash.get(), actual, &length) != 1 || length != sizeof expected)
        return DigestResult::HashError;
    for (size_t i = 0; i < sizeof expected; ++i)
        if (actual[i] != expected[i]) return DigestResult::Mismatch;
    return DigestResult::Match;
}

DigestResult verifyBytes(const PartialFile& file, const std::string& volume, int fd,
                         const std::string& expected_sha256) {
    const auto state = inspectPartial(file, volume, fd);
    if (state != PartialState::NeedsIntegrityCheck && state != PartialState::NeedsRevalidation)
        return DigestResult::FileError;
    return verifyFile(fd,file.committed,expected_sha256);
}

} // namespace hn
