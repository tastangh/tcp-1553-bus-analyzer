#!/usr/bin/env python3
"""Generate TCP-1553 ProtocolParser throughput benchmark plot from compiled C++ binary."""
import csv
import io
import subprocess
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / "build" / "tcp_1553_bench"
ASSETS = ROOT / "docs" / "assets"
ASSETS.mkdir(parents=True, exist_ok=True)


def main() -> None:
    plt.rcParams["font.family"] = "DejaVu Sans"

    out = subprocess.check_output([str(BIN)], text=True)
    rows = list(csv.DictReader(io.StringIO(out)))

    chunks = [f"{r['chunk_bytes']} B" for r in rows]
    kpps = [float(r["kpps"]) for r in rows]
    mbps = [float(r["mb_per_sec"]) for r in rows]

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11.2, 4.4), dpi=160)

    b1 = ax1.bar(chunks, kpps, color="#4c78a8", width=0.52)
    for b, v in zip(b1, kpps):
        ax1.text(b.get_x() + b.get_width() / 2.0, v + max(kpps) * 0.02, f"{v:.0f}", ha="center", va="bottom", fontsize=9)
    ax1.set_xlabel("TCP Read Chunk Size (Bytes)")
    ax1.set_ylabel("Decoded Throughput (kPackets / s)")
    ax1.set_title("ProtocolParser Throughput vs. TCP Fragmentation\n(50,000 Fixed 70-Byte Packets)")
    ax1.set_ylim(0, max(kpps) * 1.2)
    ax1.grid(axis="y", linestyle="--", alpha=0.45)

    b2 = ax2.bar(chunks, mbps, color="#54a24b", width=0.52)
    for b, v in zip(b2, mbps):
        ax2.text(b.get_x() + b.get_width() / 2.0, v + max(mbps) * 0.02, f"{v:.1f}", ha="center", va="bottom", fontsize=9)
    ax2.set_xlabel("TCP Read Chunk Size (Bytes)")
    ax2.set_ylabel("Stream Bandwidth (MiB / s)")
    ax2.set_title("Wire-Rate Stream Bandwidth")
    ax2.set_ylim(0, max(mbps) * 1.2)
    ax2.grid(axis="y", linestyle="--", alpha=0.45)

    fig.tight_layout()
    fig.savefig(ASSETS / "tcp-1553-parser-benchmark.png", bbox_inches="tight")
    plt.close(fig)


if __name__ == "__main__":
    main()
