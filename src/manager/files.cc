// ps5torent+: the file manager (http://<console>:<settings port>/files): browse, make folders, rename, delete, unpack. Added by look198314.
//
// License: GPL-3.0-or-later (like Transmission).

#include "ui_internal.h"
#include "unpack.h"
#include "common/fs_list.h"
#include "ps5tm_files_page.h" // kFilesHtml: src/manager/page/files.html

#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <dirent.h>
#include <mutex>
#include <sys/stat.h>
#include <thread>

namespace ps5tm_ui
{
namespace
{

constexpr long long KeepFree = 512LL << 20; // unpacking stops before the disk is completely full

struct Job
{
    std::mutex mu;
    bool running = false;
    std::string kind;   // extract | delete
    std::string name;   // what is being processed
    std::string result; // "" while running; then ok, cancelled, unsupported, password, space, damaged, unsafe, write
    std::string dest;
    ps5tm_archive::Progress progress;
};

Job g_job;

// A trimmed, normalized path on an allowed disk, with links resolved. The data of the program itself is closed.
// false: not allowed. disk_root: the path is a disk itself (it can be listed, not renamed or deleted).
bool check_path(std::string const& in, std::string& path, bool& disk_root)
{
    std::vector<std::string> comps;
    std::string normalized;
    std::string trimmed;
    if (ps5tm_fs::normalize_common(in, comps, normalized, trimmed, 1000, false) != ps5tm_fs::Code::Ok)
    {
        return false;
    }
    auto allowed = [](std::string const& p)
    {
        auto under = [&p](std::string const& root) { return p == root || p.compare(0, root.size() + 1, root + "/") == 0; };
        if (under("/data/Transmission"))
        {
            return false;
        }
        if (under("/data"))
        {
            return true;
        }
        for (int i = 0; i < 8; ++i)
        {
            if (under("/mnt/ext" + std::to_string(i)) || under("/mnt/usb" + std::to_string(i)))
            {
                return true;
            }
        }
        return false;
    };
    // a link must not lead out of the allowed places: check the real folder that holds the entry, and the entry itself if it is a folder
    char real[PATH_MAX];
    auto const slash = normalized.rfind('/');
    std::string const parent = slash == 0 ? "/" : normalized.substr(0, slash);
    if (!allowed(normalized))
    {
        return false;
    }
    if (comps.size() > 1 && realpath(parent.c_str(), real) != nullptr && !allowed(real) && normalized.compare(0, 5, "/mnt/") != 0)
    {
        return false;
    }
    if (realpath(normalized.c_str(), real) != nullptr && !allowed(real))
    {
        return false;
    }
    path = normalized;
    disk_root = comps.size() == 1 || (comps.size() == 2 && comps[0] == "mnt");
    return true;
}

std::string error_json(char const* code)
{
    return std::string{ "{\"ok\":false,\"error\":\"" } + code + "\"}";
}

std::string list_json(std::string const& path)
{
    DIR* d = opendir(path.c_str());
    if (d == nullptr)
    {
        return error_json("nodir");
    }
    std::string items;
    int count = 0;
    bool truncated = false;
    while (dirent* e = readdir(d))
    {
        std::string const name = e->d_name;
        if (name == "." || name == ".." || (path == "/data" && name == "Transmission"))
        {
            continue;
        }
        struct stat st;
        if (lstat((path + "/" + name).c_str(), &st) != 0)
        {
            continue;
        }
        if (count >= 2000)
        {
            truncated = true;
            break;
        }
        bool const dir = S_ISDIR(st.st_mode);
        items += std::string{ count++ ? "," : "" } + "{\"name\":" + jstr(name) + ",\"dir\":" + jbool(dir) +
                 ",\"size\":" + std::to_string(dir ? 0LL : static_cast<long long>(st.st_size)) +
                 ",\"archive\":" + jbool(S_ISREG(st.st_mode) && ps5tm_archive::is_archive_name(name)) + "}";
    }
    closedir(d);
    return "{\"ok\":true,\"path\":" + jstr(path) + ",\"items\":[" + items + "],\"truncated\":" + jbool(truncated) + "}";
}

char const* result_name(ps5tm_archive::Result r)
{
    using R = ps5tm_archive::Result;
    switch (r)
    {
    case R::Ok: return "ok";
    case R::Cancelled: return "cancelled";
    case R::Unsupported: return "unsupported";
    case R::Password: return "password";
    case R::Space: return "space";
    case R::Damaged: return "damaged";
    case R::Unsafe: return "unsafe";
    case R::Write: return "write";
    }
    return "write";
}

// One job at a time.
bool start_job(char const* kind, std::string const& path, std::string const& password)
{
    std::lock_guard<std::mutex> lock{ g_job.mu };
    if (g_job.running)
    {
        return false;
    }
    g_job.running = true;
    g_job.kind = kind;
    g_job.name = path.substr(path.rfind('/') + 1);
    g_job.result.clear();
    g_job.dest.clear();
    g_job.progress.done = 0;
    g_job.progress.total = 0;
    g_job.progress.cancel = false;
    bool const unpack = g_job.kind == "extract";
    std::thread(
        [unpack, path, password]
        {
            std::string dest;
            char const* result = "ok";
            if (unpack)
            {
                result = result_name(ps5tm_archive::extract(path, password, KeepFree, g_job.progress, dest));
            }
            else if (!ps5tm_archive::remove_tree(path))
            {
                result = "write";
            }
            shim_log("files: %s finished: %s", unpack ? "unpacking" : "deleting", result);
            std::lock_guard<std::mutex> done{ g_job.mu };
            g_job.result = result;
            g_job.dest = dest;
            g_job.running = false;
        })
        .detach();
    return true;
}

std::string status_json()
{
    std::lock_guard<std::mutex> lock{ g_job.mu };
    long long const total = g_job.progress.total.load();
    return std::string{ "{\"ok\":true,\"running\":" } + jbool(g_job.running) + ",\"kind\":" + jstr(g_job.kind) + ",\"name\":" + jstr(g_job.name) +
           ",\"percent\":" + std::to_string(total > 0 ? g_job.progress.done.load() * 100 / total : 0) + ",\"result\":" + jstr(g_job.result) +
           ",\"dest\":" + jstr(g_job.dest) + "}";
}

} // namespace

// Auto power off waits while files are being unpacked or deleted.
bool files_job_running()
{
    std::lock_guard<std::mutex> lock{ g_job.mu };
    return g_job.running;
}

void newyear_fill(std::string& page)
{
    auto const at = page.find("@@NEWYEAR_ON@@");
    if (at != std::string::npos)
    {
        page.replace(at, 14, g_cfg.newyear ? "true" : "false");
    }
}

std::string files_page()
{
    std::string page = kFilesHtml;
    std::string const id = lang_resolve().id;
    auto const at = page.find("@@LANG@@");
    if (at != std::string::npos)
    {
        page.replace(at, 8, id);
    }
    newyear_fill(page);
    return page;
}

void handle_files(int fd, Request const& req)
{
    // the page is always opened by the address of the console: another host name here means a foreign site (DNS rebinding)
    std::string const host = req.host.substr(0, req.host.rfind(':'));
    if (host != "localhost" && host.find_first_not_of("0123456789.") != std::string::npos)
    {
        send_json(fd, 403, "Forbidden", error_json("host"));
        return;
    }
    std::map<std::string, std::string> args;
    if (!parse_flat_json(req.body, args))
    {
        send_json(fd, 400, "Bad Request", error_json("request"));
        return;
    }
    std::string const action = args["action"];
    if (action == "status")
    {
        send_json(fd, 200, "OK", status_json());
        return;
    }
    if (action == "cancel")
    {
        g_job.progress.cancel = true;
        send_json(fd, 200, "OK", "{\"ok\":true}");
        return;
    }
    if (action == "disks")
    {
        send_json(fd, 200, "OK", run_isolated([] { return ps5tm_fs::disks_json(); }, 8, "files"));
        return;
    }
    std::string path;
    bool disk_root = false;
    if (!check_path(args["path"], path, disk_root))
    {
        send_json(fd, 200, "OK", error_json("path"));
        return;
    }
    std::string const name = args["name"];
    bool const good_name = !name.empty() && name.size() <= 255 && name != "." && name != ".." && name.find('/') == std::string::npos &&
                           name != "Transmission";
    struct stat st;
    if (action == "list")
    {
        send_json(fd, 200, "OK", run_isolated([path] { return list_json(path); }, 8, "files"));
    }
    else if (action == "mkdir")
    {
        bool const ok = good_name && mkdir((path + "/" + name).c_str(), 0777) == 0;
        send_json(fd, 200, "OK", ok ? std::string{ "{\"ok\":true}" } : error_json("write"));
    }
    else if (action == "rename")
    {
        std::string const target = path.substr(0, path.rfind('/') + 1) + name;
        bool const ok = !disk_root && good_name && lstat(target.c_str(), &st) != 0 && errno == ENOENT && std::rename(path.c_str(), target.c_str()) == 0;
        send_json(fd, 200, "OK", ok ? std::string{ "{\"ok\":true}" } : error_json("write"));
    }
    else if (action == "delete")
    {
        if (disk_root || lstat(path.c_str(), &st) != 0)
        {
            send_json(fd, 200, "OK", error_json("path"));
        }
        else
        {
            send_json(fd, 200, "OK", start_job("delete", path, "") ? std::string{ "{\"ok\":true}" } : error_json("busy"));
        }
    }
    else if (action == "extract")
    {
        if (stat(path.c_str(), &st) != 0 || !S_ISREG(st.st_mode) || !ps5tm_archive::is_archive_name(path))
        {
            send_json(fd, 200, "OK", error_json("unsupported"));
        }
        else
        {
            send_json(fd, 200, "OK", start_job("extract", path, args["password"]) ? std::string{ "{\"ok\":true}" } : error_json("busy"));
        }
    }
    else
    {
        send_json(fd, 400, "Bad Request", error_json("request"));
    }
}

} // namespace ps5tm_ui
