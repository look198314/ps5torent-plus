// The icon installation (src/manager/icon.cc) with a simulated console: run by icon_test.py, which moves the paths into a temporary folder.
#include "ui_internal.h"
#include <cstdarg>
#include <iostream>
Ps5tmConfig g_cfg;
std::atomic<int> g_settings_port_actual{ 9092 };
static std::string calls, mode;
extern "C" void shim_log(char const* f, ...) { va_list a; va_start(a, f); std::vprintf(f, a); va_end(a); std::puts(""); }
extern "C" size_t ps5tm_icon_helper_size(void) { return 1; }
extern "C" char const* ps5tm_version(void) { return "test"; }
extern "C" int ps5tm_find_pid(char const*) { return 0; }
void ps5tm_notify_text(char const*) {}
void ps5tm_journal_add(char const*, int) {}
bool ps5tm_config_save() { return true; }
std::string ps5tm_tr(char const* k, std::initializer_list<std::string>) { return k; }
static void wipe() { using namespace ps5tm_ui; std::remove(IconParam); std::remove(IconFile); std::remove(IconSceSys); std::remove(IconDir); }
static void answer(char const* t) { FILE* f = std::fopen(ps5tm_ui::IconResultFile, "w"); std::fputs(t, f); std::fclose(f); }
extern "C" int ps5tm_launch_elf(char const*, size_t, char*, size_t)
{
    char cmd[32] = {};
    FILE* f = std::fopen(ps5tm_ui::IconRequestFile, "r"); std::fgets(cmd, sizeof(cmd), f); std::fclose(f);
    calls += std::string{ cmd } + ";";
    if (std::string{ cmd } == "remove" && mode == "unknown") { answer("error: app removal: 0x80990015\n"); return 0; }
    if (std::string{ cmd } == "remove" && mode == "late") std::thread([] { sleep(2); wipe(); }).detach(); // the system deletes the folder later
    else if (std::string{ cmd } == "remove") wipe();
    if (std::string{ cmd } == "install") mkdir(ps5tm_ui::IconMeta, 0755); else std::remove(ps5tm_ui::IconMeta);
    answer("ok\n");
    return 0;
}
int main()
{
    using namespace ps5tm_ui;
    bool bad = false;
    auto run = [&](char const* name, char const* m, bool automatic, std::string const& want) {
        mode = m; calls.clear();
        icon_start("install", name, false, automatic);
        while (g_icon_busy) usleep(50000);
        sleep(3);
        struct stat a, b;
        bool const ok = calls == want && icon_installed() && stat(IconParam, &a) == 0 && stat(IconFile, &b) == 0 && g_icon_error[0] == 0;
        std::printf("%s %s: %s %s\n", ok ? "ok  " : "FAIL", name, calls.c_str(), g_icon_error);
        bad = bad || !ok;
    };
    run("first start", "", true, "install;");
    run("next start: nothing to do", "", true, "");
    run("the button registers again", "", false, "remove;install;");
    run("the system does not know the app", "unknown", false, "remove;install;");
    run("the folder is deleted late", "late", false, "remove;install;");
    std::remove(IconMeta);
    run("lost by the system: repaired by itself", "", true, "remove;install;");
    std::remove(IconMeta);
    run("... once per version", "", true, "");
    std::remove(IconAutoFile);
    FILE* f = std::fopen(IconAttemptFile, "w"); std::fclose(f);
    run("an unfinished attempt: tried again by itself", "", true, "remove;install;");
    std::puts(bad ? "FAILED" : "all passed");
    return bad;
}
