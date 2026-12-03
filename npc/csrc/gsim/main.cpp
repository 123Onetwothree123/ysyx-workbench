// direct-NPC的GSIM主机侧harness
// 只依赖GSIM生成的C++类和ramInit/UART/trap端口；镜像按SoC字宽
// 小端写入ramInit，host写口在reset期间同样生效

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <poll.h>
#include <unistd.h>

#include <deque>
#include <limits>
#include <string>
#include <vector>

#include "riscv32e_npc_SimTop.h"

import npc.ImageWords;
import npc.ResetSequencer;

namespace {

// 不指定 max-cycles 时一直运行到 halt/poweroff，避免 Linux 启动被
// 固定的默认周期数截断。需要限时调试时仍可显式传第二个参数。
constexpr std::uint64_t DefaultMaxCycles =
    std::numeric_limits<std::uint64_t>::max();
// 生成类的ram_init_data类型随SOCXLEN变化，直接从端口成员推导
using RamWord = decltype(Sriscv32e_npc_SimTop::ram_init_data);
constexpr std::size_t WordBytes = sizeof(RamWord);
constexpr std::uint8_t GprA0Index = 10;

#ifndef NPC_GSIM_CACHE_PADDING
#define NPC_GSIM_CACHE_PADDING 0
#endif
#ifndef NPC_GSIM_RAM_BYTES
#define NPC_GSIM_RAM_BYTES 0
#endif

// CACHE_PADDING以字节为单位，ram_init_index以SoC字为单位；
// 非字对齐时无法用整字写口还原镜像，直接编译失败而不是静默截断
constexpr std::size_t CachePaddingBytes =
    static_cast<std::size_t>(NPC_GSIM_CACHE_PADDING);
static_assert(CachePaddingBytes % WordBytes == 0,
              "GSIM要求CACHE_PADDING按SoC RAM字宽对齐，"
              "否则镜像无法按字写入ram_init");
constexpr std::uint64_t RamBytes =
    static_cast<std::uint64_t>(NPC_GSIM_RAM_BYTES);

std::vector<std::uint8_t> ReadImage(const char *path) {
  std::FILE *file = std::fopen(path, "rb");
  if (file == nullptr) {
    std::fprintf(stderr, "无法打开镜像 %s: %s\n", path, std::strerror(errno));
    std::exit(2);
  }
  std::vector<std::uint8_t> image;
  std::uint8_t chunk[4096];
  while (true) {
    const std::size_t count = std::fread(chunk, 1, sizeof(chunk), file);
    image.insert(image.end(), chunk, chunk + count);
    if (count < sizeof(chunk)) {
      break;
    }
  }
  const bool failed = std::ferror(file) != 0;
  std::fclose(file);
  if (failed) {
    std::fprintf(stderr, "读取镜像 %s 失败: %s\n", path, std::strerror(errno));
    std::exit(2);
  }
  return image;
}
void Step(Sriscv32e_npc_SimTop &dut, std::uint64_t count = 1) {
  for (std::uint64_t index = 0; index < count; ++index) {
    dut.step();
  }
}
npc::image::Layout ImageLayout()
{
  return {
      .RAMBase = 0,
      .RAMSize = RamBytes,
      .ImageBase = 0,
      .CachePaddingBytes = CachePaddingBytes,
      .ZeroMarginBytes = 0,
      .WordWidth = WordBytes,
  };
}
std::string LoadImage(Sriscv32e_npc_SimTop &dut,
                      const std::vector<std::uint8_t> &image) {
  // 镜像整体后移padding，复位PC由RTL同步加padding。
  const auto error{npc::image::PackImageWords<RamWord>(
      image.data(), image.size(), ImageLayout(),
      [&dut](std::uint64_t wordIndex, RamWord word) {
        dut.set_ram_init_index(static_cast<std::uint32_t>(wordIndex));
        dut.set_ram_init_data(word);
        dut.set_ram_init_valid(1);
        dut.step();
      })};
  dut.set_ram_init_valid(0);
  dut.set_ram_init_index(0);
  dut.set_ram_init_data(0);
  return error;
}
void PumpStdin(std::deque<std::uint8_t> &pending) {
  // 非阻塞地尽量读空stdin，避免每周期一次read系统调用
  while (pending.size() < 256) {
    pollfd descriptor{STDIN_FILENO, POLLIN, 0};
    if (poll(&descriptor, 1, 0) <= 0 || (descriptor.revents & POLLIN) == 0) {
      return;
    }
    std::uint8_t buffer[64];
    const ssize_t count = read(STDIN_FILENO, buffer, sizeof(buffer));
    if (count <= 0) {
      return;
    }
    for (ssize_t index = 0; index < count; ++index) {
      pending.push_back(buffer[index]);
    }
  }
}

}  // namespace

