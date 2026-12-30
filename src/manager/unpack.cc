// ps5torent+: unpacking of downloaded archives (libarchive). Added by look198314.
//
// License: GPL-3.0-or-later (like Transmission).

#include "unpack.h"

#include <archive.h>
#include <archive_entry.h>

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <vector>

namespace ps5tm_archive
{
namespace
{

std::string lower(std::string s)
{
    for (auto& c : s)
    {
        if (c >= 'A' && c <= 'Z')
        {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return s;
}

bool ends(std::string const& s, char const* tail)
{
    std::size_t const n = std::strlen(tail);
    return s.size() > n && s.compare(s.size() - n, n, tail) == 0;
}

bool digits(std::string const& s)
{
    return !s.empty() && s.find_first_not_of("0123456789") == std::string::npos;
}

bool exists(std::string const& path)
{
    struct stat st;
    return lstat(path.c_str(), &st) == 0;
}

// The volumes of a split archive in reading order, and the name the destination folder gets.
std::vector<std::string> volumes(std::string const& path, std::string& stem)
{
    auto const slash = path.rfind('/');
    std::string const dir = path.substr(0, slash + 1);
    std::string const name = path.substr(slash + 1);
    std::string const low = lower(name);
    std::vector<std::string> out;

    // name.part1.rar, name.part02.rar ...
    if (ends(low, ".rar"))
    {
        auto const dot = low.rfind(".part", low.size() - 5);
        if (dot != std::string::npos && digits(low.substr(dot + 5, low.size() - 9 - dot)))
        {
            std::size_t const width = low.size() - 9 - dot;
            stem = name.substr(0, dot);
            for (int i = 1; i < 1000; ++i)
            {
                std::string num = std::to_string(i);
                while (num.size() < width)
                {
                    num.insert(0, "0");
                }
                std::string const part = dir + name.substr(0, dot + 5) + num + name.substr(name.size() - 4);
                if (!exists(part))
                {
                    break;
                }
                out.push_back(part);
            }
            return out;
        }
    }
    // name.rar, name.r00, name.r01 ...
    if (ends(low, ".rar"))
    {
        stem = name.substr(0, name.size() - 4);
        out.push_back(path);
        for (int i = 0; i < 100; ++i)
        {
            std::string const part = dir + stem + (i < 10 ? ".r0" : ".r") + std::to_string(i);
            if (!exists(part))
            {
                break;
            }
            out.push_back(part);
        }
        return out;
    }
    // name.7z.001, name.zip.001 ...
    if (ends(low, ".001"))
    {
        std::string const base = name.substr(0, name.size() - 4);
        for (int i = 1; i < 1000; ++i)
        {
            std::string num = std::to_string(i);
            num.insert(0, 3 - num.size(), '0');
            std::string const part = dir + base + "." + num;
            if (!exists(part))
            {
                break;
            }
            out.push_back(part);
        }
        stem = base.substr(0, base.rfind('.') == std::string::npos ? base.size() : base.rfind('.'));
        return out;
    }
    stem = name;
    for (char const* ext : { ".tar.gz", ".tar.xz", ".tgz", ".txz", ".zip", ".7z", ".tar", ".gz", ".xz" })
    {
        if (ends(low, ext))
        {
            stem = name.substr(0, name.size() - std::strlen(ext));
            break;
        }
    }
    out.push_back(path);
    return out;
}

bool valid_utf8(std::string const& s)
{
    std::size_t i = 0;
    while (i < s.size())
    {
        unsigned char const c = static_cast<unsigned char>(s[i]);
        std::size_t const len = c < 0x80 ? 1 : c >= 0xC2 && c <= 0xDF ? 2 : c >= 0xE0 && c <= 0xEF ? 3 : c >= 0xF0 && c <= 0xF4 ? 4 : 0;
        if (len == 0 || i + len > s.size())
        {
            return false;
        }
        for (std::size_t k = 1; k < len; ++k)
        {
            if ((static_cast<unsigned char>(s[i + k]) & 0xC0) != 0x80)
            {
                return false;
            }
        }
        i += len;
    }
    return true;
}

// Names of old Windows ZIP files with Russian or Ukrainian letters are in code page 866.
std::string from_cp866(std::string const& s)
{
    std::string out;
    auto put = [&out](unsigned cp)
    {
        if (cp < 0x80)
        {
            out += static_cast<char>(cp);
        }
        else if (cp < 0x800)
        {
            out += static_cast<char>(0xC0 | (cp >> 6));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        }
        else
        {
            out += static_cast<char>(0xE0 | (cp >> 12));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        }
    };
    static unsigned const tail[16] = { 0x401, 0x451, 0x404, 0x454, 0x407, 0x457, 0x40E, 0x45E, 0xB0, 0x2219, 0xB7, 0x221A, 0x2116, 0xA4, 0x25A0, 0xA0 };
    for (unsigned char const c : s)
    {
        put(c < 0x80 ? c : c < 0xB0 ? 0x410 + (c - 0x80) : c < 0xE0 ? '_' : c < 0xF0 ? 0x440 + (c - 0xE0) : tail[c - 0xF0]);
    }
    return out;
}

// The path of an entry as components below the destination; false: it would leave the destination.
bool safe_parts(std::string name, std::vector<std::string>& parts)
{
    parts.clear();
    std::replace(name.begin(), name.end(), '\\', '/');
    if (name.empty() || name[0] == '/')
    {
        return false;
    }
    std::size_t i = 0;
    while (i <= name.size())
    {
        auto j = name.find('/', i);
        if (j == std::string::npos)
        {
            j = name.size();
        }
        std::string const part = name.substr(i, j - i);
        if (part == "..")
        {
            return false;
        }
        for (unsigned char const c : part)
        {
            if (c < 0x20 || c == 0x7f)
            {
                return false;
            }
        }
        if (!part.empty() && part != ".")
        {
            parts.push_back(part);
        }
        i = j + 1;
    }
    return true;
}

Result errno_result(int e)
{
    return e == ENOSPC || e == EFBIG || e == EDQUOT ? Result::Space : Result::Write;
}

long long free_bytes(std::string const& dir)
{
    struct statvfs sv;
    if (statvfs(dir.c_str(), &sv) != 0)
    {
        return -1;
    }
    return static_cast<long long>(sv.f_bavail) * static_cast<long long>(sv.f_frsize ? sv.f_frsize : sv.f_bsize);
}

Result read_error(archive* a, bool had_password)
{
    char const* const text = archive_error_string(a);
    std::string const s = lower(text ? text : "");
    if (s.find("passphrase") != std::string::npos || s.find("encrypt") != std::string::npos || s.find("decrypt") != std::string::npos)
    {
        return Result::Password;
    }
    return had_password && s.find("crc") != std::string::npos ? Result::Password : Result::Damaged;
}

Result unpack(archive* a, std::string const& dest, std::string const& single_name, bool had_password, long long keep_free, Progress& progress)
{
    long long since_check = 0;
    archive_entry* entry = nullptr;
    for (;;)
    {
        if (progress.cancel.load())
        {
            return Result::Cancelled;
        }
        int const h = archive_read_next_header(a, &entry);
        if (h == ARCHIVE_EOF)
        {
            return Result::Ok;
        }
        if (h < ARCHIVE_WARN)
        {
            return read_error(a, had_password);
        }
        auto const type = archive_entry_filetype(entry);
        if ((type != AE_IFREG && type != AE_IFDIR) || archive_entry_hardlink(entry) != nullptr)
        {
            continue;
        }
        char const* raw = archive_entry_pathname_utf8(entry);
        if (raw == nullptr)
        {
            raw = archive_entry_pathname(entry);
        }
        if (raw == nullptr)
        {
            return Result::Damaged;
        }
        std::string name = raw;
        if (!valid_utf8(name))
        {
            name = from_cp866(name);
        }
        if (!single_name.empty())
        {
            name = single_name; // a plain .gz or .xz: one file without a name of its own
        }
        std::vector<std::string> parts;
        if (!safe_parts(name, parts))
        {
            return Result::Unsafe;
        }
        if (parts.empty())
        {
            continue;
        }
        std::string path = dest;
        for (std::size_t i = 0; i < parts.size(); ++i)
        {
            path += "/" + parts[i];
            if (i + 1 < parts.size() || type == AE_IFDIR)
            {
                struct stat st;
                if (mkdir(path.c_str(), 0777) != 0 && errno != EEXIST)
                {
                    return errno_result(errno);
                }
                if (lstat(path.c_str(), &st) != 0 || !S_ISDIR(st.st_mode))
                {
                    return Result::Unsafe;
                }
            }
        }
        if (type == AE_IFDIR)
        {
            continue;
        }
        // O_EXCL: nothing is ever overwritten (two entries with one name: the first one stays)
        int const fd = open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0666);
        if (fd < 0)
        {
            if (errno == EEXIST)
            {
                continue;
            }
            return errno_result(errno);
        }
        bool const encrypted = archive_entry_is_encrypted(entry) != 0;
        long long end = 0;
        Result result = Result::Ok;
        for (;;)
        {
            void const* block = nullptr;
            size_t size = 0;
            la_int64_t offset = 0;
            int const r = archive_read_data_block(a, &block, &size, &offset);
            if (r == ARCHIVE_EOF)
            {
                break;
            }
            if (r < ARCHIVE_WARN || (r == ARCHIVE_WARN && had_password))
            {
                result = encrypted ? Result::Password : read_error(a, had_password);
                break;
            }
            char const* p = static_cast<char const*>(block);
            std::size_t left = size;
            long long at = offset;
            while (left > 0)
            {
                ssize_t const n = pwrite(fd, p, left, static_cast<off_t>(at));
                if (n <= 0)
                {
                    if (n < 0 && errno == EINTR)
                    {
                        continue;
                    }
                    result = errno_result(n < 0 ? errno : ENOSPC);
                    break;
                }
                p += n;
                at += n;
                left -= static_cast<std::size_t>(n);
            }
            end = std::max(end, static_cast<long long>(offset) + static_cast<long long>(size));
            since_check += static_cast<long long>(size);
            progress.done = std::min<long long>(progress.total.load(), archive_filter_bytes(a, -1));
            if (result != Result::Ok)
            {
                break;
            }
            if (progress.cancel.load())
            {
                result = Result::Cancelled;
                break;
            }
            if (since_check >= (64 << 20))
            {
                since_check = 0;
                long long const free = free_bytes(dest);
                if (free >= 0 && free < keep_free)
                {
                    result = Result::Space;
                    break;
                }
            }
        }
        if (result == Result::Ok && archive_entry_size_is_set(entry))
        {
            long long const size = archive_entry_size(entry);
            if (size > end && ftruncate(fd, static_cast<off_t>(size)) != 0) // a file that ends with a hole
            {
                result = errno_result(errno);
            }
        }
        if (close(fd) != 0 && result == Result::Ok)
        {
            result = errno_result(errno);
        }
        if (result != Result::Ok)
        {
            return result;
        }
    }
}

} // namespace

bool is_archive_name(std::string const& name)
{
    std::string const low = lower(name);
    for (char const* ext : { ".zip", ".rar", ".7z", ".tar", ".tar.gz", ".tgz", ".tar.xz", ".txz", ".gz", ".xz", ".7z.001", ".zip.001" })
    {
        if (ends(low, ext))
        {
            return true;
        }
    }
    return false;
}

bool remove_tree(std::string const& path)
{
    struct stat st;
    if (lstat(path.c_str(), &st) != 0)
    {
        return errno == ENOENT;
    }
    if (!S_ISDIR(st.st_mode))
    {
        return unlink(path.c_str()) == 0;
    }
    std::vector<std::string> names;
    if (DIR* d = opendir(path.c_str()))
    {
        while (dirent* e = readdir(d))
        {
            if (std::strcmp(e->d_name, ".") != 0 && std::strcmp(e->d_name, "..") != 0)
            {
                names.emplace_back(e->d_name);
            }
        }
        closedir(d);
    }
    bool ok = true;
    for (auto const& n : names)
    {
        ok = remove_tree(path + "/" + n) && ok;
    }
    return rmdir(path.c_str()) == 0 && ok;
}

Result extract(std::string const& archive_path, std::string const& password, long long keep_free, Progress& progress, std::string& dest)
{
    std::string stem;
    std::vector<std::string> const parts = volumes(archive_path, stem);
    if (parts.empty())
    {
        return Result::Damaged; // the first volume is missing
    }
    long long total = 0;
    for (auto const& p : parts)
    {
        struct stat st;
        if (stat(p.c_str(), &st) == 0)
        {
            total += st.st_size;
        }
    }
    progress.total = total;
    progress.done = 0;

    std::string const low = lower(archive_path);
    bool const plain = (ends(low, ".gz") && !ends(low, ".tar.gz")) || (ends(low, ".xz") && !ends(low, ".tar.xz"));

    archive* a = archive_read_new();
    archive_read_support_filter_gzip(a);
    archive_read_support_filter_xz(a);
    archive_read_support_format_zip(a);
    archive_read_support_format_rar(a);
    archive_read_support_format_rar5(a);
    archive_read_support_format_7zip(a);
    archive_read_support_format_tar(a);
    archive_read_support_format_gnutar(a);
    if (plain)
    {
        archive_read_support_format_raw(a);
    }
    if (!password.empty())
    {
        archive_read_add_passphrase(a, password.c_str());
    }
    std::vector<char const*> files;
    for (auto const& p : parts)
    {
        files.push_back(p.c_str());
    }
    files.push_back(nullptr);
    if (archive_read_open_filenames(a, files.data(), 256 * 1024) != ARCHIVE_OK)
    {
        archive_read_free(a);
        return Result::Unsupported;
    }

    std::string const base = archive_path.substr(0, archive_path.rfind('/') + 1) + (stem.empty() || stem[0] == '.' ? "unpacked" : stem);
    dest = base;
    int n = 2;
    while (mkdir(dest.c_str(), 0777) != 0)
    {
        if (errno != EEXIST || n > 99)
        {
            Result const r = errno_result(errno);
            archive_read_free(a);
            dest.clear();
            return r;
        }
        dest = base + " (" + std::to_string(n++) + ")";
    }

    Result const result = unpack(a, dest, plain ? stem : std::string{}, !password.empty(), keep_free, progress);
    archive_read_free(a);
    if (result != Result::Ok)
    {
        remove_tree(dest);
        dest.clear();
    }
    return result;
}

} // namespace ps5tm_archive
