# TCP MIL-STD-1553 Bus Analyzer

[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](Makefile)
[![Protocol](https://img.shields.io/badge/Wire%20Format-70B%20TCP--1553-informational.svg)](src/core/protocol_parser.cpp)
[![CI](https://img.shields.io/badge/CI-GitHub%20Actions-2088FF.svg)](.github/workflows/ci.yml)

MIL-STD-1553-over-TCP Bus Monitor, Bus Controller, and stream protocol analyzer for QEMU/GalacSim SIL bridges, featuring a fixed 70-byte (`0xAA 0x55`) framing decoder with resynchronization, POSIX TCP loopback integration tests, and an isolated wxWidgets desktop UI.

## Visual Proof

![TCP-1553 ProtocolParser Benchmark](docs/assets/tcp-1553-parser-benchmark.png)

*Measured `ProtocolParser::parseStream` throughput (`4,688–8,406 kPackets/s`) and bandwidth (`313–561 MiB/s`) across TCP fragmentation chunk sizes from `7 B` to `700 B` over 50,000 fixed 70-byte packets.*

## System Architecture

```mermaid
flowchart LR
    SIM["QEMU / GalacSim SIL Bridge (TCP)"] --> PROXY["TcpProxy / Socket Stream"]
    PROXY --> PARSER["ProtocolParser (0xAA 0x55 Sync + 70-Byte Frame Decoder)"]
    PARSER --> TXN["MessageTransaction (Command Word + Big-Endian Payload)"]
    TXN --> UI["wxWidgets BusMonitor & BusController Panels (src/ui)"]
    TXN --> TEST["POSIX Loopback Integration Tests & Benchmark CLI"]
```

## Repository Structure

```text
tcp-1553-bus-analyzer/
├── src/core/
│   ├── protocol.hpp                # Qemu1553Packet (70B) & MessageTransaction structs
│   ├── protocol_parser.hpp/.cpp    # Stream accumulator, magic resync & BE word decoder
│   ├── bc.hpp/.cpp, bm.hpp/.cpp    # Bus Controller & Bus Monitor runtime engines
│   └── tcp_proxy.hpp/.cpp          # TCP proxy bridge
├── src/ui/                         # wxWidgets BusMonitor, BusController & TCP panels
├── src/common/                     # Shared types & spdlog Logger wrapper
├── src/cli/tcp_1553_bench.cpp      # Standalone fragmentation throughput benchmark CLI
├── tests/test_protocol_parser.cpp  # Fragmentation, resync & live POSIX TCP loopback tests
├── scripts/generate_plots.py       # Reproducible parser benchmark figure generator
├── Makefile                        # Standalone zero-GUI C++17 build & test targets
├── CMakeLists.txt                  # Full wxWidgets + libpcap + spdlog GUI build
└── .github/workflows/ci.yml        # Automated protocol test, benchmark & README link check
```

## Quick Start

### Standalone Protocol Tests & Benchmark (No wxWidgets / libpcap Required)

```bash
make all
make test
./build/tcp_1553_bench
```

### Full wxWidgets Desktop Application

Install system `libwxgtk3.2-dev`, `libpcap-dev`, and `libspdlog-dev` (precompiled `build_user/` and `lib/libpcap.so` were removed from git), then build via CMake:

```bash
cmake -S . -B build
cmake --build build
```

## Verified Results & Benchmarks

50,000 fixed 70-byte TCP-1553 packets (`3.34 MiB` total stream, 16-word payloads, `-O2`):

| TCP Read Chunk | Decoded Packets | Elapsed (ms) | Throughput (kPackets/s) | Bandwidth (MiB/s) |
| :---: | :---: | :---: | :---: | :---: |
| `7 B` | `50,000` | `10.665` | `4,688` | `313.0` |
| `14 B` | `50,000` | `8.217` | `6,085` | `406.2` |
| `35 B` | `50,000` | `7.419` | `6,739` | `449.9` |
| `70 B` | `50,000` | `8.868` | `5,638` | `376.4` |
| `700 B` | `50,000` | `5.948` | `8,406` | `561.1` |

`make test` (`test_protocol_parser`): fragmentation + garbage-byte resync + live `127.0.0.1` TCP socket loopback passed.

## Limitations

- The 70-byte TCP-1553 SIL wire format does not transmit hardware MIL-STD-1553B status words (`stat1_valid = false`).
- CI builds and tests the core `ProtocolParser` and POSIX TCP loopback suite (`-DTCP1553_STANDALONE`); building the desktop UI additionally requires `wxWidgets`, `libpcap`, and `spdlog`.

## License

No explicit license file is present in this repository. All rights reserved by the author unless otherwise specified.