int main(int argc, char **argv) {
  if (argc < 2) {
    std::fprintf(stderr,
                 "用法: %s <image.bin> [max-cycles]\n"
                 "      max-cycles 省略时一直运行到 halt/poweroff\n",
                 argv[0]);
    return 2;
  }
  std::uint64_t maxCycles = DefaultMaxCycles;
  if (argc >= 3) {
    maxCycles = std::strtoull(argv[2], nullptr, 0);
  }
  const std::vector<std::uint8_t> image = ReadImage(argv[1]);
  if (const auto error{npc::image::ValidateImage(image.size(), ImageLayout())};
      !error.empty()) {
    std::fprintf(stderr, "镜像加载失败：%s\n", error.c_str());
    return 2;
  }

  Sriscv32e_npc_SimTop *dut = new Sriscv32e_npc_SimTop();
  dut->set_clock(0);
  dut->set_reset(1);
  dut->set_ram_init_valid(0);
  dut->set_ram_init_index(0);
  dut->set_ram_init_data(0);
  dut->set_uart_rx_valid(0);
  dut->set_uart_rx_data(0);
  // GSIM 的 UART 字符由本 harness 从 uart_tx_valid 打印到 stdout；
  // 关闭 RTL 内 printf(stderr)，否则同一字符会输出两份。
  dut->set_uart_print_enable(0);
  dut->set_debug_gpr_raddr(GprA0Index);

  if (const auto error{LoadImage(*dut, image)}; !error.empty()) {
    std::fprintf(stderr, "镜像加载失败：%s\n", error.c_str());
    delete dut;
    return 2;
  }
  Step(*dut, npc::sim::ResetCycles);
  dut->set_reset(0);

  // 可选 PC 采样：NPC_PC_SAMPLE=<周期数> 时定期把当前架构 PC 打到
  // stderr，便于在超长启动过程中判断 CPU 是否仍在推进或陷入中断活锁。
  const char *pcSampleEnv = std::getenv("NPC_PC_SAMPLE");
  const std::uint64_t pcSampleInterval =
      pcSampleEnv ? std::strtoull(pcSampleEnv, nullptr, 0) : 0;
  std::deque<std::uint8_t> uartPending;
  std::uint64_t cycles = 0;
  bool halted = false;
  std::uint32_t haltCode = 1;
  std::uint32_t haltPc = 0;
  std::uint32_t haltPcHigh = 0;

  while (cycles < maxCycles) {
    PumpStdin(uartPending);
    const bool uartValid =
        !uartPending.empty() && dut->get_uart_rx_ready() != 0;
    dut->set_uart_rx_valid(uartValid ? 1 : 0);
    dut->set_uart_rx_data(uartValid ? uartPending.front() : 0);
    dut->step();
    ++cycles;
    if (uartValid) {
      uartPending.pop_front();
    }
    if (dut->get_uart_tx_valid() != 0) {
      std::putchar(dut->get_uart_tx_data());
      std::fflush(stdout);
    }
    if (pcSampleInterval != 0 && (cycles % pcSampleInterval) == 0) {
      const std::uint64_t pc =
          (static_cast<std::uint64_t>(dut->get_debug_arch_pc_hi()) << 32) |
          dut->get_debug_arch_pc();
      std::fprintf(stderr, "[pc-sample] cycle=%llu pc=0x%016llx\n",
                   static_cast<unsigned long long>(cycles),
                   static_cast<unsigned long long>(pc));
    }
    // trap_valid是custom halt提交后一拍的脉冲；a0此时已经是最终值
    if (dut->get_trap_valid() != 0) {
      haltPc = dut->get_trap_pc();
      haltPcHigh = dut->get_trap_pc_hi();
      haltCode = dut->get_debug_gpr_rdata();
      halted = true;
      break;
    }
  }

  if (!halted) {
    std::fprintf(stderr, "仿真超时：%llu 周期内未收到 halt\n",
                 static_cast<unsigned long long>(maxCycles));
    delete dut;
    return 1;
  }

  if (haltCode == 0) {
    if (haltPcHigh != 0) {
      std::printf("HIT GOOD TRAP at pc = 0x%08x%08x, cycles = %llu\n",
                  haltPcHigh, haltPc,
                  static_cast<unsigned long long>(cycles));
    } else {
      std::printf("HIT GOOD TRAP at pc = 0x%08x, cycles = %llu\n", haltPc,
                  static_cast<unsigned long long>(cycles));
    }
    delete dut;
    return 0;
  }

  if (haltPcHigh != 0) {
    std::printf("HIT BAD TRAP at pc = 0x%08x%08x, code = %u, cycles = %llu\n",
                haltPcHigh, haltPc, haltCode,
                static_cast<unsigned long long>(cycles));
  } else {
    std::printf("HIT BAD TRAP at pc = 0x%08x, code = %u, cycles = %llu\n",
                haltPc, haltCode, static_cast<unsigned long long>(cycles));
  }
  std::fflush(stdout);
  std::fprintf(stderr, "last trap cause = 0x%08x, tval = 0x%08x\n",
               dut->get_debug_trap_cause(), dut->get_debug_trap_tval());
  delete dut;
  return 1;
}
