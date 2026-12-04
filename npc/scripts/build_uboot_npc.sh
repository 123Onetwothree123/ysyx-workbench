#!/usr/bin/env bash
set -euo pipefail

HERE="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
NPC_HOME="${NPC_HOME:-$(cd -- "$HERE/.." && pwd)}"
WORKBENCH_HOME="${WORKBENCH_HOME:-$(cd -- "$NPC_HOME/.." && pwd)}"
OUT="${NPC_UBOOT_OUT_DIR:-$NPC_HOME/build/uboot}"
UBOOT_DIR="$WORKBENCH_HOME/vendor/u-boot"
UBOOT_BUILD="$OUT/uboot-build"
UBOOT_DEFCONFIG="${NPC_UBOOT_DEFCONFIG:-npc_riscv64_smode_defconfig}"
CROSS_COMPILE="${CROSS_COMPILE:-riscv64-linux-gnu-}"
JOBS="${NPC_UBOOT_JOBS:-0}"
if [[ "$JOBS" == "0" ]]; then
	JOBS="$(nproc 2>/dev/null || echo 4)"
fi

FW_BASE="${SBI_FW_BASE:-0x80000000}"
FW_SIZE="${SBI_FW_SIZE:-0x00200000}"
NEXT_ADDR="${SBI_NEXT_ADDR:-0x80200000}"
DTB_ADDR="${SBI_FDT_ADDR:-0x87f00000}"
RAM_BASE="${NPC_RAM_BASE:-0x80000000}"
RAM_SIZE="${NPC_RAM_SIZE:-0x08000000}"
BOOT_SCRIPT_ADDR="${NPC_UBOOT_EFI_APP_ADDR:-0x80600000}"
INITRAMFS_ADDR="${NPC_UBOOT_INITRAMFS_ADDR:-0x80800000}"
KERNEL_ADDR="${NPC_UBOOT_KERNEL_ADDR:-0x81000000}"
BOOTARGS="${NPC_UBOOT_BOOTARGS:-console=ttyS0,115200 earlycon=sbi no5lvl cpuidle.off=1 loglevel=7 ignore_loglevel init_on_alloc=0 init_on_free=0}"
BOOTDELAY="${NPC_UBOOT_BOOTDELAY:-0}"
INITRAMFS_PATH="${NPC_UBOOT_INITRAMFS_PATH:-}"
KERNEL_PATH="${NPC_UBOOT_KERNEL_PATH:-}"
SBI_IMPL="${SBI_IMPL:-opensbi}"
SBI_PLATFORM="${SBI_PLATFORM:-npc}"
SBI_FDT_PATH="${SBI_FDT_PATH:-dts/npc.dts}"
SBI_TIMEBASE_FREQ="${SBI_TIMEBASE_FREQ:-450000000}"
SBI_TOOLCHAIN_PREFIX="${SBI_TOOLCHAIN_PREFIX:-riscv64-unknown-elf-}"
SBI_ISA="${SBI_ISA:-rv64ima_zicsr_zifencei}"
SBI_ABI="${SBI_ABI:-lp64}"
SBI_LD="${SBI_LD:-ld.lld}"
SBI_VENDOR_DIR="${SBI_VENDOR_DIR:-$WORKBENCH_HOME/vendor/opensbi}"

die() {
	echo "错误：$*" >&2
	exit 2
}

info() {
	echo "[uboot-npc] $*"
}

parse_int() {
	local name="$1" value="$2"
	if [[ ! "$value" =~ ^(0[xX][0-9a-fA-F]+|[0-9]+)$ ]]; then
		die "$name='$value' 不是合法整数（支持十进制或 0x 十六进制）"
	fi
	printf '%d' "$((value))"
}

