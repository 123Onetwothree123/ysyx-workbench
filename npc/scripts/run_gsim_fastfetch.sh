#!/usr/bin/env bash
# 用 GSIM 跑 direct-NPC 的 Linux + fastfetch 自动启动镜像。
#
# 用法:
#   scripts/run_gsim_fastfetch.sh [image.bin]
#
# 默认镜像: checkpoints/npc-user/npc-uboot-auto-fastfetch.bin
# 不指定 max-cycles，一直运行到 fastfetch 完成并 poweroff。
set -euo pipefail

HERE="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
NPC_HOME="${NPC_HOME:-$(cd -- "$HERE/.." && pwd)}"

IMAGE="${1:-$NPC_HOME/checkpoints/npc-user/npc-uboot-auto-fastfetch.bin}"

[[ -f "$IMAGE" ]] || {
	echo "错误：镜像不存在：$IMAGE" >&2
	exit 2
}

GSIM_BIN="$(
	cd "$NPC_HOME"
	make -s --no-print-directory \
		--eval='printvar: ; @echo $(GSIM_BIN)' printvar |
		tail -n 1
)"
[[ -x "$GSIM_BIN" ]] || {
	echo "错误：GSIM 未构建：$GSIM_BIN" >&2
	echo "      先运行: make -C $NPC_HOME gsim" >&2
	exit 2
}

echo "GSIM: $GSIM_BIN"
echo "image: $IMAGE"
exec "$GSIM_BIN" "$IMAGE"
