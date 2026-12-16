#include <cstdio>
#include <dlfcn.h>
#include <stdexcept>
#include <string>
#include "packet_utils.hpp"

int main() {
    run_alpha("HELLO");
    run_beta("42");

    void* handle = dlopen("./libalpha.so", RTLD_LAZY);
    if (!handle) {
      throw std::runtime_error(std::string("dlopen failed: ") + dlerror());
    }

    dlerror();
    using tick_fn = int (*)(int);
    auto fn = reinterpret_cast<tick_fn>(dlsym(handle, "plugin_tick"));
    const char* err = dlerror();
    if (err != nullptr || fn == nullptr) {
      std::string msg = err ? err : "dlsym returned nullptr";
      dlclose(handle);
      throw std::runtime_error("dlsym failed for plugin_tick: " + msg);
    }

    std::printf("[dlsym] plugin_tick(5) = %d\n", fn(5));
    dlclose(handle);
    
    int res = load_packet("TEST");
    return res;
}
