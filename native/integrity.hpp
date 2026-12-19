#pragma once

#include "transfer.hpp"

namespace hn {

enum class DigestResult { MissingReference, InvalidReference, FileError, HashError, Mismatch, Match };

// Worker-thread operation. The caller must keep the descriptor stable, exclude
// writers and bind the trusted SHA-256 to this exact variant and byte count.
// Matching a local checkpoint alone does not establish source authenticity.
DigestResult verifyBytes(const PartialFile& file, const std::string& volume, int fd,
                         const std::string& expected_sha256);

} // namespace hn