resolve_path() {
	local path="$1"
	case "$path" in
		"~/"*) printf '%s' "$HOME/${path#~/}" ;;
		/*) printf '%s' "$path" ;;
		*) printf '%s/%s' "$WORKBENCH_HOME" "$path" ;;
	esac
}

[[ "${SBI_ENABLE:-n}" == "y" ]] || die \
	"SBI_ENABLE=${SBI_ENABLE:-n}；请先运行 make rv64_linux_uboot_128m_defconfig"
[[ "${SBI_FDT_ENABLE:-n}" == "y" ]] || die \
	"SBI_FDT_ENABLE=${SBI_FDT_ENABLE:-n}；U-Boot 需要 a1=DTB"
[[ "$SBI_IMPL" == "opensbi" ]] || die "当前脚本只支持 SBI_IMPL=opensbi"
[[ -d "$UBOOT_DIR/board/npc/riscv64" ]] || die \
	"找不到 U-Boot 板级目录：$UBOOT_DIR/board/npc/riscv64"
[[ -d "$SBI_VENDOR_DIR" ]] || die "找不到 OpenSBI 源码：$SBI_VENDOR_DIR"
command -v "${CROSS_COMPILE}gcc" >/dev/null || die \
	"找不到 ${CROSS_COMPILE}gcc"

FW_BASE_NUM="$(parse_int SBI_FW_BASE "$FW_BASE")"
FW_SIZE_NUM="$(parse_int SBI_FW_SIZE "$FW_SIZE")"
NEXT_NUM="$(parse_int SBI_NEXT_ADDR "$NEXT_ADDR")"
DTB_ADDR_NUM="$(parse_int SBI_FDT_ADDR "$DTB_ADDR")"
RAM_BASE_NUM="$(parse_int NPC_RAM_BASE "$RAM_BASE")"
RAM_SIZE_NUM="$(parse_int NPC_RAM_SIZE "$RAM_SIZE")"
BOOT_SCRIPT_ADDR_NUM="$(parse_int NPC_UBOOT_EFI_APP_ADDR "$BOOT_SCRIPT_ADDR")"
INITRAMFS_ADDR_NUM="$(parse_int NPC_UBOOT_INITRAMFS_ADDR "$INITRAMFS_ADDR")"
KERNEL_ADDR_NUM="$(parse_int NPC_UBOOT_KERNEL_ADDR "$KERNEL_ADDR")"
RAM_END_NUM=$((RAM_BASE_NUM + RAM_SIZE_NUM))

(( RAM_BASE_NUM == 0x80000000 )) || die \
	"本启动链固定 RAM_BASE=0x80000000，收到 0x$(printf '%x' "$RAM_BASE_NUM")"
(( RAM_SIZE_NUM >= 0x08000000 )) || die \
	"U-Boot/debian 布局至少需要 64 MiB RAM，当前 0x$(printf '%x' "$RAM_SIZE_NUM")"
(( (RAM_SIZE_NUM & (RAM_SIZE_NUM - 1)) == 0 )) || die \
	"NPC_RAM_SIZE=0x$(printf '%x' "$RAM_SIZE_NUM") 必须是 2 的幂"
(( FW_BASE_NUM == 0x80000000 )) || die "SBI_FW_BASE 必须为 0x80000000"
(( FW_SIZE_NUM > 0 && FW_SIZE_NUM % 4096 == 0 )) || die "SBI_FW_SIZE 必须是正的 4 KiB 倍数"
(( FW_BASE_NUM + FW_SIZE_NUM <= NEXT_NUM )) || die \
	"OpenSBI 固件区越过 SBI_NEXT_ADDR=0x$(printf '%x' "$NEXT_NUM")"
(( DTB_ADDR_NUM % 8 == 0 )) || die "SBI_FDT_ADDR 必须 8 字节对齐"
(( DTB_ADDR_NUM >= RAM_BASE_NUM && DTB_ADDR_NUM + 0x10000 <= RAM_END_NUM )) || die \
	"SBI_FDT_ADDR=0x$(printf '%x' "$DTB_ADDR_NUM") 超出 RAM"
for pair in \
	"NPC_UBOOT_EFI_APP_ADDR:$BOOT_SCRIPT_ADDR_NUM" \
	"NPC_UBOOT_INITRAMFS_ADDR:$INITRAMFS_ADDR_NUM" \
	"NPC_UBOOT_KERNEL_ADDR:$KERNEL_ADDR_NUM"; do
	name="${pair%%:*}"
	value="${pair#*:}"
	(( value % 4096 == 0 )) || die "$name=0x$(printf '%x' "$value") 必须 4 KiB 对齐"
	(( value > NEXT_NUM )) || die "$name=0x$(printf '%x' "$value") 位于 U-Boot 之前"
done
(( BOOT_SCRIPT_ADDR_NUM < INITRAMFS_ADDR_NUM && INITRAMFS_ADDR_NUM < KERNEL_ADDR_NUM )) || \
	die "boot script/initramfs/内核地址必须按顺序递增"
(( KERNEL_ADDR_NUM < DTB_ADDR_NUM )) || die \
	"内核地址 0x$(printf '%x' "$KERNEL_ADDR_NUM") 必须位于 DTB 之前"
if [[ "$SBI_TIMEBASE_FREQ" =~ ^[0-9]+$ ]] && (( SBI_TIMEBASE_FREQ > 0 )); then
	:
else
	die "SBI_TIMEBASE_FREQ='$SBI_TIMEBASE_FREQ' 非法"
fi

mkdir -p "$OUT"

info "RAM：0x$(printf '%x' "$RAM_BASE_NUM")+0x$(printf '%x' "$RAM_SIZE_NUM")，DTB 0x$(printf '%x' "$DTB_ADDR_NUM")"

info "构建 U-Boot（$UBOOT_DIR，O=$UBOOT_BUILD）"
make -C "$UBOOT_DIR" O="$UBOOT_BUILD" ARCH=riscv \
	CROSS_COMPILE="$CROSS_COMPILE" "$UBOOT_DEFCONFIG" \
	</dev/null >"$OUT/uboot-defconfig.log" 2>&1
make -C "$UBOOT_DIR" O="$UBOOT_BUILD" ARCH=riscv \
	CROSS_COMPILE="$CROSS_COMPILE" olddefconfig \
	</dev/null >>"$OUT/uboot-defconfig.log" 2>&1
sed -i "s/^CONFIG_BOOTDELAY=.*/CONFIG_BOOTDELAY=$BOOTDELAY/" \
	"$UBOOT_BUILD/.config"
