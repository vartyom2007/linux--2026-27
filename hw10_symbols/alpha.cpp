#include <cstdio>
#include "packet_utils.hpp"


static int g_mode = 10;
extern "C" int c_flag = 1;

static int parse_packet(const char* pkt) {
    std::printf("[alpha] parse packet: %s (g_mode=%d)\n", pkt, g_mode);
    return 1;
}

extern "C" int c_hook(int value) {
    std::printf("[alpha] c_hook: %d (c_flag=%d)\n", value, c_flag);
    return value + 1;
}

extern "C" int plugin_tick(int step) {
    return step + 1;
}

void run_alpha(const char* msg) {
    std::printf("[alpha] checksum=%d\n", common_checksum(3));
    parse_packet(msg);
    c_hook(10);
}
