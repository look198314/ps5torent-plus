// ps5torent+: unpacking of downloaded archives (libarchive). Added by look198314.
//
// License: GPL-3.0-or-later (like Transmission).
#pragma once

#include <atomic>
#include <string>

namespace ps5tm_archive
{

struct Progress
{
    std::atomic<long long> done{ 0 };  // bytes of the archive read so far
    std::atomic<long long> total{ 0 }; // bytes of the archive (all volumes)
    std::atomic<bool> cancel{ false };
};

enum class Result
{
    Ok,
    Cancelled,
    Unsupported, // not an archive that can be read
    Password,    // encrypted: no password, a wrong one, or a kind of encryption that is not supported
    Space,       // the disk is full or the file does not fit the file system
    Damaged,
    Unsafe,      // an entry tries to leave the destination folder
    Write
};

bool is_archive_name(std::string const& name);

// Unpacks into a NEW folder next to the archive (never over existing files). Only folders and regular files are
// created; links and devices are skipped. On failure the new folder is removed. dest: the folder that was created.
Result extract(std::string const& archive_path, std::string const& password, long long keep_free, Progress& progress, std::string& dest);

// Removes a file or a folder with its content. Links are removed, never followed.
bool remove_tree(std::string const& path);

} // namespace ps5tm_archive
