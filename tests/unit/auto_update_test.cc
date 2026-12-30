// The automatic update of src/manager/updater.cc without the rest of the manager (run by auto_update_test.py; paths are moved with sed).
#include "ui_internal.h"
#include <cstdarg>
#include <cstdio>
Ps5tmConfig g_cfg;
extern "C" void shim_log(char const* f, ...) { va_list a; va_start(a, f); std::printf("log: "); std::vprintf(f, a); std::puts(""); std::fflush(stdout); va_end(a); }
char const* ps5tm_version(void) { return std::getenv("T_VERSION"); }
std::string ps5tm_tr(char const* k, std::initializer_list<std::string> a) { return std::string{ k } + " " + (a.size() ? *a.begin() : ""); }
void ps5tm_announce(bool, char const* t) { std::printf("announce: %s\n", t); std::fflush(stdout); }
void ps5tm_exit_now() { std::puts("EXIT"); std::fflush(stdout); _exit(0); }
Ps5tmDaemonInfo ps5tm_daemon_info() { return {}; }
Ps5tmSleepInfo ps5tm_sleep_info() { Ps5tmSleepInfo s; s.phase = "idle"; return s; }
namespace ps5tm_ui
{
static int g_polls = 0;
bool files_job_running() { return std::getenv("T_BUSY") && ++g_polls < 3; } // busy for the first two questions
}
int main()
{
    g_cfg.update_auto = !std::getenv("T_NO_AUTO");
    g_cfg.update_check = !std::getenv("T_NO_CHECK");
    ps5tm_ui::updater_auto_start();
    std::this_thread::sleep_for(std::chrono::seconds(std::atoi(std::getenv("T_SECONDS"))));
    std::printf("status: %s\n", ps5tm_ui::updater_status_json().c_str());
    std::fflush(stdout);
    _exit(0);
}
