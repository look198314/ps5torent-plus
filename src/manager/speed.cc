// ps5torent+: the speed test (http://<console>:<settings port>/speed): what limits a download, the network, the drive or the program. Added by look198314.
//
// License: GPL-3.0-or-later (like Transmission).

#include "ui_internal.h"
#include "ps5tm_speed_page.h" // kSpeedHtml: src/manager/page/speed.html

#include <atomic>
#include <chrono>
#include <cstdio>
#include <curl/curl.h>
#include <fcntl.h>
#include <mutex>
#include <thread>
#include <unistd.h>
#include <vector>

namespace ps5tm_ui
{
namespace
{

// Plain http: the encryption must not be part of the measurement.
constexpr char const* TestUrl = "http://releases.ubuntu.com/26.04/ubuntu-26.04.1-desktop-amd64.iso";
constexpr char const* DiskFile = "/data/Transmission/speedtest.tmp";
constexpr int NetSeconds = 6;
constexpr int PeerBuffer = 512 * 1024; // what the daemon asks for its connections (patches/transmission/0015)
constexpr int BigBuffer = 1024 * 1024;

std::mutex g_mu;
bool g_running = false;
std::string g_stage; // net1 | net1b | net8 | net24 | disk | done, "" before the first test
double g_net1 = 0;
double g_net1b = 0; // one connection with a big receive buffer
double g_net8 = 0;
double g_net24 = 0; // 24 connections with the buffer of the daemon
double g_disk = 0;
int g_rcvbuf = 0;
int g_rcvbig = 0; // what the system gave for BigBuffer
std::string g_error;

using Clock = std::chrono::steady_clock;

struct Load
{
    std::atomic<long long> bytes{ 0 };
    Clock::time_point end;
};

size_t count_bytes(char*, size_t size, size_t n, void* user)
{
    auto* const load = static_cast<Load*>(user);
    if (Clock::now() >= load->end)
    {
        return 0; // the time is over: stop the transfer
    }
    load->bytes += static_cast<long long>(size * n);
    return size * n;
}

// Asks for a receive buffer, half as much while the system refuses. Returns what the socket has in the end.
int set_receive_buffer(int fd, int wanted)
{
    for (int size = wanted; size > 64 * 1024 && setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &size, sizeof(size)) != 0; size /= 2)
    {
    }
    int got = 0;
    socklen_t len = sizeof(got);
    return getsockopt(fd, SOL_SOCKET, SO_RCVBUF, &got, &len) == 0 ? got : 0;
}

int buffer_callback(void* user, curl_socket_t fd, curlsocktype)
{
    set_receive_buffer(static_cast<int>(fd), *static_cast<int*>(user)); // before connect()
    return CURL_SOCKOPT_OK;
}

// MB/s over `connections` parallel downloads, each from its own place of the file.
double measure_net(int connections, int buffer, std::string& error) // buffer: 0 = as the system gives
{
    Load load;
    auto const start = Clock::now();
    load.end = start + std::chrono::seconds(NetSeconds);
    std::mutex mu;
    std::vector<std::thread> threads;
    for (int i = 0; i < connections; ++i)
    {
        threads.emplace_back(
            [i, buffer, &load, &mu, &error]
            {
                CURL* const curl = curl_easy_init();
                if (curl == nullptr)
                {
                    return;
                }
                char const* const env = std::getenv("PS5TM_SPEED_URL"); // test hook
                std::string const range = std::to_string(i % 10 * 600000000LL + i / 10 * 90000000LL) + "-";
                int wanted = buffer;
                curl_easy_setopt(curl, CURLOPT_URL, env ? env : TestUrl);
                curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
                curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);
                curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
                curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 6L);
                curl_easy_setopt(curl, CURLOPT_TIMEOUT, static_cast<long>(NetSeconds + 4));
                curl_easy_setopt(curl, CURLOPT_BUFFERSIZE, 262144L);
                curl_easy_setopt(curl, CURLOPT_RANGE, range.c_str());
                curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, count_bytes);
                curl_easy_setopt(curl, CURLOPT_WRITEDATA, &load);
                if (wanted > 0)
                {
                    curl_easy_setopt(curl, CURLOPT_SOCKOPTFUNCTION, buffer_callback);
                    curl_easy_setopt(curl, CURLOPT_SOCKOPTDATA, &wanted);
                }
                if (access("/data/Transmission/transmission/cacert.pem", R_OK) == 0)
                {
                    curl_easy_setopt(curl, CURLOPT_CAINFO, "/data/Transmission/transmission/cacert.pem");
                }
                CURLcode const rc = curl_easy_perform(curl);
                if (rc != CURLE_OK && rc != CURLE_WRITE_ERROR && rc != CURLE_OPERATION_TIMEDOUT)
                {
                    std::lock_guard<std::mutex> lock{ mu };
                    error = curl_easy_strerror(rc);
                }
                curl_easy_cleanup(curl);
            });
    }
    for (auto& t : threads)
    {
        t.join();
    }
    double const seconds = std::min<double>(NetSeconds, std::chrono::duration<double>(Clock::now() - start).count());
    if (load.bytes.load() == 0 && error.empty())
    {
        error = "no data";
    }
    return seconds > 0 ? static_cast<double>(load.bytes.load()) / 1e6 / seconds : 0;
}

