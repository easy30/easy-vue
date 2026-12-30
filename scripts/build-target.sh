#!/bin/bash
# 构建指定 POSIX 目标：先为该目标编译父进程监控原生对象，再让 scriptc 通过 FFI 链接。
# 用法：scripts/build-target.sh <scriptc目标> <输出文件>
# 示例：scripts/build-target.sh x86_64-linux-musl bin/easy-vue-linux
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TARGET="${1:?用法: scripts/build-target.sh <scriptc目标> <输出文件>}"
OUT="${2:?用法: scripts/build-target.sh <scriptc目标> <输出文件>}"
ZIG_BIN="${ZIG:-zig}"

if ! command -v "$ZIG_BIN" >/dev/null 2>&1; then
  echo "!! 未找到 Zig（0.13.0），请安装后重试或通过 ZIG=/path/to/zig 指定" >&2
  exit 1
fi
ZIG_BIN="$(command -v "$ZIG_BIN")"

# 临时生成 zigcc 包装脚本，避免本机没有 zigcc 命令时构建失败
WRAP_DIR="$(mktemp -d)"
trap 'rm -rf "$WRAP_DIR"' EXIT
cat > "$WRAP_DIR/zigcc" <<EOF
#!/bin/sh
exec "$ZIG_BIN" cc "\$@"
EOF
chmod +x "$WRAP_DIR/zigcc"

mkdir -p "$ROOT/bin"
"$ZIG_BIN" cc -target "$TARGET" -c "$ROOT/native/parent_watch.c" -o "$ROOT/bin/parent_watch.o"

cd "$ROOT"
PATH="$WRAP_DIR:$PATH" SCRIPTC_CC=zigcc SCRIPTC_TARGET="$TARGET" \
  node_modules/.bin/scriptc build src/serve.ts --dynamic --backend c \
    --ffi native/ffi.json -o "$OUT"
