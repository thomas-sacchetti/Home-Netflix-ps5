#include "transfer.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
#include <string>

using namespace hn;

static void testSpace() {
    const auto volume = probeSpace("/tmp");
    assert(volume.available && *volume.available > 0 && !volume.read_only);
    assert(!probeSpace("/tmp/hn-missing-volume").available);
    assert(!probeSpace(std::string("/tmp\0other", 10)).available);
    assert(checkSpace({}, 0, 1, 0) == WriteDecision::UnknownSpace);
    assert(checkSpace({500, true}, 0, 1, 0) == WriteDecision::ReadOnly);
    assert(checkSpace({500, false}, 50, 400, 50) == WriteDecision::Allowed);
    assert(checkSpace({500, false}, 51, 400, 50) == WriteDecision::Insufficient);
    const auto max = std::numeric_limits<Bytes>::max();
    assert(checkSpace({max, false}, 0, max, 1) == WriteDecision::Insufficient);
}

static void testMetrics() {
    const auto metrics = measureTransfer(4000, 10000, 2000, 500);
    assert(metrics.percent == 40 && metrics.bytes_per_second == 4000);
    assert(metrics.seconds_left == 1.5);
    assert(!measureTransfer(100, std::nullopt, 100, 1).percent);
    assert(!measureTransfer(100, std::nullopt, 100, 1).seconds_left);
    assert(!measureTransfer(100, 500, 0, 10).seconds_left);
    assert(!measureTransfer(100, 500, 10, 0).bytes_per_second);
    assert(!measureTransfer(100, 99, 50, 1000).percent);
    assert(measureTransfer(100, 100, 10, 1).percent == 99);
}

static void testResume() {
    const MediaKey key{"episode", "123-4"};
    const PartialFile partial{key, "fixture-volume", "\"v1\"", 4, 8};
    const RemoteAccess access{key, true, true, false, true};
    const RangeReply valid{206, partial.etag, 4, 7, 8, 4, true};

    auto result = [&](const RangeReply& reply) {
        return checkResume(partial, access, partial.volume_id, 4, reply);
    };
    for (auto status : {200, 401, 403, 416, 503}) {
        auto changed = valid;
        changed.status = status;
        if (status == 200) assert(result(changed) == ResumeDecision::RestartRequired);
        if (status == 401 || status == 403) assert(result(changed) == ResumeDecision::AccessDenied);
        if (status == 416) assert(result(changed) == ResumeDecision::ReviewPartial);
        if (status == 503) assert(result(changed) == ResumeDecision::RetryLater);
    }
    for (int field = 0; field < 7; ++field) {
        auto changed = valid;
        switch (field) {
        case 0: changed.etag = "\"v2\""; break;
        case 1: changed.first = 0; break;
        case 2: changed.last = 3; break;
        case 3: changed.last = 8; break;
        case 4: changed.total = 9; break;
        case 5: changed.body_size = 3; break;
        case 6: changed.identity_encoding = false; break;
        }
        assert(result(changed) == ResumeDecision::RestartRequired);
    }
    for (const char* tag : {"", "W/\"v1\"", "\"line\nbreak\"", "plain"}) {
        auto old = partial;
        auto reply = valid;
        reply.etag = old.etag = tag;
        assert(checkResume(old, access, partial.volume_id, 4, reply) != ResumeDecision::Append);
    }
    auto denied = access;
    denied.session_valid = false;
    assert(checkResume(partial, denied, partial.volume_id, 4, valid) == ResumeDecision::AccessDenied);
    assert(checkResume(partial, access, "other", 4, valid) == ResumeDecision::WrongVolume);
    assert(checkResume(partial, access, partial.volume_id, 3, valid) == ResumeDecision::ReviewPartial);

    // All bytes are synthetic. The container starts with a fresh tmpfs.
    const char* path = "/tmp/hn-test.part";
    auto* f = std::fopen(path, "wbx");
    assert(f && std::fwrite("abcd", 1, 4, f) == 4 && std::fclose(f) == 0);
    f = std::fopen(path, "r+b");
    assert(f && std::fseek(f, 0, SEEK_END) == 0);
    const auto bytes = std::ftell(f);
    assert(bytes == 4);
    assert(checkResume(partial, access, partial.volume_id, bytes, valid) == ResumeDecision::Append);
    assert(checkSpace(probeSpace("/tmp"), 0, valid.body_size, 0) == WriteDecision::Allowed);
    assert(std::fwrite("efgh", 1, 4, f) == 4 && std::fclose(f) == 0);
    f = std::fopen(path, "rb");
    char content[9] = {};
    assert(f && std::fread(content, 1, sizeof content, f) == 8);
    assert(std::string(content) == "abcdefgh" && std::fclose(f) == 0);
    assert(std::rename(path, "/tmp/hn-test.complete") == 0);
}

int main() {
    testSpace();
    testMetrics();
    testResume();
    std::puts("PASS: space, metrics, partial transfer and synthetic range responses");
}