double measure_disk(std::string& error)
{
    int const fd = open(DiskFile, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0)
    {
        error = "cannot create the test file";
        return 0;
    }
    std::vector<char> const block(1 << 20, 'x');
    auto const start = Clock::now();
    int done = 0;
    while (done < 512 && write(fd, block.data(), block.size()) == static_cast<ssize_t>(block.size()))
    {
        ++done;
    }
    fsync(fd);
    double const seconds = std::chrono::duration<double>(Clock::now() - start).count();
    close(fd);
    unlink(DiskFile);
    return seconds > 0 ? done * 1.048576 / seconds : 0;
}

void stage(char const* name)
{
    std::lock_guard<std::mutex> lock{ g_mu };
    g_stage = name;
}

std::string num(double v)
{
    char b[32];
    std::snprintf(b, sizeof(b), "%.1f", v);
    return b;
}

} // namespace

bool speed_start()
{
    {
        std::lock_guard<std::mutex> lock{ g_mu };
        if (g_running)
        {
            return false;
        }
        g_running = true;
        g_stage = "net1";
        g_net1 = g_net1b = g_net8 = g_net24 = g_disk = 0;
        g_error.clear();
    }
    std::thread(
        []
        {
            int rcv = 0;
            int big = 0;
            socklen_t len = sizeof(rcv);
            int const s = socket(AF_INET, SOCK_STREAM, 0);
            if (s >= 0)
            {
                getsockopt(s, SOL_SOCKET, SO_RCVBUF, &rcv, &len);
                big = set_receive_buffer(s, BigBuffer);
                close(s);
            }
            std::string error;
            double const one = measure_net(1, 0, error);
            stage("net1b");
            double const one_big = measure_net(1, BigBuffer, error);
            stage("net8");
            double const eight = measure_net(8, 0, error);
            stage("net24");
            double const many = measure_net(24, PeerBuffer, error);
            stage("disk");
            std::string disk_error;
            double const disk = measure_disk(disk_error);
            shim_log("speed test: 1 connection %.1f MB/s, with a big buffer %.1f, 8 connections %.1f, 24 connections %.1f, disk %.1f MB/s, TCP buffer %d, big %d, error '%s'", one, one_big, eight, many, disk, rcv, big, error.c_str());
            std::lock_guard<std::mutex> lock{ g_mu };
            g_net1 = one;
            g_net1b = one_big;
            g_net8 = eight;
            g_net24 = many;
            g_disk = disk;
            g_rcvbuf = rcv;
            g_rcvbig = big;
            g_error = !error.empty() ? error : disk_error;
            g_stage = "done";
            g_running = false;
        })
        .detach();
    return true;
}

std::string speed_json()
{
    std::string perf = read_file_tail("/data/Transmission/transmission/perf.json", 400);
    if (perf.empty() || perf[0] != '{' || perf.find('}') == std::string::npos)
    {
        perf = "null";
    }
    std::lock_guard<std::mutex> lock{ g_mu };
    return std::string{ "{\"running\":" } + jbool(g_running) + ",\"stage\":" + jstr(g_stage) + ",\"net1\":" + num(g_net1) + ",\"net1b\":" + num(g_net1b) + ",\"net8\":" + num(g_net8) + ",\"net24\":" + num(g_net24) + ",\"disk\":" + num(g_disk) +
           ",\"rcvbuf\":" + std::to_string(g_rcvbuf) + ",\"rcvbig\":" + std::to_string(g_rcvbig) + ",\"error\":" + jstr(g_error) + ",\"now\":" + std::to_string(static_cast<long long>(std::time(nullptr))) + ",\"load\":" + perf + "}";
}

std::string speed_page()
{
    std::string page = kSpeedHtml;
    auto const at = page.find("@@LANG@@");
    if (at != std::string::npos)
    {
        page.replace(at, 8, lang_resolve().id);
    }
    newyear_fill(page);
    return page;
}

} // namespace ps5tm_ui