make -C "$UBOOT_DIR" O="$UBOOT_BUILD" ARCH=riscv \
	CROSS_COMPILE="$CROSS_COMPILE" -j"$JOBS" \
	</dev/null >"$OUT/uboot-build.log" 2>&1
UBOOT_BIN="$UBOOT_BUILD/u-boot.bin"
[[ -f "$UBOOT_BIN" ]] || die "U-Boot 构建没有生成 $UBOOT_BIN"
UBOOT_BYTES="$(stat -c '%s' "$UBOOT_BIN")"
(( UBOOT_BYTES > 0 )) || die "U-Boot 映像为空"

for key in \
	CONFIG_RISCV_SMODE=y \
	CONFIG_EFI_LOADER=y \
	CONFIG_CMD_BOOTEFI=y \
	CONFIG_CMD_BOOTEFI_BINARY=y \
	CONFIG_EFI_LOAD_FILE2_INITRD=y \
	CONFIG_OF_HAS_PRIOR_STAGE=y
do
	grep -qx "$key" "$UBOOT_BUILD/.config" || die "U-Boot 配置缺少 $key"
done
grep -qx "CONFIG_TEXT_BASE=0x$(printf '%x' "$NEXT_NUM")" "$UBOOT_BUILD/.config" || \
	die "U-Boot CONFIG_TEXT_BASE 与 SBI_NEXT_ADDR=0x$(printf '%x' "$NEXT_NUM") 不一致"

