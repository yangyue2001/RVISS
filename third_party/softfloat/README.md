# SoftFloat arithmetic for F, D and Zfa

The [manifest](manifest.json) records the Spike source revision, archive
digest and original file digests. The local `f32_add.c` differs from that
import in formatting and header order. Its manifest entry still describes
the original source.

C arithmetic only; RVISS instruction encoding, permissions, register state,
boxing, CSR, and memory behavior are implemented in src/target/riscv64.
config.h supplies host endianness for upstream platform.h. LICENSE and all
original copyright headers are retained.
