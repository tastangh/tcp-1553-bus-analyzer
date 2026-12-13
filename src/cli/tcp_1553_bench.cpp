#include "protocol_parser.hpp"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <vector>

int main() {
    const size_t num_packets = 50000;
    std::vector<unsigned char> stream;
    stream.reserve(num_packets * 70);

    for (size_t p = 0; p < num_packets; ++p) {
        unsigned char pkt[70] = {0};
        pkt[0] = 0xAA;
        pkt[1] = 0x55;
        pkt[2] = static_cast<unsigned char>(p & 1u);
        pkt[3] = static_cast<unsigned char>((p % 30) + 1);
        pkt[4] = static_cast<unsigned char>((p % 15) + 1);
        pkt[5] = 16;
        for (int w = 0; w < 16; ++w) {
            pkt[6 + w * 2] = 0x15;
            pkt[6 + w * 2 + 1] = static_cast<unsigned char>(w);
        }
        stream.insert(stream.end(), pkt, pkt + 70);
    }

    const size_t chunks[] = {7, 14, 35, 70, 700};
    std::cout << "chunk_bytes,packets,elapsed_ms,kpps,mb_per_sec\n";
    for (size_t chunk : chunks) {
        ProtocolParser parser;
        size_t decoded = 0;
        const auto t0 = std::chrono::steady_clock::now();
        for (size_t pos = 0; pos < stream.size(); pos += chunk) {
            const int len = static_cast<int>(std::min(chunk, stream.size() - pos));
            parser.parseStream(stream.data() + pos, len, [&](const MessageTransaction&) {
                ++decoded;
            });
        }
        const auto t1 = std::chrono::steady_clock::now();
        const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        const double kpps = (decoded / 1000.0) / (ms / 1000.0);
        const double mbps = (static_cast<double>(stream.size()) / (1024.0 * 1024.0)) / (ms / 1000.0);
        std::cout << chunk << "," << decoded << "," << std::fixed << std::setprecision(3)
                  << ms << "," << kpps << "," << mbps << "\n";
    }
    return 0;
}