info "生成 NPC DTB + OpenSBI FW_JUMP"
NPC_HOME="$NPC_HOME" \
WORKBENCH_HOME="$WORKBENCH_HOME" \
SBI_ENABLE=y \
SBI_IMPL=opensbi \
SBI_PLATFORM="$SBI_PLATFORM" \
SBI_FW_BASE="$FW_BASE" \
SBI_FW_SIZE="$FW_SIZE" \
SBI_NEXT_ADDR="$NEXT_ADDR" \
SBI_BUILD_JOBS="$JOBS" \
SBI_FDT_ENABLE=y \
SBI_PMU_ENABLE="${SBI_PMU_ENABLE:-n}" \
SBI_FDT_PATH="$SBI_FDT_PATH" \
SBI_FDT_ADDR="$DTB_ADDR" \
SBI_FDT_OUT_DIR="$OUT/dtb" \
SBI_TIMEBASE_FREQ="$SBI_TIMEBASE_FREQ" \
SBI_FDT_LINUX=n \
SBI_INITRAMFS_ENABLE=n \
SBI_BOOTARGS="$BOOTARGS" \
SBI_ISA="$SBI_ISA" \
SBI_ABI="$SBI_ABI" \
SBI_TOOLCHAIN_PREFIX="$SBI_TOOLCHAIN_PREFIX" \
SBI_LD="$SBI_LD" \
SBI_VENDOR_DIR="$SBI_VENDOR_DIR" \
SBI_OUT_DIR="$OUT/opensbi" \
NPC_RAM_BASE="$RAM_BASE" \
NPC_RAM_SIZE="$RAM_SIZE" \
	"$HERE/build_opensbi.sh" >"$OUT/opensbi-build.log" 2>&1
FW_BIN="$OUT/opensbi/fw.bin"
FW_INFO="$OUT/opensbi/fw.info"
[[ -f "$FW_BIN" && -f "$FW_INFO" ]] || die "OpenSBI 构建没有生成 $FW_BIN/fw.info"
FW_BYTES="$(stat -c '%s' "$FW_BIN")"
(( FW_BYTES <= FW_SIZE_NUM )) || die \
	"OpenSBI fw.bin $FW_BYTES 字节超过 SBI_FW_SIZE=0x$(printf '%x' "$FW_SIZE_NUM")"
INFO_FDT_ADDR="$(sed -n 's/^fdt_addr=//p' "$FW_INFO" | tail -n1)"
[[ "$INFO_FDT_ADDR" == "0x$(printf '%x' "$DTB_ADDR_NUM")" ]] || die \
	"$FW_INFO 的 fdt_addr=$INFO_FDT_ADDR 与 SBI_FDT_ADDR=0x$(printf '%x' "$DTB_ADDR_NUM") 不一致"
DTB_PATH="$OUT/dtb/npc.dtb"
[[ -f "$DTB_PATH" ]] || die "没有生成 $DTB_PATH"
DTB_BYTES="$(stat -c '%s' "$DTB_PATH")"

if [[ -n "$INITRAMFS_PATH" ]]; then
	INITRAMFS="$(resolve_path "$INITRAMFS_PATH")"
else
	INITRAMFS=""
fi
if [[ -n "$KERNEL_PATH" ]]; then
	KERNEL="$(resolve_path "$KERNEL_PATH")"
else
	KERNEL=""
fi
[[ -z "$INITRAMFS" || -f "$INITRAMFS" ]] || die "initramfs 不存在：$INITRAMFS"
[[ -z "$KERNEL" || -f "$KERNEL" ]] || die "EFI 内核不存在：$KERNEL"

# 生成 direct-NPC U-Boot 自动启动脚本，放在 0x80600000。
# U-Boot 的 CONFIG_BOOTCOMMAND 是 "source 0x80600000"，所以上电后会
# 自动执行这里生成的 npc_reserve / mw / bootefi，不需要人工输入。
BOOT_SCRIPT="$OUT/npc-boot.scr"
BOOT_SCRIPT_CMD="$OUT/npc-boot.cmd"
MKIMAGE="$UBOOT_BUILD/tools/mkimage"
[[ -x "$MKIMAGE" ]] || die "找不到 U-Boot mkimage：$MKIMAGE"

