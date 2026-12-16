#pragma once

int common_checksum(int x) { return (x * 7) & 0xff; }

int load_packet(const char* pkt);

extern "C" int c_hook(int value);

void run_alpha(const char* msg);
void run_beta(const char* code);
