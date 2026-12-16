#include <cstdio>
#include "packet_utils.hpp"

static int g_mode = 999;

static int c_flag = 200;

int load_packet(const char* pkt) {
    std::printf("[beta] load_packet(pkt): %s\n", pkt);
    return 0;
}

static int beta_c_hook(int value) {
    std::printf("[beta] c_hook: %d (c_flag=%d)\n", value, c_flag);
    return value * 10;
}

static int parse_packet(const char* pkt) {
    std::printf("[beta] parse_packet: %s (g_mode=%d)\n", pkt, g_mode);
    return 2;
}

void run_beta(const char* code) {
    std::printf("[beta] checksum=%d\n", common_checksum(5));
    int res = parse_packet(code);
    std::printf("[beta] result: %d\n", res);
    beta_c_hook(20);
}