{
	printf 'setenv bootargs %s\n' "$BOOTARGS"
	if [[ -n "$INITRAMFS" ]]; then
		printf 'npc_reserve 0x%x 0x%x\n' "$INITRAMFS_ADDR_NUM" "$(stat -c '%s' "$INITRAMFS")"
	fi
	if [[ -n "$KERNEL" ]]; then
		printf 'npc_reserve 0x%x 0x%x\n' "$KERNEL_ADDR_NUM" "$(stat -c '%s' "$KERNEL")"
	fi
	printf 'mw.b 0x10000001 0\n'
	printf 'mw.b 0x10000002 0x07\n'
	printf 'mw.l 0x0c002080 0\n'
	printf 'mw.l 0x0c201000 7\n'
	if [[ -n "$KERNEL" ]]; then
		if [[ -n "$INITRAMFS" ]]; then
			printf 'bootefi 0x%x:0x%x 0x%x:0x%x\n' \
				"$KERNEL_ADDR_NUM" "$(stat -c '%s' "$KERNEL")" \
				"$INITRAMFS_ADDR_NUM" "$(stat -c '%s' "$INITRAMFS")"
		else
			printf 'bootefi 0x%x:0x%x\n' "$KERNEL_ADDR_NUM" "$(stat -c '%s' "$KERNEL")"
		fi
	else
		printf 'echo "NPC: no kernel provided; stopping at U-Boot prompt"\n'
	fi
} >"$BOOT_SCRIPT_CMD"

"$MKIMAGE" -A riscv -O linux -T script -C none -n 'NPC auto boot' \
	-d "$BOOT_SCRIPT_CMD" "$BOOT_SCRIPT" >/dev/null

(( NEXT_NUM + UBOOT_BYTES <= BOOT_SCRIPT_ADDR_NUM )) || die \
	"U-Boot $UBOOT_BYTES 字节与 boot script 地址 0x$(printf '%x' "$BOOT_SCRIPT_ADDR_NUM") 重叠"
for pair in \
	"initramfs:$INITRAMFS:$INITRAMFS_ADDR_NUM" \
	"kernel:$KERNEL:$KERNEL_ADDR_NUM" \
	"boot_script:$BOOT_SCRIPT:$BOOT_SCRIPT_ADDR_NUM"; do
	name="${pair%%:*}"
	rest="${pair#*:}"
	path="${rest%%:*}"
	addr="${rest##*:}"
	if [[ -n "$path" ]]; then
		bytes="$(stat -c '%s' "$path")"
		(( bytes > 0 )) || die "$name 文件为空：$path"
		end=$((addr + bytes))
		(( end > addr )) || die "$name 地址+大小溢出"
		(( end <= DTB_ADDR_NUM )) || die \
			"$name [0x$(printf '%x' "$addr"), 0x$(printf '%x' "$end")) 越过 DTB 0x$(printf '%x' "$DTB_ADDR_NUM")"
	fi
done

info "打包 $OUT/npc-uboot.bin"

NPC_UBOOT_PACK_BIN="${NPC_UBOOT_PACK_BIN:-$WORKBENCH_HOME/npc/tools/build/pack_uboot_image}"
[[ -x "$NPC_UBOOT_PACK_BIN" ]] || die \
	"找不到 U-Boot 打包工具：$NPC_UBOOT_PACK_BIN（先运行 make uboot-image）"
"$NPC_UBOOT_PACK_BIN" "$OUT/npc-uboot.bin" "$FW_BIN" "$UBOOT_BIN" \
	"$BOOT_SCRIPT" "$INITRAMFS" "$KERNEL" \
	"$((FW_BASE_NUM - RAM_BASE_NUM))" \
	"$((NEXT_NUM - RAM_BASE_NUM))" \
	"$((BOOT_SCRIPT_ADDR_NUM - RAM_BASE_NUM))" \
	"$((INITRAMFS_ADDR_NUM - RAM_BASE_NUM))" \
	"$((KERNEL_ADDR_NUM - RAM_BASE_NUM))" \
	"$((DTB_ADDR_NUM - RAM_BASE_NUM))" \
	"$RAM_SIZE_NUM"

