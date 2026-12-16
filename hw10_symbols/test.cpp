#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <dlfcn.h>
#include "packet_utils.hpp"

namespace {

std::string run_cmd_capture(const char* cmd) {
    FILE* pipe = popen(cmd, "r");
    if (!pipe) {
        return "";
    }
    std::string out;
    char buf[512];
    while (std::fgets(buf, sizeof(buf), pipe) != nullptr) {
        out += buf;
    }
    pclose(pipe);
    return out;
}

} // namespace

int main() {
    // Verification of the general checksum function
    assert(common_checksum(3) == ((3 * 7) & 0xff));
    assert(common_checksum(5) == ((5 * 7) & 0xff));

    // Verification of load_packet with the expected signature
    assert(load_packet("PING") == 0);

    // Repeated calls to run_alpha and run_beta: verifying that there are
    // no crashes or cross-interference when accessing the libraries again.
    run_alpha("HELLO");
    run_beta("42");
    run_alpha("SECOND_ALPHA");
    run_beta("99");

    // Testing external C-hook: c_hook(10) -> 11
    assert(c_hook(10) == 11);

    // Testing dlsym: missing symbol vs. actual plugin_tick
    void* handle = dlopen("./libalpha.so", RTLD_NOW);
    assert(handle != nullptr);

    dlerror();
    void* missing = dlsym(handle, "nonexistent_symbol");
    assert(missing == nullptr);
    assert(dlerror() != nullptr);

    dlerror();
    using tick_fn = int (*)(int);
    auto fn = reinterpret_cast<tick_fn>(dlsym(handle, "plugin_tick"));
    const char* err = dlerror();
    assert(err == nullptr);
    assert(fn != nullptr);
    assert(fn(5) == 6);

    dlclose(handle);

    // Checking dynamic symbols using nm -D
    std::string alpha_syms = run_cmd_capture("nm -D ./libalpha.so 2>/dev/null");
    std::string beta_syms  = run_cmd_capture("nm -D ./libbeta.so 2>/dev/null");

    if (!alpha_syms.empty()) {
        assert(alpha_syms.find("parse_packet") == std::string::npos);
        assert(alpha_syms.find("g_mode") == std::string::npos);
        assert(alpha_syms.find(" c_hook") != std::string::npos);
        assert(alpha_syms.find(" plugin_tick") != std::string::npos);
    }

    if (!beta_syms.empty()) {
        assert(beta_syms.find("parse_packet") == std::string::npos);
        assert(beta_syms.find("g_mode") == std::string::npos);
        assert(beta_syms.find(" c_hook") == std::string::npos);
	assert(beta_syms.find(" c_flag") == std::string::npos);
    }

    std::printf("All TESTS PASSED\n");
    return 0;
}
