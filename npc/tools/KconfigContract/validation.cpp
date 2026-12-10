module;
#include "NPCConfigDefaults.h"
module npc.kconfig_contract;
import npc.MMUGeometry;
import std;
constexpr long long kMaxMmuLevels = 8;
constexpr long long kPageSizeMin = 4;
constexpr long long kPageSizeMax = 1LL << 30;
constexpr long long kPageTableSizeMin = 8;
constexpr long long kSatpPpnBits = 44;
namespace npc::kconfig_contract {
namespace defaults = config_defaults;
namespace MMU = npc::MMUGeometry;
bool standard_pte_layout(const Config& values, long long pte_bits) {
  const long long ppn_high = pte_bits == 32 ? 31 : 53;
  return as_int(values, "MMU_PTE_VALID_BIT", 0) == 0 &&
         as_int(values, "MMU_PTE_READ_BIT", 1) == 1 &&
         as_int(values, "MMU_PTE_WRITE_BIT", 2) == 2 &&
         as_int(values, "MMU_PTE_EXEC_BIT", 3) == 3 &&
         as_int(values, "MMU_PTE_USER_BIT", 4) == 4 &&
         as_int(values, "MMU_PTE_GLOBAL_BIT", 5) == 5 &&
         as_int(values, "MMU_PTE_A_BIT", 6) == 6 &&
         as_int(values, "MMU_PTE_D_BIT", 7) == 7 &&
         as_int(values, "MMU_PTE_PPN_LOW", 10) == 10 &&
         as_int(values, "MMU_PTE_PPN_HIGH", ppn_high) == ppn_high;
}
std::string linux_mmu_type(const Config& values, long long xlen) {
  if (!as_bool(values, "HAS_MMU", false)) {
    return {};
  }
  const std::string geometry = lower_ascii(strip(derived_choice_string(
      values, "MMU_GEOMETRY_MODE",
      {{"MMU_GEOMETRY_CUSTOM", "custom"},
       {"MMU_GEOMETRY_STANDARD", "standard"}},
      "standard")));
  if (geometry != "standard") {
    return {};
  }
  // The canonical family table lives in tools/common/MMUGeometry.ixx so the
  // DTB path and this contract cannot drift.  validate_config() still checks
  // every field independently and reports the mismatching Kconfig symbol.
  const auto DefaultGeometry =
      MMU::DefaultGeometry(static_cast<std::uint64_t>(xlen));
  const long long Levels = as_int(
      values, "MMU_LEVELS", static_cast<long long>(DefaultGeometry.Levels));
  const long long PageSize =
      as_int(values, "MMU_PAGE_SIZE_BYTES",
             static_cast<long long>(DefaultGeometry.PageSize));
  const long long TableSize =
      as_int(values, "MMU_PAGE_TABLE_SIZE_BYTES",
             static_cast<long long>(DefaultGeometry.PageTableSize));
  const long long PTESize =
      as_int(values, "MMU_PTE_SIZE_BYTES",
             static_cast<long long>(DefaultGeometry.PTESize));
  const std::string PTEFormat = lower_ascii(strip(derived_choice_string(
      values, "MMU_PTE_FORMAT",
      {{"MMU_PTE_CUSTOM", "custom"},
       {"MMU_PTE_RISCV64", "riscv64"},
       {"MMU_PTE_RISCV32", "riscv32"}},
      std::string{DefaultGeometry.PTEFormat})));
  return MMU::MMUTypeString(
      MMU::Geometry{static_cast<std::uint64_t>(xlen),
                    static_cast<std::uint64_t>(Levels),
                    static_cast<std::uint64_t>(PTESize),
                    static_cast<std::uint64_t>(PageSize),
                    static_cast<std::uint64_t>(TableSize), PTEFormat});
}
std::string hex_no_prefix(long long value) {
  if (value < 0) {
    return "-" + hex_no_prefix(-value);
  }
  std::ostringstream out;
  out << std::hex << std::nouppercase
      << static_cast<unsigned long long>(value);
  return out.str();
}
std::string hex0x(long long value) { return "0x" + hex_no_prefix(value); }
std::vector<std::string> validate_soc_rtl(
    const Config& values, const std::map<std::string, long long>& addresses,
    const std::string& source) {
  std::vector<std::string> errors;
  const auto err = [&errors, &source](const std::string& message) {
    errors.push_back(source + ": " + message);
  };
  // FPGA-only配置不构建ysyxSoC，跳过SoC地址契约；其余模式默认检查
  const bool socBuilt = as_bool(
      values, "NPC_BUILD_YSYXSOC",
      !as_bool(values, "NPC_MODE_FPGA_ONLY", false));
  if (!socBuilt) {
    return errors;
  }
  struct SocAddressExpectation {
    const char* label;
    const char* kconfigBase;
    const char* kconfigSize;
    const char* rtlBase;
    const char* rtlSize;
    long long defaultBase;
    long long defaultSize;
  };
  const SocAddressExpectation expectations[] = {
      {"UART", "PMA_UART_BASE", "PMA_UART_SIZE", "uartBase", "uartSize",
       defaults::PMAUARTBase(), defaults::PMAUARTSize()},
      {"GPIO", "PMA_GPIO_BASE", "PMA_GPIO_SIZE", "gpioBase", "gpioSize",
       defaults::PMAGPIOBase(), defaults::PMAGPIOSize()},
      {"KEYBOARD", "PMA_KEYBOARD_BASE", "PMA_KEYBOARD_SIZE", "keyboardBase",
       "keyboardSize", defaults::PMAKeyboardBase(),
       defaults::PMAKeyboardSize()},
      {"VGA", "PMA_VGA_BASE", "PMA_VGA_SIZE", "vgaBase", "vgaSize",
       defaults::PMAVGABase(), defaults::PMAVGASize()},
      {"SRAM", "PMA_SRAM_BASE", "PMA_SRAM_SIZE", "sramBase", "sramSize",
       defaults::PMASRAMBase(), defaults::PMASRAMSize()},
      {"CHIPLINK_MMIO", "PMA_CHIPLINK_MMIO_BASE", "PMA_CHIPLINK_MMIO_SIZE",
       "chiplinkMmioBase", "chiplinkMmioSize",
       defaults::PMACHIPLINKMMIOBase(), defaults::PMACHIPLINKMMIOSize()},
      {"CHIPLINK_MEM", "PMA_CHIPLINK_MEM_BASE", "PMA_CHIPLINK_MEM_SIZE",
       "chiplinkMemBase", "chiplinkMemSize",
       defaults::PMACHIPLINKMEMBase(), defaults::PMACHIPLINKMEMSize()},
  };
  for (const auto& expectation : expectations) {
    const auto base = addresses.find(expectation.rtlBase);
    if (base == addresses.end()) {
      err(std::string("ysyxSoC地址契约缺少") + expectation.rtlBase + "（" +
          expectation.label + "）");
    } else {
      const long long kconfigBase =
          as_int(values, expectation.kconfigBase, expectation.defaultBase);
      if (kconfigBase != base->second) {
        err(std::string("SoC地址契约不一致：Kconfig ") +
            expectation.kconfigBase + "=" + hex0x(kconfigBase) +
            "，ysyxSoC SoCAddressMap." + expectation.rtlBase + "=" +
            hex0x(base->second));
      }
    }
    const auto size = addresses.find(expectation.rtlSize);
    if (size == addresses.end()) {
      err(std::string("ysyxSoC地址契约缺少") + expectation.rtlSize + "（" +
          expectation.label + "）");
    } else {
      const long long kconfigSize =
          as_int(values, expectation.kconfigSize, expectation.defaultSize);
      if (kconfigSize != size->second) {
        err(std::string("SoC地址契约不一致：Kconfig ") +
            expectation.kconfigSize + "=" + hex0x(kconfigSize) +
            "，ysyxSoC SoCAddressMap." + expectation.rtlSize + "=" +
            hex0x(size->second));
      }
    }
  }
  return errors;
}
std::map<std::string, long long> parse_soc_address_map(
    const fs::path& path) {
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    throw std::runtime_error("无法打开ysyxSoC地址契约文件: " + path.string());
  }
  std::map<std::string, long long> addresses;
  std::string raw;
  std::size_t lineNumber = 0;
  while (std::getline(input, raw)) {
    ++lineNumber;
    const std::string line = strip(raw);
    if (line.rfind("val ", 0) != 0) {
      continue;
    }
    const std::size_t equals = line.find('=');
    if (equals == std::string::npos) {
      continue;
    }
    const std::string name =
        strip(std::string_view(line).substr(4, equals - 4));
    std::string text = strip(std::string_view(line).substr(equals + 1));
    if (text.rfind("0x", 0) != 0 && text.rfind("0X", 0) != 0) {
      continue;
    }
    const std::size_t space = text.find_first_of(" \t");
    if (space != std::string::npos) {
      text.resize(space);
    }
    if (!text.empty() && (text.back() == 'L' || text.back() == 'l')) {
      text.pop_back();
    }
    const auto value = parse_integer(text);
    if (name.empty() || !value) {
      throw std::runtime_error(
          path.string() + ":" + std::to_string(lineNumber) +
          " 无法解析ysyxSoC地址常量");
    }
    addresses[name] = *value;
  }
  if (addresses.empty()) {
    throw std::runtime_error(
        "ysyxSoC地址契约文件没有可解析的val常量: " + path.string());
  }
  return addresses;
}
std::vector<std::string> check_soc_rtl_file(
    const Config& values, const fs::path& addressMapPath,
    const std::string& source) {
  return validate_soc_rtl(values, parse_soc_address_map(addressMapPath),
                          source);
}
std::vector<std::string> validate_config(const Config& values,
                                         const std::string& source) {
  std::vector<std::string> errors;
  const auto err = [&errors, &source](const std::string& message) {
    errors.push_back(source + ": " + message);
  };
  const long long xlen = as_int(values, "XLEN", 32);
  if (xlen != 32 && xlen != 64) {
    err("XLEN=" + std::to_string(xlen) +
        " 非法：只允许 32 或 64。Kconfig 的 int range "
        "无法表达离散集合，33..63 由本校验拒绝");
  }
  const bool fpga_only = as_bool(values, "NPC_MODE_FPGA_ONLY", false);
  const long long ram_size =
      as_int(values, "NPC_RAM_SIZE", defaults::NPCRAMSize());
  const long long ram_base =
      as_int(values, "NPC_RAM_BASE", defaults::NPCRAMBase());
  if (ram_base < 0 || ram_base % 4 != 0) {
    err("NPC_RAM_BASE=" + hex0x(ram_base) + " 必须非负且按 4 字节对齐");
  }
  if (static_cast<unsigned long long>(ram_base > 0 ? ram_base : 0) +
          static_cast<unsigned long long>(ram_size > 0 ? ram_size : 0) >
      (1ULL << 32)) {
    err("NPC_RAM_BASE + NPC_RAM_SIZE 超出 32 位地址空间");
  }
  if (ram_size < 0x1000) {
    err("NPC_RAM_SIZE=" + hex0x(ram_size) + " 太小：至少 4 KiB");
  } else if (!is_power_of_two(ram_size)) {
    err("NPC_RAM_SIZE=" + hex0x(ram_size) + " 非法：必须是 2 的幂");
  } else if (ram_size > 0x80000000) {
    err("NPC_RAM_SIZE=" + hex0x(ram_size) + " 超过 32 位物理地址窗口");
  }
  const long long ram_end = ram_base + ram_size;
  if (!as_bool(values, "SOC_XLEN_FOLLOW_CPU", false)) {
    const long long soc_xlen = as_int(values, "SOC_XLEN", 32);
    if (soc_xlen != 32 && soc_xlen != 64) {
      err("SOC_XLEN=" + std::to_string(soc_xlen) +
          " 非法：只允许 32 或 64"
          "（SOC_XLEN_FOLLOW_CPU=n 时生效）");
    }
  }
  if (!as_bool(values, "APB_XLEN_FOLLOW_SOC", true)) {
    const long long apb_xlen = as_int(values, "APB_XLEN", 32);
    if (apb_xlen != 32 && apb_xlen != 64) {
      err("APB_XLEN=" + std::to_string(apb_xlen) +
          " 非法：只允许 32 或 64"
          "（APB_XLEN_FOLLOW_SOC=n 时生效）");
    }
  }
  for (const auto& [follow, key] :
       std::initializer_list<std::pair<const char*, const char*>>{
           {"UART_XLEN_FOLLOW_APB", "UART_XLEN"},
           {"GPIO_XLEN_FOLLOW_APB", "GPIO_XLEN"},
           {"KEYBOARD_XLEN_FOLLOW_APB", "KEYBOARD_XLEN"},
           {"VGA_XLEN_FOLLOW_APB", "VGA_XLEN"},
           {"SPI_XLEN_FOLLOW_APB", "SPI_XLEN"},
           {"PSRAM_XLEN_FOLLOW_APB", "PSRAM_XLEN"},
           {"SDRAM_XLEN_FOLLOW_APB", "SDRAM_XLEN"},
           {"MROM_XLEN_FOLLOW_APB", "MROM_XLEN"},
           {"SRAM_XLEN_FOLLOW_APB", "SRAM_XLEN"},
       }) {
    if (as_bool(values, follow, true)) {
      continue;
    }
    const long long width = as_int(values, key, 32);
    if (width != 32 && width != 64) {
      err(std::string{key} + "=" + std::to_string(width) +
          " 非法：只允许 32 或 64" + "（" + follow + "=n 时生效）");
    }
  }
  if (!as_bool(values, "INTERNAL_BUS_WIDTH_FOLLOW_CPU", true)) {
    const long long internal_bus_width =
        as_int(values, "INTERNAL_BUS_WIDTH", xlen == 64 ? 64 : 32);
    if (internal_bus_width != 32 && internal_bus_width != 64) {
      err("INTERNAL_BUS_WIDTH=" + std::to_string(internal_bus_width) +
          " 非法：只允许 32 或 64"
          "（INTERNAL_BUS_WIDTH_FOLLOW_CPU=n 时生效）");
    }
  }
  const bool use_f = as_bool(values, "RISCV_F", false);
  const bool use_d = as_bool(values, "RISCV_D", false);
  const std::string fpu_impl = lower_ascii(strip(derived_choice_string(
      values, "FPU_IMPL",
      {{"FPU_IMPL_HARDFLOAT", "hardfloat"},
       {"FPU_IMPL_FUDIAN", "fudian"},
       {"FPU_IMPL_EXTERNAL", "external"},
       {"FPU_IMPL_NONE", "none"}},
      "none")));
  if (fpu_impl != "none" && fpu_impl != "hardfloat" && fpu_impl != "fudian" &&
      fpu_impl != "external") {
    err("FPU_IMPL='" + fpu_impl + "' 非法：只允许 none/hardfloat/fudian/external");
  }
  for (const auto& [symbol, choice] : ChoiceList{
           {"FPU_IMPL_HARDFLOAT", "hardfloat"},
           {"FPU_IMPL_FUDIAN", "fudian"},
           {"FPU_IMPL_EXTERNAL", "external"},
           {"FPU_IMPL_NONE", "none"}}) {
    if (as_bool(values, std::string(symbol), false) &&
        std::string(choice) != fpu_impl) {
      err(std::string(symbol) + "=y 与 FPU_IMPL='" + fpu_impl + "' 不一致；"
          "请重新运行 menuconfig/olddefconfig");
    }
  }
  if (use_d && !use_f) {
    err("RISCV_D=y 依赖 RISCV_F=y：D 扩展不能脱离 F 单独启用");
  }
  if (!use_f && fpu_impl != "none") {
    err("RISCV_F=n 时 FPU_IMPL 必须为 none，收到 '" + fpu_impl + "'；"
        "请同时启用 RISCV_F 或清除后端选择");
  }
  if (use_f && fpu_impl == "none") {
    err("RISCV_F=y 但 FPU_IMPL=none：必须选择 hardfloat/fudian 等后端");
  }
  if (fpu_impl == "external") {
    err("FPU_IMPL=external 只是预留接口，当前没有外部 FPU 实现；"
        "请选择 hardfloat/fudian，或关闭 RISCV_F");
  }
  const long long fpu_flen = as_int(values, "FPU_FLEN", 64);
  if (fpu_flen != 32 && fpu_flen != 64) {
    err("FPU_FLEN=" + std::to_string(fpu_flen) + " 非法：只允许 32 或 64");
  }
  if (use_d && fpu_flen != 64) {
    err("启用 RISCV_D 要求 FPU_FLEN=64，收到 FPU_FLEN=" +
        std::to_string(fpu_flen));
  }
  if (use_f) {
    if (xlen == 64 && fpu_flen != 64) {
      err("RV64 下 FPU_FLEN 必须为 64，收到 FPU_FLEN=" +
          std::to_string(fpu_flen));
    }
    const long long fpu_pipeline = as_int(values, "FPU_PIPELINE", 0);
    if (fpu_pipeline < 0 || fpu_pipeline > 8) {
      err("FPU_PIPELINE=" + std::to_string(fpu_pipeline) +
          " 非法：必须在 0..8 之间");
    }
    if (!as_bool(values, "FPU_DIVSQRT", true)) {
      err("启用 RISCV_F/D 要求 FPU_DIVSQRT=y：FDIV/FSQRT 是必备指令");
    }
    if (!as_bool(values, "FPU_ROUNDING", true)) {
      err("启用 RISCV_F/D 要求 FPU_ROUNDING=y：必须支持完整舍入模式");
    }
    if (!as_bool(values, "FPU_FLAGS", true)) {
      err("启用 RISCV_F/D 要求 FPU_FLAGS=y：fflags 是必备状态");
    }
  }
  const std::string alu_impl = lower_ascii(strip(derived_choice_string(
      values, "ALU_IMPL",
      {{"ALU_IMPL_STANDARD", "standard"},
       {"ALU_IMPL_COMPACT", "compact"},
       {"ALU_IMPL_EXTERNAL", "external"}},
      "standard")));
  if (alu_impl != "standard" && alu_impl != "compact" &&
      alu_impl != "external") {
    err("ALU_IMPL='" + alu_impl + "' 非法：只允许 standard/compact/external");
  }
  if (alu_impl == "external") {
    err("ALU_IMPL=external 只是预留接口，当前没有外部 ALU 实现；"
        "请选择 standard/compact");
  }
  for (const auto& [symbol, choice] : ChoiceList{
           {"ALU_IMPL_STANDARD", "standard"},
           {"ALU_IMPL_COMPACT", "compact"},
           {"ALU_IMPL_EXTERNAL", "external"}}) {
    if (as_bool(values, std::string(symbol), false) &&
        std::string(choice) != alu_impl) {
      err(std::string(symbol) + "=y 与 ALU_IMPL='" + alu_impl + "' 不一致；"
          "请重新运行 menuconfig/olddefconfig");
    }
  }
  const std::string alu_adder_impl = lower_ascii(strip(derived_choice_string(
      values, "ALU_ADDER_IMPL",
      {{"ALU_ADDER_NATIVE", "native"},
       {"ALU_ADDER_RIPPLE", "ripple"},
       {"ALU_ADDER_CARRY_SELECT", "carry_select"},
       {"ALU_ADDER_CARRY_LOOKAHEAD", "carry_lookahead"},
       {"ALU_ADDER_ELAU", "elau"}},
      "native")));
  if (alu_adder_impl != "native" && alu_adder_impl != "ripple" &&
      alu_adder_impl != "carry_select" &&
      alu_adder_impl != "carry_lookahead" &&
      alu_adder_impl != "elau") {
    err("ALU_ADDER_IMPL='" + alu_adder_impl +
        "' 非法：只允许 native/ripple/carry_select/carry_lookahead/elau");
  }
  for (const auto& [symbol, choice] : ChoiceList{
           {"ALU_ADDER_NATIVE", "native"},
           {"ALU_ADDER_RIPPLE", "ripple"},
           {"ALU_ADDER_CARRY_SELECT", "carry_select"},
           {"ALU_ADDER_CARRY_LOOKAHEAD", "carry_lookahead"},
           {"ALU_ADDER_ELAU", "elau"}}) {
    if (as_bool(values, std::string(symbol), false) &&
        std::string(choice) != alu_adder_impl) {
      err(std::string(symbol) + "=y 与 ALU_ADDER_IMPL='" +
          alu_adder_impl + "' 不一致；请重新运行 menuconfig/olddefconfig");
    }
  }
  if (alu_adder_impl == "elau") {
    const std::string elau_speed = lower_ascii(strip(derived_choice_string(
        values, "ALU_ELAU_SPEED",
        {{"ALU_ELAU_SPEED_SLOW", "slow"},
         {"ALU_ELAU_SPEED_MEDIUM", "medium"},
         {"ALU_ELAU_SPEED_FAST", "fast"}},
        "fast")));
    if (elau_speed != "slow" && elau_speed != "medium" &&
        elau_speed != "fast") {
      err("ALU_ELAU_SPEED='" + elau_speed +
          "' 非法：只允许 slow/medium/fast");
    }
    for (const auto& [symbol, choice] : ChoiceList{
             {"ALU_ELAU_SPEED_SLOW", "slow"},
             {"ALU_ELAU_SPEED_MEDIUM", "medium"},
             {"ALU_ELAU_SPEED_FAST", "fast"}}) {
      if (as_bool(values, std::string(symbol), false) &&
          std::string(choice) != elau_speed) {
        err(std::string(symbol) + "=y 与 ALU_ELAU_SPEED='" + elau_speed +
            "' 不一致；请重新运行 menuconfig/olddefconfig");
      }
    }
  }
  if (alu_adder_impl == "carry_select") {
    const long long group = as_int(values, "ALU_CARRY_SELECT_GROUP", 8);
    if (group < 2 || !is_power_of_two(group) || group > 64 ||
        xlen % group != 0) {
      err("ALU_CARRY_SELECT_GROUP=" + std::to_string(group) +
          " 非法：必须是能整除 XLEN 的 2 的幂（2..64）");
    }
  }
  const std::string idu_minimizer = lower_ascii(strip(derived_choice_string(
      values, "IDU_DECODE_MINIMIZER",
      {{"IDU_DECODE_QMC", "qmc"},
       {"IDU_DECODE_ESPRESSO", "espresso"},
       {"IDU_DECODE_AUTO", "auto"},
       {"IDU_DECODE_NONE", "none"},
       {"IDU_DECODE_BDD", "bdd"},
       {"IDU_DECODE_SAT", "sat"}},
      "qmc")));
  if (idu_minimizer != "qmc" && idu_minimizer != "espresso" &&
      idu_minimizer != "auto" && idu_minimizer != "none" &&
      idu_minimizer != "bdd" && idu_minimizer != "sat") {
    err("IDU_DECODE_MINIMIZER='" + idu_minimizer +
        "' 非法：只允许 qmc/espresso/auto/none/bdd/sat");
  }
  for (const auto& [symbol, choice] : ChoiceList{
           {"IDU_DECODE_QMC", "qmc"},
           {"IDU_DECODE_ESPRESSO", "espresso"},
           {"IDU_DECODE_AUTO", "auto"},
           {"IDU_DECODE_NONE", "none"},
           {"IDU_DECODE_BDD", "bdd"},
           {"IDU_DECODE_SAT", "sat"}}) {
    if (as_bool(values, std::string(symbol), false) &&
        std::string(choice) != idu_minimizer) {
      err(std::string(symbol) + "=y 与 IDU_DECODE_MINIMIZER='" +
          idu_minimizer + "' 不一致；请重新运行 menuconfig/olddefconfig");
    }
  }
  // MUL GPC 规则镜像 src/config/MULGPCConfig.scala 的
  // require：K/R 范围、输出权重数量必须等于 R、权重偏移非负。
  // MULGPCConfig 在 elaboration 中始终构造，因此即使当前乘法器不是
  // Wallace/Dadda 也检查这些显式配置，避免到 L2 才失败。
  const long long gpc_inputs = as_int(values, "MUL_COMPRESSOR_INPUTS", 3);
  if (gpc_inputs < 3 || gpc_inputs > 64) {
    err("MUL_COMPRESSOR_INPUTS=" + std::to_string(gpc_inputs) +
        " 非法：MUL GPC K 必须在 3..64");
  }
  const long long gpc_outputs = as_int(values, "MUL_COMPRESSOR_OUTPUTS", 2);
  if (gpc_outputs < 1 || gpc_outputs > 64) {
    err("MUL_COMPRESSOR_OUTPUTS=" + std::to_string(gpc_outputs) +
        " 非法：MUL GPC R 必须在 1..64");
  }
  const std::string gpc_offsets_text =
      as_str(values, "MUL_COMPRESSOR_OUTPUT_OFFSETS", "0,1");
  std::vector<long long> gpc_offsets;
  bool gpc_offsets_valid = true;
  std::size_t item_begin = 0;
  for (;;) {
    const std::size_t comma = gpc_offsets_text.find(',', item_begin);
    const std::string item = strip(std::string_view(gpc_offsets_text)
                                       .substr(item_begin,
                                               comma == std::string::npos
                                                   ? std::string::npos
                                                   : comma - item_begin));
    const auto parsed = parse_integer(item);
    if (!parsed) {
      err("MUL_COMPRESSOR_OUTPUT_OFFSETS='" + gpc_offsets_text +
          "' 非法：第 " + std::to_string(gpc_offsets.size() + 1) +
          " 项不是整数");
      gpc_offsets_valid = false;
      break;
    }
    if (*parsed < 0) {
      err("MUL_COMPRESSOR_OUTPUT_OFFSETS 第 " +
          std::to_string(gpc_offsets.size() + 1) + " 项=" +
          std::to_string(*parsed) +
          " 非法：MUL GPC 输出权重偏移必须非负");
      gpc_offsets_valid = false;
    }
    gpc_offsets.push_back(*parsed);
    if (comma == std::string::npos) {
      break;
    }
    item_begin = comma + 1;
  }
  if (gpc_offsets_valid &&
      gpc_offsets.size() != static_cast<std::size_t>(gpc_outputs)) {
    err("MUL_COMPRESSOR_OUTPUT_OFFSETS 项数=" +
        std::to_string(gpc_offsets.size()) + " 与 MUL_COMPRESSOR_OUTPUTS=" +
        std::to_string(gpc_outputs) +
        " 不一致：MUL GPC 输出权重数量必须等于 R");
  }
  const long long gpc_cout_offset =
      as_int(values, "MUL_COMPRESSOR_COUT_OFFSET", 1);
  if (gpc_cout_offset < 0) {
    err("MUL_COMPRESSOR_COUT_OFFSET=" +
        std::to_string(gpc_cout_offset) +
        " 非法：MUL GPC Cout 权重偏移必须非负");
  }
  const bool has_s = as_bool(values, "HAS_S", false);
  const bool has_mmu = as_bool(values, "HAS_MMU", false);
  if (has_mmu && !has_s) {
    err("HAS_MMU=y 需要 HAS_S=y：MMU 依赖 S 模式 satp/页错误入口");
  }
  if (as_bool(values, "HAS_TLB", false) && !has_mmu) {
    err("HAS_TLB=y 需要 HAS_MMU=y：TLB 是 MMU 的可选加速器，"
        "不能脱离 MMU 实例化");
  }
  const long long levels = as_int(values, "MMU_LEVELS", xlen == 64 ? 3 : 2);
  if (levels < 1 || levels > kMaxMmuLevels) {
    err("MMU_LEVELS=" + std::to_string(levels) +
        " 非法：当前 RTL fillLevel 只支持 1..8 级");
  }
  if (as_bool(values, "HAS_PMP", false)) {
    const long long pmp_entries = as_int(values, "PMP_ENTRIES", 16);
    if (pmp_entries < 1 || pmp_entries > 16) {
      err("PMP_ENTRIES=" + std::to_string(pmp_entries) +
          " 非法：必须在 1..16");
    }
    const long long pmp_granularity =
        as_int(values, "PMP_GRANULARITY_LOG2", 6);
    if (pmp_granularity < 2 || pmp_granularity > 30) {
      err("PMP_GRANULARITY_LOG2=" + std::to_string(pmp_granularity) +
          " 非法：必须在 2..30");
    }
  }
  const long long pte_size =
      as_int(values, "MMU_PTE_SIZE_BYTES", xlen == 64 ? 8 : 4);
  if (pte_size <= 0 || !is_power_of_two(pte_size)) {
    err("MMU_PTE_SIZE_BYTES=" + std::to_string(pte_size) +
        " 非法：必须是正的 2 的幂；"
        "当前 RTL 实际只实现 4B/8B，其他值由生成器/elaboration 明确拒绝");
  }
  const long long page_size = as_int(values, "MMU_PAGE_SIZE_BYTES", 4096);
  long long page_bits = 0;
  if (!is_power_of_two(page_size)) {
    err("MMU_PAGE_SIZE_BYTES=" + std::to_string(page_size) +
        " 非法：必须是 2 的幂，"
        "当前实现可表示 4B..1073741824B");
  } else if (page_size < kPageSizeMin || page_size > kPageSizeMax) {
    err("MMU_PAGE_SIZE_BYTES=" + std::to_string(page_size) +
        " 超出当前可实现范围 4..1073741824（pageSizeBytes 为 32 位 "
        "有符号 Int，最大 2 的幂为 1GiB）");
  } else {
    page_bits = log2_int(page_size);
  }
  const long long table_size =
      as_int(values, "MMU_PAGE_TABLE_SIZE_BYTES", 4096);
  if (!is_power_of_two(table_size)) {
    err("MMU_PAGE_TABLE_SIZE_BYTES=" + std::to_string(table_size) +
        " 非法：必须是 2 的幂");
  } else if (table_size < kPageTableSizeMin) {
    err("MMU_PAGE_TABLE_SIZE_BYTES=" + std::to_string(table_size) +
        " 非法：至少 8B（每级至少 2 个 PTE）");
  }
  if (pte_size > 0 && table_size % pte_size != 0) {
    err("MMU_PAGE_TABLE_SIZE_BYTES=" + std::to_string(table_size) +
        " 必须能被 MMU_PTE_SIZE_BYTES=" + std::to_string(pte_size) + " 整除");
  } else if (pte_size > 0) {
    const long long entries = table_size / pte_size;
    if (entries < 2 || !is_power_of_two(entries)) {
      err("每级页表项数=" + std::to_string(entries) +
          " 非法：必须是至少为 2 的 2 的幂 "
          "（table=" + std::to_string(table_size) +
          ", pte=" + std::to_string(pte_size) + "）");
    }
  }
  const std::string geometry = lower_ascii(derived_choice_string(
      values, "MMU_GEOMETRY_MODE",
      {{"MMU_GEOMETRY_CUSTOM", "custom"},
       {"MMU_GEOMETRY_STANDARD", "standard"}},
      "standard"));
  if (geometry != "standard" && geometry != "custom") {
    err("MMU_GEOMETRY_MODE='" + geometry + "' 非法：只允许 standard/custom");
  }
  const std::string pte_format = derived_choice_string(
      values, "MMU_PTE_FORMAT",
      {{"MMU_PTE_CUSTOM", "custom"},
       {"MMU_PTE_RISCV64", "riscv64"},
       {"MMU_PTE_RISCV32", "riscv32"}},
      xlen == 64 ? "riscv64" : "riscv32");
  if (pte_format != "riscv32" && pte_format != "riscv64" &&
      pte_format != "custom") {
    err("MMU_PTE_FORMAT='" + pte_format +
        "' 非法：只允许 riscv32/riscv64/custom");
  }
  // Independent standard-geometry validation.  The canonical tuples come
  // from MMUGeometry.ixx, but every Kconfig field is still compared on its own
  // so a mismatch names the symbol that must change instead of only saying
  // "geometry is not standard".
  if (has_mmu && xlen == 32 && geometry == "standard") {
    if (levels != static_cast<long long>(MMU::kSv32.Levels)) {
      err("RV32 STANDARD 的 MMU_LEVELS=" + std::to_string(levels) +
          " 非法：只允许 " + std::to_string(MMU::kSv32.Levels) + "(Sv32)");
    }
    if (pte_size != static_cast<long long>(MMU::kSv32.PTESize)) {
      err("RV32 STANDARD 要求 MMU_PTE_SIZE_BYTES=" +
          std::to_string(MMU::kSv32.PTESize));
    }
    if (page_size != static_cast<long long>(MMU::kSv32.PageSize)) {
      err("RV32 STANDARD 要求 MMU_PAGE_SIZE_BYTES=" +
          std::to_string(MMU::kSv32.PageSize));
    }
    if (table_size !=
        static_cast<long long>(MMU::kSv32.PageTableSize)) {
      err("RV32 STANDARD 要求 MMU_PAGE_TABLE_SIZE_BYTES=" +
          std::to_string(MMU::kSv32.PageTableSize));
    }
    if (pte_format != std::string{MMU::kSv32.PTEFormat}) {
      err("RV32 STANDARD 要求 MMU_PTE_FORMAT=" +
          std::string{MMU::kSv32.PTEFormat});
    }
    if (pte_size == static_cast<long long>(MMU::kSv32.PTESize) &&
        !standard_pte_layout(values, 32)) {
      err("RV32 STANDARD 要求标准 32-bit PTE 字段布局");
    }
  }
  if (has_mmu && xlen == 64 && geometry == "standard") {
    // Sv39 and Sv48 share PTE size, page size, table size and PTE format.
    if (levels != static_cast<long long>(MMU::kSv39.Levels) &&
        levels != static_cast<long long>(MMU::kSv48.Levels)) {
      err("RV64 STANDARD 的 MMU_LEVELS=" + std::to_string(levels) +
          " 非法：只允许 " + std::to_string(MMU::kSv39.Levels) +
          "(Sv39) 或 " + std::to_string(MMU::kSv48.Levels) +
          "(Sv48)；非标准级数请显式选择 "
          "MMU_GEOMETRY_CUSTOM");
    }
    if (pte_size != static_cast<long long>(MMU::kSv39.PTESize)) {
      err("RV64 STANDARD 要求 MMU_PTE_SIZE_BYTES=" +
          std::to_string(MMU::kSv39.PTESize));
    }
    if (page_size != static_cast<long long>(MMU::kSv39.PageSize)) {
      err("RV64 STANDARD 要求 MMU_PAGE_SIZE_BYTES=" +
          std::to_string(MMU::kSv39.PageSize));
    }
    if (table_size !=
        static_cast<long long>(MMU::kSv39.PageTableSize)) {
      err("RV64 STANDARD 要求 MMU_PAGE_TABLE_SIZE_BYTES=" +
          std::to_string(MMU::kSv39.PageTableSize));
    }
    if (pte_format != std::string{MMU::kSv39.PTEFormat}) {
      err("RV64 STANDARD 要求 MMU_PTE_FORMAT=" +
          std::string{MMU::kSv39.PTEFormat});
    }
    if (page_size == static_cast<long long>(MMU::kSv39.PageSize) &&
        table_size == static_cast<long long>(MMU::kSv39.PageTableSize) &&
        pte_size == static_cast<long long>(MMU::kSv39.PTESize)) {
      const long long address_bits = 12 + levels * 9;
      if (address_bits != 39 && address_bits != 48) {
        err("RV64 STANDARD 几何算出 " + std::to_string(address_bits) +
            " 位 VA，只支持 39(Sv39)/48(Sv48)");
      }
    }
    if (pte_size == static_cast<long long>(MMU::kSv39.PTESize) &&
        !standard_pte_layout(values, 64)) {
      err("RV64 STANDARD 要求标准 64-bit PTE 字段布局");
    }
  }
  if (has_mmu && geometry == "custom") {
    if (xlen != 64) {
      err("MMU_GEOMETRY_MODE=custom 只用于 RV64；RV32 自定义几何使用 STANDARD");
    }
    const long long satp_mode = as_int(values, "MMU_CUSTOM_SATP_MODE", 10);
    if (satp_mode < 10 || satp_mode > 15) {
      err("MMU_CUSTOM_SATP_MODE=" + std::to_string(satp_mode) +
          " 非法：必须使用保留的 satp MODE 10..15，不能复用标准 8/9");
    }
    if (pte_size > 0 && is_power_of_two(pte_size)) {
      const long long pte_bits = pte_size * 8;
      const long long ppn_low = as_int(values, "MMU_PTE_PPN_LOW", 10);
      const long long ppn_high =
          as_int(values, "MMU_PTE_PPN_HIGH", pte_size == 8 ? 53 : 31);
      const std::vector<long long> flags = {
          as_int(values, "MMU_PTE_VALID_BIT", 0),
          as_int(values, "MMU_PTE_READ_BIT", 1),
          as_int(values, "MMU_PTE_WRITE_BIT", 2),
          as_int(values, "MMU_PTE_EXEC_BIT", 3),
          as_int(values, "MMU_PTE_USER_BIT", 4),
          as_int(values, "MMU_PTE_GLOBAL_BIT", 5),
          as_int(values, "MMU_PTE_A_BIT", 6),
          as_int(values, "MMU_PTE_D_BIT", 7),
      };
      if (std::any_of(flags.begin(), flags.end(),
                      [pte_bits](long long bit) {
                        return bit < 0 || bit >= pte_bits;
                      })) {
        err("PTE 标志位必须位于 0.." + std::to_string(pte_bits - 1));
      }
      std::vector<long long> sorted_flags = flags;
      std::sort(sorted_flags.begin(), sorted_flags.end());
      if (std::adjacent_find(sorted_flags.begin(), sorted_flags.end()) !=
          sorted_flags.end()) {
        err("PTE 标志位不能重复");
      }
      if (!(8 <= ppn_low && ppn_low <= ppn_high && ppn_high < pte_bits)) {
        err("PTE PPN 位范围非法：[" + std::to_string(ppn_high) + ":" +
            std::to_string(ppn_low) + "]，要求 8 <= low <= high < " +
            std::to_string(pte_bits));
      }
      if (std::any_of(flags.begin(), flags.end(),
                      [ppn_low, ppn_high](long long bit) {
                        return ppn_low <= bit && bit <= ppn_high;
                      })) {
        err("PTE 标志位不能与 PPN 字段 [" + std::to_string(ppn_high) + ":" +
            std::to_string(ppn_low) + "] 重叠");
      }
      if (std::any_of(flags.begin(), flags.end(),
                      [ppn_high](long long bit) { return bit > ppn_high; })) {
        err("PTE 标志位必须位于 PPN 高位(" + std::to_string(ppn_high) +
            ")以下");
      }
      if (pte_format == "riscv64" &&
          (pte_bits != 64 || !standard_pte_layout(values, 64))) {
        err("MMU_PTE_FORMAT=riscv64 要求 64-bit PTE 与标准字段布局");
      }
      if (pte_format == "riscv32" &&
          (pte_bits != 32 || !standard_pte_layout(values, 32))) {
        err("MMU_PTE_FORMAT=riscv32 要求 32-bit PTE 与标准字段布局");
      }
      const std::string ad_mode = derived_choice_string(
          values, "MMU_AD_MODE",
          {{"MMU_AD_HARDWARE", "hardware"},
           {"MMU_AD_IGNORE", "ignore"},
           {"MMU_AD_FAULT", "fault"}},
          "fault");
      if (ad_mode == "hardware" && pte_size > 4 &&
          (flags[6] >= 32 || flags[7] >= 32)) {
        err("MMU_AD_MODE=hardware 且 PTE=" + std::to_string(pte_size) +
            "B 时，A/D 位必须在低 32 位字内（<32）；当前 32 位页表写端口"
            "无法更新高字");
      }
      if (page_bits) {
        const long long ppn_bits = ppn_high - ppn_low + 1;
        const long long paddr_ppn_bits =
            std::min<long long>(ppn_bits, 64 - page_bits);
        const long long satp_ppn_bits =
            std::min<long long>(kSatpPpnBits, 64 - page_bits);
        if (paddr_ppn_bits < 1) {
          err("pageBits(" + std::to_string(page_bits) +
              ") 已占满 64 位物理地址，PTE PPN 位宽(" +
              std::to_string(ppn_bits) + ") 没有可用位");
        }
        if (satp_ppn_bits < 1) {
          err("pageBits(" + std::to_string(page_bits) +
              ") 已占满 64 位物理地址，satp.PPN(44 位) 没有可用位");
        }
        const long long index_bits =
            (pte_size > 0 && table_size % pte_size == 0 &&
             is_power_of_two(table_size / pte_size))
                ? log2_int(table_size / pte_size)
                : 0;
        const long long address_bits = page_bits + levels * index_bits;
        if (address_bits < 2 || address_bits > 64) {
          err("CUSTOM 几何地址位宽=" + std::to_string(address_bits) +
              " 非法：pageBits + levels * indexBits 必须在 2..64");
        }
        if (as_bool(values, "MMU_SUPERPAGE", false) &&
            ppn_bits < (levels - 1) * index_bits) {
          err("超级页对齐位(" + std::to_string((levels - 1) * index_bits) +
              ")超过 PTE PPN 位宽(" + std::to_string(ppn_bits) +
              ")，无法正确检查");
        }
      }
    }
  }
  if (as_bool(values, "SBI_ENABLE", false)) {
    const std::string sbi_impl = derived_choice_string(
        values, "SBI_IMPL",
        {{"SBI_IMPL_OPENSBI", "opensbi"},
         {"SBI_IMPL_RUSTSBI", "rustsbi"}},
        "none");
    if (sbi_impl == "none") {
      err("SBI_ENABLE=y 但未选择 SBI 实现（SBI_IMPL_OPENSBI/RUSTSBI）");
    }
    const long long base =
        as_int(values, "SBI_FW_BASE", defaults::SBIFWBase(ram_base));
    const long long size =
        as_int(values, "SBI_FW_SIZE", defaults::SBIFWSize());
    const long long next_addr =
        as_int(values, "SBI_NEXT_ADDR", defaults::SBINextAddress(xlen));
    if (base <= 0 || base % 4096 != 0) {
      err("SBI_FW_BASE=" + hex0x(base) + " 必须是正的 4 KiB 对齐地址");
    }
    if (size <= 0 || size % 4096 != 0) {
      err("SBI_FW_SIZE=" + hex0x(size) + " 必须是正的 4 KiB 倍数");
    }
    if (next_addr <= base) {
      err("SBI_NEXT_ADDR 必须大于 SBI_FW_BASE");
    } else if (base > 0 && size > 0 && base + size > next_addr) {
      err("SBI_FW_BASE+SBI_FW_SIZE=" + hex0x(base + size) + " 越过 "
          "SBI_NEXT_ADDR=" + hex0x(next_addr) + "，固件会覆盖 next-stage");
    } else {
      const long long jump_align =
          xlen == 64 ? 2 * 1024 * 1024 : 4 * 1024 * 1024;
      if (next_addr % jump_align != 0) {
        err("SBI_NEXT_ADDR=" + hex0x(next_addr) + " 必须按 " +
            std::to_string(jump_align / 1024 / 1024) + " MiB 对齐（RV" +
            std::to_string(xlen) + "）");
      }
    }
    if (as_bool(values, "SBI_FDT_ENABLE", false)) {
      const long long fdt_addr =
          as_int(values, "SBI_FDT_ADDR", defaults::SBIFDTAddress());
      const std::string fdt_path =
          as_str(values, "SBI_FDT_PATH", "dts/npc.dts");
      if (fdt_path.empty()) {
        err("SBI_FDT_ENABLE=y 但 SBI_FDT_PATH 为空");
      }
      if (fdt_addr % 8 != 0) {
        err("SBI_FDT_ADDR=" + hex0x(fdt_addr) + " 必须按 8 字节对齐");
      }
      constexpr long long fdt_reserve = 0x10000;
      if (fdt_addr < ram_base || fdt_addr + fdt_reserve > ram_end) {
        err("SBI_FDT_ADDR=" + hex0x(fdt_addr) + " 超出 NPC RAM " +
            "[" + hex0x(ram_base) + ", " + hex0x(ram_end) + ")，或末尾越过 RAM");
      }
      const long long fw_end = base + size;
      if (fdt_addr < fw_end && fdt_addr + fdt_reserve > base) {
        err("SBI_FDT_ADDR=" + hex0x(fdt_addr) + " 与 SBI 固件区 "
            "[" + hex0x(ram_base) + ", " + hex0x(fw_end) + ") 重叠");
      }
      if (fdt_addr < next_addr) {
        if (fdt_addr + fdt_reserve > next_addr) {
          err("SBI_FDT_ADDR=" + hex0x(fdt_addr) +
              " 位于 next-stage 之前，"
              "但 64 KiB 保留区越过 SBI_NEXT_ADDR=" + hex0x(next_addr));
        }
      } else if (fdt_addr < next_addr + 0x1000) {
        err("SBI_FDT_ADDR=" + hex0x(fdt_addr) +
            " 覆盖 next-stage 入口页 " + hex0x(next_addr) + ".." +
            hex0x(next_addr + 0x1000));
      }
    }
    if (sbi_impl == "opensbi") {
      if (!as_bool(values, "RISCV_A", false)) {
        err("SBI_IMPL_OPENSBI 需要 RISCV_A=y（_start 使用 amoswap.w）");
      }
      if (!has_s) {
        err("SBI_IMPL_OPENSBI 需要 HAS_S=y");
      }
      if (!as_bool(values, "HAS_PMP", false)) {
        err("SBI_IMPL_OPENSBI 需要 HAS_PMP=y（隔离 M/S 访问）");
      }
    }
  }
  if (as_bool(values, "LINUX_BOOT_ENABLE", false)) {
    if (!as_bool(values, "SBI_ENABLE", false)) {
      err("LINUX_BOOT_ENABLE=y 需要 SBI_ENABLE=y");
    }
    if (!as_bool(values, "SBI_FDT_ENABLE", false)) {
      err("LINUX_BOOT_ENABLE=y 需要 SBI_FDT_ENABLE=y（Linux 需要 a1=DTB）");
    }
    if (!has_s) {
      err("LINUX_BOOT_ENABLE=y 需要 HAS_S=y");
    }
    if (!has_mmu) {
      err("LINUX_BOOT_ENABLE=y 需要 HAS_MMU=y");
    }
    if (!as_bool(values, "RISCV_M", false)) {
      err("LINUX_BOOT_ENABLE=y 需要 RISCV_M=y（Linux 使用乘除法）");
    }
    if (!as_bool(values, "RISCV_A", false)) {
      err("LINUX_BOOT_ENABLE=y 需要 RISCV_A=y（Linux 原子操作）");
    }
    if (as_str(values, "LINUX_IMAGE_PATH", "").empty()) {
      err("LINUX_BOOT_ENABLE=y 但 LINUX_IMAGE_PATH 为空");
    }
    const long long next_addr =
        as_int(values, "SBI_NEXT_ADDR", defaults::SBINextAddress(xlen));
    const long long fdt_addr =
        as_int(values, "SBI_FDT_ADDR", defaults::SBIFDTAddress());
    constexpr long long fdt_reserve = 0x10000;
    const long long fw_base =
        as_int(values, "SBI_FW_BASE", defaults::SBIFWBase(ram_base));
    const long long fw_size =
        as_int(values, "SBI_FW_SIZE", defaults::SBIFWSize());
    const long long fw_end = fw_base + fw_size;
    const std::string mmu_type = linux_mmu_type(values, xlen);
    if (mmu_type.empty()) {
      err("LINUX_BOOT_ENABLE=y 要求标准 Sv32/Sv39/Sv48 MMU 几何；"
          "CUSTOM 或其他非标准几何不能伪装成标准 mmu-type");
    }
    if (as_bool(values, "LINUX_INITRAMFS_ENABLE", false)) {
      const std::string initramfs_path =
          as_str(values, "LINUX_INITRAMFS_PATH", "");
      if (initramfs_path.empty()) {
        err("LINUX_INITRAMFS_ENABLE=y 但 LINUX_INITRAMFS_PATH 为空");
      }
      const long long initrd_addr =
          as_int(values, "LINUX_INITRAMFS_ADDR", defaults::LinuxInitramfsAddress());
      if (initrd_addr % 4096 != 0) {
        err("LINUX_INITRAMFS_ADDR=" + hex0x(initrd_addr) + " 必须按 "
            "4 KiB 对齐");
      }
      if (initrd_addr < ram_base || initrd_addr >= ram_end) {
        err("LINUX_INITRAMFS_ADDR=" + hex0x(initrd_addr) + " 超出 NPC RAM " +
            "[" + hex0x(ram_base) + ", " + hex0x(ram_end) + ")");
      }
      if (initrd_addr < next_addr + 0x1000) {
        err("LINUX_INITRAMFS_ADDR=" + hex0x(initrd_addr) + " 落在 "
            "Linux Image 入口 " + hex0x(next_addr) +
            " 附近；initramfs 必须位于 Image 之后");
      }
      if (initrd_addr < fw_end && initrd_addr + 0x1000 > fw_base) {
        err("LINUX_INITRAMFS_ADDR=" + hex0x(initrd_addr) + " 与 SBI 固件区 " +
            "[" + hex0x(ram_base) + ", " + hex0x(fw_end) + ") 重叠");
      }
      if (fdt_addr <= initrd_addr && initrd_addr < fdt_addr + fdt_reserve) {
        err("LINUX_INITRAMFS_ADDR=" + hex0x(initrd_addr) + " 落在 DTB "
            "保留区 [" + hex0x(fdt_addr) + ", " + hex0x(fdt_addr + fdt_reserve) +
            ") 内");
      }
    }
  }
  if (as_bool(values, "NPC_UBOOT_ENABLE", false)) {
    if (!as_bool(values, "SBI_ENABLE", false)) {
      err("NPC_UBOOT_ENABLE=y 需要 SBI_ENABLE=y");
    }
    if (!as_bool(values, "SBI_FDT_ENABLE", false)) {
      err("NPC_UBOOT_ENABLE=y 需要 SBI_FDT_ENABLE=y（U-Boot 需要 a1=DTB）");
    }
    const long long next_addr =
        as_int(values, "SBI_NEXT_ADDR", defaults::SBINextAddress(xlen));
    const long long fdt_addr =
        as_int(values, "SBI_FDT_ADDR", defaults::SBIFDTAddress());
    constexpr long long fdt_reserve = 0x10000;
    const std::vector<std::pair<std::string, long long>> uboot_payloads = {
        {"NPC_UBOOT_EFI_APP_ADDR", defaults::NPCUBootEFIAppAddress()},
        {"NPC_UBOOT_INITRAMFS_ADDR", defaults::NPCUBootInitramfsAddress()},
        {"NPC_UBOOT_KERNEL_ADDR", defaults::NPCUBootKernelAddress()},
    };
    long long previous_end = next_addr + 0x1000;
    for (const auto& [symbol, fallback] : uboot_payloads) {
      const long long address = as_int(values, symbol, fallback);
      if (address % 4096 != 0) {
        err(symbol + "=" + hex0x(address) + " 必须按 4 KiB 对齐");
      }
      if (address < next_addr + 0x1000) {
        err(symbol + "=" + hex0x(address) + " 覆盖 U-Boot 入口区 " +
            hex0x(next_addr) + ".." + hex0x(next_addr + 0x1000));
      }
      if (address < previous_end) {
        err(symbol + "=" + hex0x(address) + " 与前一个载荷区结束地址 " +
            hex0x(previous_end) + " 重叠或顺序错误");
      }
      if (address + 0x1000 > ram_end) {
        err(symbol + "=" + hex0x(address) + " 超出 NPC RAM 结束 " +
            hex0x(ram_end));
      }
      previous_end = address + 0x1000;
    }
    if (fdt_addr < ram_base || fdt_addr + fdt_reserve > ram_end) {
      err("SBI_FDT_ADDR=" + hex0x(fdt_addr) + " 的 64 KiB 保留区超出 "
          "NPC RAM [" + hex0x(ram_base) + ", " + hex0x(ram_end) + ")");
    }
    if (fdt_addr < previous_end) {
      err("SBI_FDT_ADDR=" + hex0x(fdt_addr) + " 与 EFI 载荷区结束地址 " +
          hex0x(previous_end) + " 重叠或顺序错误");
    }
  }
  const bool fpga_enabled =
      as_bool(values, "NPC_MODE_FPGA_ONLY", false) ||
      as_bool(values, "NPC_MODE_BOTH", false);
  if (fpga_enabled) {
    const std::string vendor =
        lower_ascii(strip(as_str(values, "FPGA_VENDOR", "amd")));
    const std::string toolchain =
        lower_ascii(strip(as_str(values, "FPGA_TOOLCHAIN", "vivado")));
    const std::string family =
        lower_ascii(strip(as_str(values, "FPGA_FAMILY", "unknown")));
    const std::vector<std::string> amd_families = {
        "7series", "ultrascale", "ultrascale_plus", "versal"};
    const std::vector<std::string> intel_families = {
        "cyclone_iv", "cyclone_v", "cyclone_10",
        "arria_10", "stratix_10", "agilex"};
    if (vendor != "amd" && vendor != "intel") {
      err("FPGA_VENDOR='" + vendor + "' 非法：只允许 amd/intel");
    }
    if (vendor == "amd" && toolchain != "vivado") {
      err("FPGA_VENDOR=amd 要求 FPGA_TOOLCHAIN=vivado，收到 '" +
          toolchain + "'");
    }
    if (vendor == "intel" && toolchain != "quartus") {
      err("FPGA_VENDOR=intel 要求 FPGA_TOOLCHAIN=quartus，收到 '" +
          toolchain + "'");
    }
    if (vendor == "amd" &&
        std::find(amd_families.begin(), amd_families.end(), family) ==
            amd_families.end()) {
      err("FPGA_FAMILY='" + family +
          "' 不是 AMD 系列：只允许 7series/ultrascale/"
          "ultrascale_plus/versal");
    }
    if (vendor == "intel" &&
        std::find(intel_families.begin(), intel_families.end(), family) ==
            intel_families.end()) {
      err("FPGA_FAMILY='" + family +
          "' 不是 Intel 系列：只允许 cyclone_iv/cyclone_v/"
          "cyclone_10/arria_10/stratix_10/agilex");
    }
    if (as_str(values, "FPGA_DEVICE", "").empty()) {
      err("FPGA 模式但 FPGA_DEVICE 为空");
    }
    const std::string bitstream = lower_ascii(
        strip(as_str(values, "FPGA_BITSTREAM_FORMAT", "bit")));
    const std::vector<std::string> amd_bitstreams = {"bit", "bin", "mcs"};
    const std::vector<std::string> intel_bitstreams = {"sof", "pof", "rbf"};
    if (vendor == "amd" &&
        std::find(amd_bitstreams.begin(), amd_bitstreams.end(), bitstream) ==
            amd_bitstreams.end()) {
      err("FPGA_BITSTREAM_FORMAT='" + bitstream +
          "' 不是 AMD 格式：只允许 bit/bin/mcs");
    }
    if (vendor == "intel" &&
        std::find(intel_bitstreams.begin(), intel_bitstreams.end(),
                  bitstream) == intel_bitstreams.end()) {
      err("FPGA_BITSTREAM_FORMAT='" + bitstream +
          "' 不是 Intel 格式：只允许 sof/pof/rbf");
    }
    if (as_bool(values, "FPGA_SIGNALTAP_ENABLE", false) &&
        vendor != "intel") {
      err("FPGA_SIGNALTAP_ENABLE=y 只适用于 Intel 器件/工具链");
    }
    if (as_bool(values, "FPGA_URAM_ENABLE", false) &&
        !(vendor == "amd" &&
          (family == "ultrascale_plus" || family == "versal"))) {
      err("FPGA_URAM_ENABLE=y 只适用于 AMD UltraScale+/Versal");
    }
    const std::string memory_model = lower_ascii(
        strip(as_str(values, "FPGA_MEMORY_MODEL", "ddr")));
    if (memory_model != "ddr" && memory_model != "bram_only") {
      err("FPGA_MEMORY_MODEL='" + memory_model +
          "' 非法：只允许 ddr/bram_only");
    }
    if (memory_model == "ddr") {
      const long long ddr_width =
          as_int(values, "FPGA_DDR_DATA_WIDTH", 64);
      if (ddr_width < 8 || ddr_width > 512 ||
          !is_power_of_two(ddr_width)) {
        err("FPGA_DDR_DATA_WIDTH=" + std::to_string(ddr_width) +
            " 必须是 8..512 的 2 的幂");
      }
      const std::string ddr_type = lower_ascii(
          strip(as_str(values, "FPGA_DDR_TYPE", "ddr4")));
      const std::vector<std::string> ddr_types = {
          "ddr3", "ddr4", "lpddr4", "lpddr5"};
      if (std::find(ddr_types.begin(), ddr_types.end(), ddr_type) ==
          ddr_types.end()) {
        err("FPGA_DDR_TYPE='" + ddr_type +
            "' 非法：只允许 ddr3/ddr4/lpddr4/lpddr5");
      }
      const std::string ddr_controller = lower_ascii(
          strip(as_str(values, "FPGA_DDR_CONTROLLER", "ysyx_soc")));
      const std::vector<std::string> ddr_controllers = {
          "ysyx_soc", "vendor", "custom"};
      if (std::find(ddr_controllers.begin(), ddr_controllers.end(),
                    ddr_controller) == ddr_controllers.end()) {
        err("FPGA_DDR_CONTROLLER='" + ddr_controller +
            "' 非法：只允许 ysyx_soc/vendor/custom");
      }
      const std::string ddr_phy = lower_ascii(
          strip(as_str(values, "FPGA_DDR_PHY", "vendor")));
      if (ddr_phy != "vendor" && ddr_phy != "custom") {
        err("FPGA_DDR_PHY='" + ddr_phy +
            "' 非法：只允许 vendor/custom");
      }
      const std::string ddr_voltage = strip(
          as_str(values, "FPGA_DDR_VOLTAGE", "1.2"));
      const std::vector<std::string> ddr_voltages = {
          "1.1", "1.2", "1.35", "1.5"};
      if (std::find(ddr_voltages.begin(), ddr_voltages.end(),
                    ddr_voltage) == ddr_voltages.end()) {
        err("FPGA_DDR_VOLTAGE='" + ddr_voltage +
            "' 非法：只允许 1.1/1.2/1.35/1.5");
      }
    }
    if (as_bool(values, "FPGA_ILA_ENABLE", false)) {
      const long long depth = as_int(values, "FPGA_ILA_DEPTH", 1024);
      if (!is_power_of_two(depth)) {
        err("FPGA_ILA_DEPTH=" + std::to_string(depth) +
            " 必须是 2 的幂");
      }
      const std::string storage = lower_ascii(
          strip(as_str(values, "FPGA_ILA_STORAGE", "bram")));
      if (storage != "bram" && storage != "uram") {
        err("FPGA_ILA_STORAGE='" + storage +
            "' 非法：只允许 bram/uram");
      }
      if (storage == "uram" &&
          !(vendor == "amd" &&
            (family == "ultrascale_plus" || family == "versal"))) {
        err("FPGA_ILA_STORAGE=uram 只适用于 AMD UltraScale+/Versal");
      }
    }
    if (as_bool(values, "FPGA_SIGNALTAP_ENABLE", false)) {
      const long long depth =
          as_int(values, "FPGA_SIGNALTAP_DEPTH", 1024);
      if (!is_power_of_two(depth)) {
        err("FPGA_SIGNALTAP_DEPTH=" + std::to_string(depth) +
            " 必须是 2 的幂");
      }
    }
    const std::string program_mode = lower_ascii(
        strip(as_str(values, "FPGA_PROGRAM_MODE", "jtag")));
    const std::vector<std::string> program_modes = {
        "jtag", "qspi", "sd", "emmc", "net"};
    if (std::find(program_modes.begin(), program_modes.end(),
                  program_mode) == program_modes.end()) {
      err("FPGA_PROGRAM_MODE='" + program_mode +
          "' 非法：只允许 jtag/qspi/sd/emmc/net");
    }
    const long long flash_offset = as_int(values, "FPGA_FLASH_OFFSET", 0);
    if (flash_offset < 0) {
      err("FPGA_FLASH_OFFSET 不能为负数");
    }
  }
  // PMA 区域表：检查范围、重叠和复位入口。
  // FPGA-only 下整个 PMA 菜单是隐藏的，Kconfig 不会写出这些符号；此时
  // 用默认表硬套会检查一份并不存在的地址映射，因此直接跳过。
  if (!fpga_only) {
    struct PmaRange {
      const char *name;
      const char *baseKey;
      const char *sizeKey;
      long long defaultBase;
      long long defaultSize;
      bool executable;
    };
    const bool linux_map =
        as_bool(values, "SOC_MEMORY_MAP_LINUX", false);
    const long long mrom_base =
        as_int(values, "PMA_MROM_BASE", defaults::PMAMROMBase());
    const long long flash_base =
        as_int(values, "PMA_FLASH_BASE", defaults::PMAFlashBase());
    const PmaRange pmaRanges[] = {
        {"CLINT", "PMA_CLINT_BASE", "PMA_CLINT_SIZE",
         defaults::PMACLINTBase(), defaults::PMACLINTSize(), false},
        {"SRAM", "PMA_SRAM_BASE", "PMA_SRAM_SIZE", defaults::PMASRAMBase(),
         defaults::PMASRAMSize(), true},
        {"UART", "PMA_UART_BASE", "PMA_UART_SIZE", defaults::PMAUARTBase(),
         defaults::PMAUARTSize(), false},
        {"SPI", "PMA_SPI_BASE", "PMA_SPI_SIZE", defaults::PMASPIBase(),
         defaults::PMASPISize(), false},
        {"GPIO", "PMA_GPIO_BASE", "PMA_GPIO_SIZE", defaults::PMAGPIOBase(),
         defaults::PMAGPIOSize(), false},
        {"KEYBOARD", "PMA_KEYBOARD_BASE", "PMA_KEYBOARD_SIZE",
         defaults::PMAKeyboardBase(), defaults::PMAKeyboardSize(), false},
        {"VGA", "PMA_VGA_BASE", "PMA_VGA_SIZE", defaults::PMAVGABase(),
         defaults::PMAVGASize(), false},
        {"MROM", "PMA_MROM_BASE", "PMA_MROM_SIZE", mrom_base,
         defaults::PMAMROMSize(), true},
        {"FLASH", "PMA_FLASH_BASE", "PMA_FLASH_SIZE",
         defaults::PMAFlashBase(), defaults::PMAFlashSize(), true},
        {"PSRAM", "PMA_PSRAM_BASE", "PMA_PSRAM_SIZE",
         defaults::PMAPSRAMBase(linux_map, fpga_only),
         defaults::PMAPSRAMSize(), true},
        {"SDRAM", "PMA_SDRAM_BASE", "PMA_SDRAM_SIZE",
         defaults::PMASDRAMBase(linux_map, fpga_only),
         defaults::PMASDRAMSize(linux_map, fpga_only), true},
        {"CHIPLINK_MMIO", "PMA_CHIPLINK_MMIO_BASE", "PMA_CHIPLINK_MMIO_SIZE",
         defaults::PMACHIPLINKMMIOBase(), defaults::PMACHIPLINKMMIOSize(),
         false},
        {"CHIPLINK_MEM", "PMA_CHIPLINK_MEM_BASE", "PMA_CHIPLINK_MEM_SIZE",
         defaults::PMACHIPLINKMEMBase(), defaults::PMACHIPLINKMEMSize(), true},
    };
    struct CheckedPma {
      const char *name;
      unsigned long long base;
      unsigned long long size;
      bool executable;
    };
    std::vector<CheckedPma> checkedPma;
    const unsigned long long pmaLimit = 1ULL << 32;
    for (const auto &range : pmaRanges) {
      const long long base =
          as_int(values, range.baseKey, range.defaultBase);
      const long long size =
          as_int(values, range.sizeKey, range.defaultSize);
      if (base < 0 || size <= 0 ||
          static_cast<unsigned long long>(base) +
                  static_cast<unsigned long long>(size) >
              pmaLimit) {
        err(std::string("PMA ") + range.name + " 范围非法：base=" +
            hex0x(base) + ", size=" + hex0x(size));
        continue;
      }
      checkedPma.push_back(
          {range.name, static_cast<unsigned long long>(base),
           static_cast<unsigned long long>(size), range.executable});
    }
    for (std::size_t i = 0; i < checkedPma.size(); ++i) {
      for (std::size_t j = i + 1; j < checkedPma.size(); ++j) {
        const auto &lhs = checkedPma[i];
        const auto &rhs = checkedPma[j];
        if (lhs.base < rhs.base + rhs.size &&
            rhs.base < lhs.base + lhs.size) {
          err(std::string("PMA 区域重叠：") + lhs.name + " 与 " + rhs.name);
        }
      }
    }
    const long long resetAddr = as_int(
        values, "PMA_SOC_RESET_ADDR", defaults::PMASOCResetAddress(flash_base));
    bool resetInExecutable = false;
    for (const auto &range : checkedPma) {
      if (range.executable &&
          static_cast<unsigned long long>(resetAddr) >= range.base &&
          static_cast<unsigned long long>(resetAddr) <
              range.base + range.size) {
        resetInExecutable = true;
        break;
      }
    }
    if (!resetInExecutable) {
      err("PMA_SOC_RESET_ADDR=" + hex0x(resetAddr) +
          " 必须落在可执行 PMA 区域");
    }
  }
  return errors;
}

}