PACK_INFO="$OUT/npc-uboot.bin.info"
{
	echo "platform=npc"
	echo "uboot_defconfig=$UBOOT_DEFCONFIG"
	echo "image=$OUT/npc-uboot.bin"
	echo "image_bytes=$(stat -c '%s' "$OUT/npc-uboot.bin")"
	echo "image_sha256=$(sha256sum "$OUT/npc-uboot.bin" | cut -d' ' -f1)"
	echo "ram_base=0x$(printf '%x' "$RAM_BASE_NUM")"
	echo "ram_size=0x$(printf '%x' "$RAM_SIZE_NUM")"
	echo "timebase_freq=$SBI_TIMEBASE_FREQ"
	echo "bootargs=$BOOTARGS"
	echo "bootdelay=$BOOTDELAY"
	echo "opensbi_addr=0x$(printf '%x' "$FW_BASE_NUM")"
	echo "opensbi_bytes=$FW_BYTES"
	echo "uboot_addr=0x$(printf '%x' "$NEXT_NUM")"
	echo "uboot_bytes=$UBOOT_BYTES"
	echo "dtb_addr=0x$(printf '%x' "$DTB_ADDR_NUM")"
	echo "dtb_bytes=$DTB_BYTES"
	echo "dtb_sha256=$(sha256sum "$DTB_PATH" | cut -d' ' -f1)"
	echo "boot_script=$BOOT_SCRIPT"
	echo "boot_script_addr=0x$(printf '%x' "$BOOT_SCRIPT_ADDR_NUM")"
	echo "boot_script_bytes=$(stat -c '%s' "$BOOT_SCRIPT")"
	printf 'boot_script_bytes_hex=0x%x\n' "$(stat -c '%s' "$BOOT_SCRIPT")"
	echo "boot_script_sha256=$(sha256sum "$BOOT_SCRIPT" | cut -d' ' -f1)"
	if [[ -n "$INITRAMFS" ]]; then
		echo "initrd=$INITRAMFS"
		echo "initrd_addr=0x$(printf '%x' "$INITRAMFS_ADDR_NUM")"
		echo "initrd_bytes=$(stat -c '%s' "$INITRAMFS")"
		printf 'initrd_bytes_hex=0x%x\n' "$(stat -c '%s' "$INITRAMFS")"
		echo "initrd_sha256=$(sha256sum "$INITRAMFS" | cut -d' ' -f1)"
	fi
	if [[ -n "$KERNEL" ]]; then
		echo "kernel=$KERNEL"
		echo "kernel_addr=0x$(printf '%x' "$KERNEL_ADDR_NUM")"
		echo "kernel_bytes=$(stat -c '%s' "$KERNEL")"
		printf 'kernel_bytes_hex=0x%x\n' "$(stat -c '%s' "$KERNEL")"
		echo "kernel_sha256=$(sha256sum "$KERNEL" | cut -d' ' -f1)"
	fi
} >"$PACK_INFO"

info "完成：$OUT/npc-uboot.bin"
info "布局：OpenSBI 0x$(printf '%x' "$FW_BASE_NUM")，U-Boot 0x$(printf '%x' "$NEXT_NUM")，DTB 0x$(printf '%x' "$DTB_ADDR_NUM")"
if [[ -n "$KERNEL" ]]; then
	info "EFI 内核：0x$(printf '%x' "$KERNEL_ADDR_NUM")（$(stat -c '%s' "$KERNEL") 字节）"
fi
if [[ -n "$INITRAMFS" ]]; then
	info "initramfs：0x$(printf '%x' "$INITRAMFS_ADDR_NUM")（$(stat -c '%s' "$INITRAMFS") 字节）"
fi
info "自动启动脚本：0x$(printf '%x' "$BOOT_SCRIPT_ADDR_NUM")（$(stat -c '%s' "$BOOT_SCRIPT") 字节）"
info "运行：$NPC_HOME/build/ysyx_26030103_npc $OUT/npc-uboot.bin --batch"
info "摘要：$PACK_INFO"
