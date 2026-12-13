#include "protocol_parser.hpp"

#include <arpa/inet.h>
#include <cassert>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
#include <vector>

static std::vector<unsigned char> encodePacket(
    uint8_t mode, uint8_t rt, uint8_t sa, uint8_t wc, const std::vector<uint16_t>& words) {
    std::vector<unsigned char> pkt(70, 0x00);
    pkt[0] = 0xAA;
    pkt[1] = 0x55;
    pkt[2] = mode;
    pkt[3] = rt;
    pkt[4] = sa;
    pkt[5] = wc;
    for (size_t i = 0; i < words.size() && i < 32; ++i) {
        pkt[6 + i * 2] = static_cast<unsigned char>((words[i] >> 8) & 0xFFu);
        pkt[6 + i * 2 + 1] = static_cast<unsigned char>(words[i] & 0xFFu);
    }
    return pkt;
}

static void testFragmentationAndResync() {
    ProtocolParser parser;
    std::vector<MessageTransaction> decoded;

    // Prepend 3 garbage bytes, then a valid RX packet (4 words), then a WC=0 (32-word) TX packet
    std::vector<unsigned char> stream = {0xDE, 0xAD, 0xBE};
    auto p1 = encodePacket(0x00, 5, 12, 4, {0x1553, 0xCAFE, 0xBABE, 0x0001});
    std::vector<uint16_t> w32(32);
    for (size_t i = 0; i < 32; ++i) w32[i] = static_cast<uint16_t>(0x2000u + i);
    auto p2 = encodePacket(0x01, 17, 3, 0, w32);

    stream.insert(stream.end(), p1.begin(), p1.end());
    stream.insert(stream.end(), p2.begin(), p2.end());

    // Feed in fragmented 11-byte chunks
    for (size_t pos = 0; pos < stream.size(); pos += 11) {
        int len = static_cast<int>(std::min<size_t>(11, stream.size() - pos));
        parser.parseStream(stream.data() + pos, len, [&](const MessageTransaction& m) {
            decoded.push_back(m);
        });
    }

    assert(decoded.size() == 2);
    assert(decoded[0].cmd1_valid);
    assert(((decoded[0].cmd1 >> 11) & 0x1Fu) == 5);
    assert(((decoded[0].cmd1 >> 10) & 0x1u) == 0);
    assert(((decoded[0].cmd1 >> 5) & 0x1Fu) == 12);
    assert(decoded[0].data_words.size() == 4);
    assert(decoded[0].data_words[0] == 0x1553 && decoded[0].data_words[1] == 0xCAFE);

    assert(decoded[1].cmd1_valid);
    assert(((decoded[1].cmd1 >> 11) & 0x1Fu) == 17);
    assert(((decoded[1].cmd1 >> 10) & 0x1u) == 1);
    assert(decoded[1].data_words.size() == 32);
    assert(decoded[1].data_words[31] == 0x201F);
}

static void testTcpLoopbackStreaming() {
    int srv = ::socket(AF_INET, SOCK_STREAM, 0);
    assert(srv >= 0);
    int opt = 1;
    ::setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0; // ephemeral port
    assert(::bind(srv, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0);
    assert(::listen(srv, 1) == 0);

    socklen_t len = sizeof(addr);
    assert(::getsockname(srv, reinterpret_cast<sockaddr*>(&addr), &len) == 0);
    const uint16_t port = ntohs(addr.sin_port);

    std::thread sender([port]() {
        int cli = ::socket(AF_INET, SOCK_STREAM, 0);
        assert(cli >= 0);
        sockaddr_in dst{};
        dst.sin_family = AF_INET;
        dst.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        dst.sin_port = htons(port);
        assert(::connect(cli, reinterpret_cast<sockaddr*>(&dst), sizeof(dst)) == 0);
        for (uint8_t rt = 1; rt <= 5; ++rt) {
            auto pkt = encodePacket(0x01, rt, 2, 2, {static_cast<uint16_t>(0xAA00 + rt), 0x55AA});
            ssize_t sent = ::send(cli, pkt.data(), pkt.size(), 0);
            assert(sent == 70);
        }
        ::close(cli);
    });

    int conn = ::accept(srv, nullptr, nullptr);
    assert(conn >= 0);
    ProtocolParser parser;
    std::vector<MessageTransaction> rx;
    unsigned char buf[32];
    ssize_t n = 0;
    while ((n = ::recv(conn, buf, sizeof(buf), 0)) > 0) {
        parser.parseStream(buf, static_cast<int>(n), [&](const MessageTransaction& m) {
            rx.push_back(m);
        });
    }
    ::close(conn);
    ::close(srv);
    sender.join();

    assert(rx.size() == 5);
    for (size_t i = 0; i < 5; ++i) {
        assert(((rx[i].cmd1 >> 11) & 0x1Fu) == i + 1);
        assert(rx[i].data_words[0] == static_cast<uint16_t>(0xAA01 + i));
    }
}

int main() {
    testFragmentationAndResync();
    testTcpLoopbackStreaming();
    std::cout << "All TCP-1553 ProtocolParser & loopback integration tests passed.\n";
    return 0;
}
