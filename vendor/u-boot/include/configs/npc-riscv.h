/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * ysyx-workbench NPC RV64 S-mode configuration.
 *
 * 固定布局（与 npc/scripts/build_uboot_npc.sh 一致）：
 *   0x80000000  OpenSBI FW_JUMP（预留 2 MiB）
 *   0x80200000  U-Boot
 *   0x80600000  U-Boot 自动启动脚本（boot.scr）
 *   0x80800000  可选 initramfs（BusyBox 或 Debian installer initrd）
 *   0x81000000  可选 Debian EFI vmlinux（bootefi 目标）
 *   0x87f00000  OpenSBI 传入的 DTB（由 U-Boot 重定位/保留）
 *   0x88000000  RAM 结束（128 MiB）
 */

#ifndef __NPC_RISCV_CONFIG_H
#define __NPC_RISCV_CONFIG_H

#include <linux/sizes.h>

#define CFG_SYS_SDRAM_BASE		0x80000000

/* NPC DTB / OpenSBI platform/npc 的 timebase 契约：450 MHz。 */
#define RISCV_SMODE_TIMER_FREQ		450000000

/* NPC 只提供 16550，不启用键盘/视频控制台。 */
#define CFG_STD_DEVICES_SETTINGS	"stdin=serial\0" \
					"stdout=serial\0" \
					"stderr=serial\0"

/*
 * kernel_addr_r / ramdisk_addr_r 都在 128 MiB RAM 内。真正的长度由打包
 * 脚本打印，并在 bootefi 命令中显式给出；默认环境只作为提示。
 */
#define CFG_EXTRA_ENV_SETTINGS \
	CFG_STD_DEVICES_SETTINGS \
	"kernel_addr_r=0x81000000\0" \
	"ramdisk_addr_r=0x80800000\0" \
	"boot_script_addr_r=0x80600000\0" \
	"fdt_addr_r=0x87f00000\0" \
	"initrd_high=0xffffffffffffffff\0" \
	"bootargs=console=ttyS0,115200 earlycon=sbi\0"

#endif /* __NPC_RISCV_CONFIG_H */
