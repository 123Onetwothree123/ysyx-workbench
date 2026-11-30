package ysyx_26030103.config

import _root_.ysyx_26030103.common.MULBoothConfig
import _root_.ysyx_26030103.common.PMARegion
import _root_.ysyx_26030103.common.PMAOptions
import _root_.ysyx_26030103.common.PhysicalMemoryMap
import _root_.ysyx_26030103.common.{KconfigDefaults => KconfigDefaults}
import _root_.ysyx_26030103.common.{Validation => Validation}

// NPC 的全部 elaboration 期配置：字段对应 Kconfig/环境变量，构造时统一 require 并派生开关。
case class NPCConfig(
  XLEN:                         Int = KconfigDefaults.NpcXlen,
  UseM:                         Boolean = false,
  UseA:                         Boolean = false,
  UseC:                         Boolean = false,
  // 浮点扩展：UseF/UseD 是 ISA 开关，FPUImpl 选择具体后端，
  // FPULen 是浮点寄存器/数据通路宽度，FPUProfile 承载后端的公开
  // 调优参数。当前骨架只接通配置；未接入的 backend 由 require
  // 明确拒绝，绝不静默生成没有浮点数据通路的 F/D 核。
  UseF:                         Boolean = false,
  UseD:                         Boolean = false,
  FPUImpl:                      FPUImpl = _root_.ysyx_26030103.config.FPUImpl.None,
  FPULen:                       Int = KconfigDefaults.NpcFPULen,
  FPUProfile:                   FPUProfile = _root_.ysyx_26030103.config.FPUProfile(),
  MDUImpl:                      MDUImpl = _root_.ysyx_26030103.config.MDUImpl.Standard,
  MULImpl:                      MULImpl = _root_.ysyx_26030103.config.MULImpl.ShiftAdd,
  DIVImpl:                      DIVImpl = _root_.ysyx_26030103.config.DIVImpl.Restoring,
  MDUProfile:                   MDUProfile = _root_.ysyx_26030103.config.MDUProfile(),
  // ALU 后端与加法器结构。ALU 是所有整数指令的必经路径，因此这里
  // 不做 ISA 开关；后端选择只影响实现结构，不改变 RV32/RV64 语义。
  ALUImpl:                      ALUImpl = _root_.ysyx_26030103.config.ALUImpl.Standard,
  ALUProfile:                   ALUProfile = _root_.ysyx_26030103.config.ALUProfile(),
  // 目标平台
  ResetAddress:                 Long = PMAOptions.Default.SOCResetAddress,
  CLINTBase:                    Long = PMAOptions.Default.CLINTBase,
  CLINTSize:                    Long = PMAOptions.Default.CLINTSize,
  ChipLinkMemoryBase:           Long = PMAOptions.Default.chipLinkMemBase,
  ChipLinkMemorySize:           Long = PMAOptions.Default.chipLinkMemSize,
  ICacheDrainTimeout:           Int = KconfigDefaults.ICacheDrainTimeout,
  DCacheDrainTimeout:           Int = KconfigDefaults.DCacheDrainTimeout,
  LSUDrainTimeout:              Int = KconfigDefaults.LSUDrainTimeout,
  ArbiterGrantTimeout:          Int = KconfigDefaults.ArbiterGrantTimeout,
  AXIArbCpuResponseQueueDepth:  Int = KconfigDefaults.AXIArbCpuResponseQueueDepth,
  AXIArbDMAResponseQueueDepth:  Int = KconfigDefaults.AXIArbDMAResponseQueueDepth,
  AXIXbarResponseQueueDepth:    Int = KconfigDefaults.AXIXbarResponseQueueDepth,
  // 架构/总线物理地址宽度。RV32 保持 32；RV64 由 elaborator 设为 64。
  // 该宽度同时用于 PC/分支目标、IFU/LSU、AXI、PMA/Xbar、Cache tag 与
  // BTB/RAS，避免任何一级再截断到 32 位。
  AddressWidth:                 Int = KconfigDefaults.NpcAddressWidth,
  // ysyxSoC CPU 侧接口的 XLEN/数据宽度，与 CPU XLEN 解耦：
  //   SocXLENFollowCpu=false（默认）时使用 SocXLEN；
  //   SocXLENFollowCpu=true 时 EffectiveSocXLEN=XLEN。
  // 32 位 SoC 可以搭配 64 位 CPU（访问窗口仍限制在低 4GiB）；
  SOCXLENFollowCPU:             Boolean = false,
  SocXLEN:                      Int = KconfigDefaults.NpcSocXlen,
  // APB 数据宽度：JSON 给出生效值，Scala 不再重复推导。
  APBXLENFollowSOC:             Boolean = true,
  ApbXLEN:                      Int = KconfigDefaults.NpcApbXlen,
  // 内部 AXI 数据宽度：默认随 XLEN，也可固定 32/64。
  InternalBusWidthFollowCPU:    Boolean = true,
  InternalBusWidth:             Int = KconfigDefaults.NpcInternalBusWidth,
  // 缓存
  ICacheEnable:                 Boolean = true,
  // ICache数据阵列的存储介质：寄存器阵列或同步读SRAM
  ICacheStorage:                CacheStorage = CacheStorage.Reg,
  DCacheEnable:                 Boolean = false,
  // DCache数据阵列的存储介质：寄存器阵列或同步读SRAM
  DCacheStorage:                CacheStorage = CacheStorage.Reg,
  BlockSizeLog2:                Int = KconfigDefaults.NpcBlockSizeLog2,
  IndexBits:                    Int = KconfigDefaults.NpcIndexBits,
  // 每级缓存可单独配置几何。默认值与共享的 BlockSizeLog2/IndexBits 相同；
  // 通过 elaboration 环境变量构建时（ICACHE_*/DCACHE_* 未设置则跟随
  // CACHE_BLOCK_SIZE_LOG2/CACHE_INDEX_BITS），由 Elaborate 统一填充，
  // 既有构建脚本与测试因此完全兼容。
  ICacheBlockSizeLog2:          Int = KconfigDefaults.NpcICacheBlockSizeLog2,
  ICacheIndexBits:              Int = KconfigDefaults.NpcICacheIndexBits,
  DCacheBlockSizeLog2:          Int = KconfigDefaults.NpcDCacheBlockSizeLog2,
  DCacheIndexBits:              Int = KconfigDefaults.NpcDCacheIndexBits,
  // 非对齐访存：拆分粒度与 non-cacheable/MMIO 策略。默认值仅供直接
  // 例化 NPCConfig 的测试使用；生产路径由 ElaborateConfig 从 typed JSON
  // 的 flat 投影显式传入。
  MisalignedSupport:            Boolean = KconfigDefaults.NpcMisalignedSupport != 0,
  MisalignedGranuleBytes:       Int = KconfigDefaults.NpcMisalignedGranuleBytes,
  MisalignedNCSplit:            Boolean = KconfigDefaults.NpcMisalignedNCSplit != 0,
  MisalignedMMIOFault:          Boolean = KconfigDefaults.NpcMisalignedMMIOFault != 0,
  // 自修改代码与 DMA 一致性模式。默认都保持既有行为/标准语义；
  // 只有显式选择的模式才会生成额外硬件或在 PMA 上改变可缓存性。
  ICacheCoherence:              ICacheCoherence = _root_.ysyx_26030103.config.ICacheCoherence.FenceI,
  DMACoherence:                 DMACoherence = _root_.ysyx_26030103.config.DMACoherence.SoftwareFlush,
  // LSU 写缓冲项数(必须是2的幂, 环形队列按位回绕)
  WBufDepth:                    Int = KconfigDefaults.NpcWBufDepth,
  // 单一地址窗口过滤；0/0 表示“不额外过滤”，可缓存性完全由
  // PMARegions 决定。当前没有 Kconfig 符号能安全表达多段 cacheable 区域，
  // 因此不暴露为构造参数，避免出现“看起来可配置、实际恒为 0”的字段。
  // DCache/LSU 的接口暂时保留，删除需要同步修改 src/Cache 与 src/MEM。
  PMARegions:                   Seq[PMARegion] = PhysicalMemoryMap.SoC(HasChipLink = false),
  // 分支预测
  BTBBits:                      Int = KconfigDefaults.NpcBTBBits,
  BTBWays:                      Int = KconfigDefaults.NpcBTBWays,
  JalBTBBits:                   Int = KconfigDefaults.NpcJalBTBBits,
  JalBTBWays:                   Int = KconfigDefaults.NpcJalBTBWays,
  RASBits:                      Int = KconfigDefaults.NpcRASBits,
  // 仿真观测逻辑也是硬件配置：顶层端口 ABI 始终保持不变，但关闭相应
  // 软件功能后，端口会绑常量，内部动态读 mux/事件快照寄存器可被裁剪。
  // 默认打开是为了保持直接实例化本配置的单元测试兼容；生产 elaborator
  // 会根据 Kconfig 对每一项显式赋值。
  // 仿真专用 ABI：custom-0 halt 与 trap_valid；关闭后 custom-0 halt 按非法指令处理。
  SimulationABI:                Boolean = true,
  SDBEnable:                    Boolean = true,
  DiffTestEnable:               Boolean = true,
  MemoryTraceEnable:            Boolean = true,
  InstructionTraceEnable:       Boolean = true,
  FloatTraceEnable:             Boolean = true,
  InstructionRingBufferEnable:  Boolean = true,
  DicArchCounterEnable:         Boolean = true,
  // 性能计数器细分：仅在DicArchCounterEnable打开时有意义。关闭的组在顶层
  // 输出常量，未被读取的叶模块信号会被综合展平/常量传播优化掉，
  // 仿真侧也不再逐拍采样，从而同时节省面积与编译产物。
  PerfDicArchCounterGroupFlags: Map[String, Boolean] = Map.empty,
  // 架构 PMU：Zicntr 基础计数器始终存在；Zihpm/Sscofpmf 由这里控制。
  RISCVArchPMU:                 Boolean = false,
  RiscvArchPMUZihpm:            Boolean = true,
  RiscvArchPMUSscofpmf:         Boolean = true,
  // 单计数器选择：键名如"ifu_fetch"/"mdu_req"（与 typed JSON 一致）。实际
  // 生效集合还要与主开关及所属组总开关相与（见EnabledPerfDicArchCounters）。
  PerfDicArchCounters:          Set[String] = PerfDicArchCounterCatalog.AllPerfDicArchCounters,
  // MMU/TLB 配置；RV32 为 Sv32，RV64 为标准 Sv39/Sv48 的 IFU/LSU 翻译路径。
  MMU:                          MMUProfile = MMUProfile(),
  // IDU 译码真值表的最小化算法；只影响 elaboration 生成的组合逻辑，
  // 不改变指令语义。
  IDUDecodeMinimizer: IDUDecodeMinimizer = _root_.ysyx_26030103.config.IDUDecodeMinimizer.QMC) {
  // 恒为 wildcard：可缓存性由 PMARegions 的唯一分类器决定。保留这两个
  // 派生字段是为了让 DCache/LSU 的既有参数接口保持稳定。
  final val CacheableBase:         Long    = 0L
  final val CacheableMask:         Long    = 0L
  Validation.RequireXLEN(XLEN, "NPCConfig", s"XLEN 只允许 32 或 64，收到 XLEN=$XLEN")
  // 是否存在 8 字节架构访存：RV64 的 LD/SD，或 RV32D 的 FLD/FSD。
  // LSU/DCache 的宽访存数据通路、写缓冲高字和 cache line 几何都由
  // 这个派生量统一决定，避免 RV32D 只接通一半数据。
  final val HasWideMemAccess:      Boolean = XLEN == 64 || UseD
  // C 扩展（RV32C/RV64C）已接通 IFU/IDU/CSR：允许 2 字节 PC 步进、
  // 16/32 位拼装和 mepc/sepc 只清 bit0。默认仍由 Kconfig 保持关闭。
  // F/D 的结构一致性。先检查依赖关系和 backend/FLEN 组合，再检查
  // 后端是否已经接入；所有失败都给出可执行的修复提示。
  require(!UseD || UseF, "RISCV_D=y 依赖 RISCV_F=y：D 扩展不能脱离 F 单独启用")
  require(FPULen == 32 || FPULen == 64, s"FPU_FLEN 只允许 32 或 64，收到 FPULen=$FPULen")
  // RV64F 的浮点寄存器与数据通路固定为 64 位；FLEN=32 只适用于 RV32F。
  // 该约束仅在启用 F 时生效，RV64 软浮点配置（UseF=false）的 FPULen
  // 不参与 RTL 生成，不能被误拒绝。
  require(!UseF || XLEN == 32 || FPULen == 64, s"RV64 下 FPU_FLEN 必须为 64，收到 FPULen=$FPULen（XLEN=$XLEN）")
  require(!UseD || FPULen == 64, s"启用 RISCV_D 要求 FPU_FLEN=64，收到 FPULen=$FPULen")
  require(!UseF || FPUImpl != _root_.ysyx_26030103.config.FPUImpl.None, "RISCV_F=y 但 FPU_IMPL=none：必须选择 hardfloat/fudian 等 FPU 后端")
  // Berkeley HardFloat 的算术模块只有 recoded 内部格式。Recode=n 无法
  // 在不把 vendor 内部表示暴露给上层的前提下实现，必须在配置期拒绝。
  require(
    FPUImpl != _root_.ysyx_26030103.config.FPUImpl.HardFloat ||
      FPUProfile.HardFloat.Recode,
    "Berkeley HardFloat 只支持 recoded 内部格式；" +
      "FPU_HARDFLOAT_RECODE=n 不受支持"
  )
  require(
    UseF || FPUImpl == _root_.ysyx_26030103.config.FPUImpl.None,
    s"RISCV_F=n 时 FPU_IMPL 必须为 none，收到 ${FPUImpl.Name}；" +
      "请同时启用 RISCV_F 或清除后端选择"
  )
  require(
    FPUImpl != _root_.ysyx_26030103.config.FPUImpl.External,
    "FPU_IMPL=external 只是预留接口，当前没有外部 FPU 实现；" +
      "请选择 hardfloat/fudian，或关闭 RISCV_F"
  )
  require(FPUProfile.Pipeline >= 0 && FPUProfile.Pipeline <= 8, s"FPU_PIPELINE 必须在 0 到 8 之间，收到 ${FPUProfile.Pipeline}")
  // FDIV/FSQRT、完整舍入模式和 fflags 是 RISC-V F/D 的必备语义，
  // 不能通过 Kconfig 裁掉后仍宣称支持 F/D。
  require(!UseF || FPUProfile.DivSqrt, "启用 RISCV_F/D 要求 FPU_DIVSQRT=y：FDIV/FSQRT 是 F/D 必备指令")
  require(!UseF || FPUProfile.Rounding, "启用 RISCV_F/D 要求 FPU_ROUNDING=y：RISC-V 要求完整舍入模式")
  require(!UseF || FPUProfile.Flags, "启用 RISCV_F/D 要求 FPU_FLAGS=y：fflags 是 F/D 必备状态")
  // 后端的“结构配置”合法并不代表已有 RTL。当前骨架阶段所有
  // HardFloat/Fudian 都未接入，必须在这里拒绝，防止顶层根本没有
  // FPU 实例却宣称 F/D 可用。
  require(
    !UseF || FPUImpl.Implemented,
    s"RISCV_F=y 但 FPU_IMPL=${FPUImpl.Name} 尚未接入 RTL；" +
      "当前骨架不会生成假浮点核。请等待后端实现接入，或使用软浮点构建"
  )
  // 当前选中的后端是否真的能生成 RTL；日志用它区分配置值与可用性。
  final val FPUBackendImplemented: Boolean = FPUImpl.Implemented
  // 物理地址宽度不能超过架构 XLEN；RV32 使用 32，RV64 必须使用 64，
  // 保证 PC/分支目标/LSU/IFU/AXI 全链路都不会再次退化为 32 位。
  require(AddressWidth == 32 || AddressWidth == 64, s"AddressWidth 只允许 32 或 64，收到 AddressWidth=$AddressWidth")
  require(XLEN == 32 || AddressWidth == XLEN, s"XLEN=64 的架构地址路径必须使用 64 位 AddressWidth，收到 $AddressWidth")
  // ysyxSoC 接口位宽独立于 CPU XLEN。FOLLOW_CPU=y 时 SOC_XLEN 只是
  // 保留值，不参与生效值计算；FOLLOW_CPU=n 时才要求它是 32 或 64。
  require(
    SOCXLENFollowCPU || SocXLEN == 32 || SocXLEN == 64,
    "SOC_XLEN 只允许 32 或 64（SOC_XLEN_FOLLOW_CPU=n 时生效），" +
      s"收到 SOC_XLEN=$SocXLEN"
  )
  require(
    APBXLENFollowSOC || ApbXLEN == 32 || ApbXLEN == 64,
    "APB_XLEN 只允许 32 或 64（APB_XLEN_FOLLOW_SOC=n 时生效），" +
      s"收到 APB_XLEN=$ApbXLEN"
  )
  require(
    InternalBusWidthFollowCPU ||
      InternalBusWidth == 32 || InternalBusWidth == 64,
    "INTERNAL_BUS_WIDTH 只允许 32 或 64" +
      "（INTERNAL_BUS_WIDTH_FOLLOW_CPU=n 时生效），" +
      s"收到 INTERNAL_BUS_WIDTH=$InternalBusWidth"
  )

  /** ysyxSoC CPU 侧接口实际生效的 XLEN/地址/数据宽度。
    *
    * direct-NPC的riscv32e_npc_SimTop与riscv32e_npc_AXIRAM都使用该 宽度直接同宽连接；完整SoC（SIM_TOP=SOC）也直接使用同一 EffectiveSocXLEN
    */
  final val EffectiveSocXLEN:          Int     = if (SOCXLENFollowCPU) XLEN else SocXLEN
  final val EffectiveApbXLEN:          Int     =
    if (APBXLENFollowSOC) EffectiveSocXLEN else ApbXLEN
  final val EffectiveInternalBusWidth: Int     =
    if (InternalBusWidthFollowCPU) XLEN else InternalBusWidth
  require(EffectiveApbXLEN == 32 || EffectiveApbXLEN == 64, s"APB 总线宽度只允许 32 或 64，收到 $EffectiveApbXLEN")
  require(
    EffectiveInternalBusWidth == 32 || EffectiveInternalBusWidth == 64,
    s"内部总线宽度只允许 32 或 64，收到 $EffectiveInternalBusWidth"
  )
  // 非对齐拆分粒度：2 的幂，且不超过总线字节数与 cache line。
  require(!MisalignedSupport || MisalignedGranuleBytes > 0, s"MISALIGNED_GRANULE_BYTES 必须为正，收到 $MisalignedGranuleBytes")
  require(
    !MisalignedSupport || Validation.IsPowerOfTwo(MisalignedGranuleBytes),
    s"MISALIGNED_GRANULE_BYTES 必须是 2 的幂，收到 $MisalignedGranuleBytes"
  )
  require(
    !MisalignedSupport || MisalignedGranuleBytes >= 4,
    s"MISALIGNED_GRANULE_BYTES 必须不小于 4，收到 $MisalignedGranuleBytes"
  )
  require(
    !MisalignedSupport ||
      MisalignedGranuleBytes <= (1 << DCacheBlockSizeLog2),
    s"拆分粒度(${MisalignedGranuleBytes}B)不能超过 cache line" +
      s"(${1 << DCacheBlockSizeLog2}B)"
  )
  // 仅用于配置日志：外部 SoC 不是 32 位时提示启用了边界桥。
  final val SocXLENNeedsAXIBridge:     Boolean = EffectiveSocXLEN != 32
  // RV64 MMU 默认接入标准 Sv39/Sv48；显式 CUSTOM 页几何由 MMUProfile
  // 自身完成参数/非标准 satp MODE 校验。这里只检查 profile 与顶层
  // XLEN/AddressWidth 一致，避免 RV64 核例化出 RV32 satp 语义，或
  // RV32 核误用 64 位页表。
  require(!MMU.enabled || MMU.xlen == XLEN, s"MMU profile XLEN(${MMU.xlen}) 与 NPC XLEN($XLEN) 不一致")
  require(XLEN == 32 || !MMU.enabled || AddressWidth == 64, "XLEN=64 HAS_MMU=y 要求 AddressWidth=64")
  // 8 字节访存（RV64 LD/SD 或 RV32D FLD/FSD）要求 DCache 一行
  // 至少容纳两个相邻 32 位 word；LSU/DCache 以 DataWidth=64 处理宽访问。
  require(
    !HasWideMemAccess || !DCacheEnable || DCacheBlockSizeLog2 >= 3,
    "启用 8 字节访存（RV64 LD/SD 或 RV32D FLD/FSD）且启用 DCache 时，" +
      "cache line 必须至少容纳两个 32 位 word"
  )
  // VIPT 的页内约束按当前 MMU 页大小检查；RV32 自定义几何和 RV64
  // Sv39/Sv48 的 pageBits 都从这里取。
  // VIPT 依赖 MMU 翻译通路产生 PA/VA 标签。没有 MMU 时顶层仍会按
  // vipt 配置生成 LSU 并行端口，但永远没有翻译结果，必须显式拒绝。
  require(
    MMU.enabled || MMU.cacheMode != "vipt",
    "MMU_CACHE_MODE=vipt 需要 HAS_MMU=y：没有 MMU 时 IFU/LSU 不会产生" +
      "物理地址，Cache 会永远等不到翻译结果；请设置 HAS_MMU=y 或改用 " +
      "MMU_CACHE_MODE=pipt"
  )
  val viptCacheEnabled        = MMU.enabled && MMU.cacheMode == "vipt"
  private case class CacheGeo(
    name:      String,
    blockLog2: Int,
    indexBits: Int,
    enable: Boolean) {
    final val AliasGeometry:     Boolean = indexBits + blockLog2 > MMU.pageBits
    final val LineExceedsPage:   Boolean = enable && blockLog2 > MMU.pageBits
    // 只有几何真的会alias时才生成扫描/失效硬件；页内安全几何即使打开该选项也不需要额外逻辑（同物理行必然同index）
    final val VIPTAliasHardware: Boolean =
      viptCacheEnabled && enable && MMU.cacheVIPTAliasSafe && AliasGeometry
  }
  private val iCacheGeo       =
    CacheGeo("ICache", ICacheBlockSizeLog2, ICacheIndexBits, ICacheEnable)
  private val dCacheGeo       =
    CacheGeo("DCache", DCacheBlockSizeLog2, DCacheIndexBits, DCacheEnable)
  private val CacheGeometries = Seq(iCacheGeo, dCacheGeo)
  // VIPT 用虚拟地址选 index，line 必须落在同一虚拟页内：跨页行的不同字节来自
  // 两个可能不连续的物理页，无法用单个物理行 refill，因此即使打开 alias 安全
  // 模式也必须拒绝，并提示改用 PIPT。PIPT 的 index/refill 全来自物理地址，
  // 允许 line > page；物理地址不会被截断到页内偏移。
  // index 含 VPN 位时，不同 VA 可把同一物理行映射到不同 set。默认仍按
  // 原策略拒绝；显式打开 MMU_CACHE_VIPT_ALIAS_SAFE 后由 Cache 在 refill
  // 安装和 store 完成时扫描 tag 阵列，失效同物理行的其他 set 副本。
  CacheGeometries.foreach { geo =>
    require(
      !viptCacheEnabled || !geo.enable || geo.blockLog2 <= MMU.pageBits,
      s"VIPT ${geo.name} 非法：cache line(${1 << geo.blockLog2}B) 大于页大小" +
        s"(${1 << MMU.pageBits}B)，会跨越虚拟页；VIPT 无法用单个物理行回填。" +
        s"请改用 MMU_CACHE_MODE=pipt（PIPT 允许 line > page），或增大 " +
        s"MMU_PAGE_SIZE_BYTES / 减小 ${geo.name}BlockSizeLog2" +
        s"（${geo.name}BlockSizeLog2(${geo.blockLog2}), MMU_PAGE_SIZE_BYTES(${1 << MMU.pageBits})）"
    )
    require(
      !viptCacheEnabled || !geo.enable || !geo.AliasGeometry ||
        MMU.cacheVIPTAliasSafe,
      s"VIPT ${geo.name} 非法：${geo.name}IndexBits(${geo.indexBits})+" +
        s"${geo.name}BlockSizeLog2(${geo.blockLog2}) 超过页内偏移位数" +
        s"(${MMU.pageBits})，同一物理行可能出现在不同 set。请显式设置 " +
        "MMU_CACHE_VIPT_ALIAS_SAFE=y 启用物理行 alias 失效，或增大 " +
        "MMU_PAGE_SIZE_BYTES / 减小 Cache 索引/块大小，或改用 MMU_CACHE_MODE=pipt"
    )
    require(geo.blockLog2 >= 2, s"${geo.name} block必须至少容纳1个32位字")
    require(geo.indexBits >= 1, s"${geo.name}必须至少包含2个set")
    require(
      geo.indexBits + geo.blockLog2 < AddressWidth,
      s"${geo.name}索引位+块内偏移必须小于地址宽度"
    )
  }
  final val ICacheVIPTAliasHardware:                                Boolean = iCacheGeo.VIPTAliasHardware
  final val DCacheVIPTAliasHardware:                                Boolean = dCacheGeo.VIPTAliasHardware
  // alias 扫描/目录参数只对真正生成 alias 维护硬件的 Cache 生效。
  // parallel_n 的配置宽度在每个 Cache 内按实际 set 数截断：Kconfig 的
  // 静态 range 无法知道 ICache/DCache 各自的 set 数，因此这里给出实际
  // 传入 RTL 的有效值并记录到 elaboration 日志。
  private def aliasScanWidthFor(
    mode:       String,
    configured: Int,
    sets:       Int
  ): Int = {
    if (!MMUProfile.AliasScanModes.contains(mode)) {
      throw new IllegalArgumentException(s"未知 MMU_CACHE_VIPT_ALIAS_SCAN_MODE: $mode")
    }
    mode match {
      case "all_sets"             => sets
      case "serial" | "directory" => 1
      case _                      =>
        if (configured <= 0) math.min(KconfigDefaults.MMUCacheVIPTAliasScanWidth, sets)
        else math.min(configured, sets)
    }
  }
  private def aliasDirectoryEntriesFor(configured: Int, sets: Int): Int     = {
    val entries = if (configured <= 0) sets else math.min(configured, sets)
    Validation.RequirePowerOfTwo(entries, s"VIPT alias 目录项数($entries) 必须是 2 的幂")
  }
  final val ICacheVIPTAliasScanMode:                                String  = MMU.cacheVIPTAliasScanMode
  final val DCacheVIPTAliasScanMode:                                String  = MMU.cacheVIPTAliasScanMode
  final val ICacheVIPTAliasScanWidth:                               Int     = aliasScanWidthFor(
    ICacheVIPTAliasScanMode,
    MMU.cacheVIPTAliasScanWidth,
    1 << ICacheIndexBits
  )
  final val DCacheVIPTAliasScanWidth:                               Int     = aliasScanWidthFor(
    DCacheVIPTAliasScanMode,
    MMU.cacheVIPTAliasScanWidth,
    1 << DCacheIndexBits
  )
  final val ICacheVIPTAliasDirectoryEntries:                        Int     =
    aliasDirectoryEntriesFor(
      MMU.cacheVIPTAliasDirectoryEntries,
      1 << ICacheIndexBits
    )
  final val DCacheVIPTAliasDirectoryEntries:                        Int     =
    aliasDirectoryEntriesFor(
      MMU.cacheVIPTAliasDirectoryEntries,
      1 << DCacheIndexBits
    )
  final val DCacheVIPTAliasEventQueueDepth:                         Int     =
    MMU.cacheVIPTAliasEventQueueDepth
  final val ICacheLineExceedsPage:                                  Boolean = iCacheGeo.LineExceedsPage
  final val DCacheLineExceedsPage:                                  Boolean = dCacheGeo.LineExceedsPage
  // PIPT 下 line > page 是受支持配置：索引与 refill 都使用物理地址。
  final val PiptCacheLineExceedsPage:                               Boolean =
    MMU.enabled && MMU.cacheMode == "pipt" &&
      (ICacheLineExceedsPage || DCacheLineExceedsPage)
  // 只有外部 SoC AXI 实际使用 32 位地址时才要求 PMA 完全位于低 4GiB。SoC64
  // 的更高地址会完整送到 64 位 AXI 边界，由下游（或 Xbar 未命中 DECERR）决定
  // 行为，绝不在 NPC 顶层截断；SoC32 时任何高位地址都必须在 Xbar 内变成
  // DECERR，桥在边界再做一次整笔 burst 越界检查作为兜底。
  require(
    EffectiveSocXLEN != 32 || AddressWidth <= 32 ||
      PMARegions.forall(r => BigInt(r.EndExclusive) <= (BigInt(1) << 32)),
    "EffectiveSocXLEN=32 时顶层 PMA 必须位于低 4GiB：" +
      "外部 SoC AXI 只有 32 位地址；更高地址应在 Xbar 内局部 DECERR"
  )
  require(BlockSizeLog2 >= 2, "Cache block必须至少容纳1个32位字")
  require(IndexBits >= 1, "Cache必须至少包含2个set")
  require(
    IndexBits + BlockSizeLog2 < AddressWidth,
    "Cache地址几何必须留出至少1位tag"
  )
  // C 扩展打开时 IALIGN=16，BTB 索引/标签必须保留 PC bit1，因此只去掉
  // 1 个对齐位；关闭时仍按 4 字节对齐去掉 2 位。
  private val BTBPCShift    = if (UseC) 1 else 2
  require(BTBBits >= 0, "BTBBits不能为负数；0表示单组BTB")
  require(
    BTBBits < AddressWidth - BTBPCShift,
    "BTB地址几何必须在去除PC对齐位后留出至少1位tag"
  )
  require(BTBWays >= 1, "BTB必须至少包含1路")
  require(JalBTBBits >= 0, "JalBTBBits不能为负数；0表示单组JAL BTB")
  require(
    JalBTBBits < AddressWidth - BTBPCShift,
    "JAL BTB地址几何必须在去除PC对齐位后留出至少1位tag"
  )
  require(JalBTBWays >= 1, "JAL BTB必须至少包含1路")
  require(
    RASBits >= 0 && RASBits < 31,
    "RASBits必须在0到30之间；0表示单项RAS"
  )
  // IALIGN=16 时复位地址只要求 2 字节对齐；关闭 C 时仍要求 4 字节。
  require(
    (ResetAddress & (if (UseC) 0x1L else 0x3L)) == 0L,
    if (UseC) "启用RISCV_C时ResetAddr只需按2字节对齐"
    else "未启用RISCV_C时ResetAddr必须按4字节对齐"
  )
  require(PMARegions.nonEmpty, "物理地址图不能为空")
  require(
    PMARegions.exists(r => r.Contains(BigInt(ResetAddress)) && r.Executable),
    "ResetAddr必须位于可执行PMA区域"
  )
  require(
    AXIArbCpuResponseQueueDepth >= 2 && AXIArbCpuResponseQueueDepth <= 16,
    s"AXI_ARB_CPU_RESP_QUEUE_DEPTH=$AXIArbCpuResponseQueueDepth 必须在 2..16"
  )
  require(
    AXIArbDMAResponseQueueDepth >= 16 && AXIArbDMAResponseQueueDepth <= 256,
    s"AXI_ARB_DMA_RESP_QUEUE_DEPTH=$AXIArbDMAResponseQueueDepth 必须在 16..256"
  )
  require(
    AXIXbarResponseQueueDepth >= 2 && AXIXbarResponseQueueDepth <= 16,
    s"AXI_XBAR_RESP_QUEUE_DEPTH=$AXIXbarResponseQueueDepth 必须在 2..16"
  )
  // 入站 DMA 只代理 ChipLink 内存窗口（与 AXI5Arbiter 的检查一致）。
  // UNCACHED 模式在 Cache 使用的 PMA 视图里把该窗口切成不可缓存段；
  // 原始 PMARegions 仍供 Xbar/PMA 权限检查使用，读写/执行权限不变。
  private val DMAWindowBase = ChipLinkMemoryBase
  private val DMAWindowEnd  = DMAWindowBase + ChipLinkMemorySize
  // Cache 实际使用的 PMA 视图；只有显式 UNCACHED 模式才与 PMARegions 不同。
  final val CachePMARegions:   Seq[PMARegion] =
    if (DMACoherence != _root_.ysyx_26030103.config.DMACoherence.Uncached) PMARegions
    else
      PMARegions.flatMap { region =>
        val start = math.max(region.Base, DMAWindowBase)
        val end   = math.min(region.EndExclusive, DMAWindowEnd)
        if (start >= end) Seq(region)
        else {
          val before   =
            if (region.Base < start)
              Seq(region.copy(Size = start - region.Base))
            else Seq.empty
          val uncached = region.copy(
            Base = start,
            Size = end - start,
            Cacheable = false
          )
          val after    =
            if (region.EndExclusive > end)
              Seq(region.copy(Base = end, Size = region.EndExclusive - end))
            else Seq.empty
          before ++ Seq(uncached) ++ after
        }
      }
  final val DMAWindowUncached: Boolean                      =
    DMACoherence == _root_.ysyx_26030103.config.DMACoherence.Uncached
  // 当前 PMA 是否真正暴露了 AXI5Arbiter 可代理的完整 DMA 窗口。
  final val DMAWindowPresent:  Boolean                      =
    PMARegions.exists { region =>
      region.Readable && region.Writable &&
      region.Covers(DMAWindowBase, ChipLinkMemorySize)
    }

  /** DMA 地址级 snoop 需要 ICache/DCache 生成行失效硬件；没有 DMA 窗口 时仲裁器根本不会收到入站写，直接不生成额外比较/握手逻辑。
    */
  final val DMAHardwareSnoop: Boolean =
    DMACoherence == _root_.ysyx_26030103.config.DMACoherence.HardwareSnoop &&
      DMAWindowPresent
  Validation.RequirePowerOfTwo(
    WBufDepth,
    "WBufDepth必须是2的幂(1/2/4/8/16)"
  )
  require(MDUImpl != _root_.ysyx_26030103.config.MDUImpl.External, "MDU_IMPL=external 只是预留接口，当前没有外部 MDU 实现")
  require(!UseM || MDUImpl.Implemented, s"RISCV_M=y 但 MDU_IMPL=${MDUImpl.Name} 尚未接入 RTL")
  require(MDUImpl.SupportsXLen(XLEN), s"MDU_IMPL=${MDUImpl.Name} 不支持 XLEN=$XLEN；该后端只允许 RV32")
  require(ALUImpl != _root_.ysyx_26030103.config.ALUImpl.External, "ALU_IMPL=external 只是预留接口，当前没有外部 ALU 实现")
  require(ALUImpl.Implemented, s"ALU_IMPL=${ALUImpl.Name} 尚未接入 RTL")
  require(ALUImpl.SupportsXLen(XLEN), s"ALU_IMPL=${ALUImpl.Name} 不支持 XLEN=$XLEN")
  require(
    ALUProfile.Adder != ALUAdderImpl.CarrySelect ||
      (ALUProfile.AdderParams.CarrySelectGroup >= 2 &&
        Validation.IsPowerOfTwo(ALUProfile.AdderParams.CarrySelectGroup) &&
        XLEN % ALUProfile.AdderParams.CarrySelectGroup == 0),
    "ALU_CARRY_SELECT_GROUP 必须是能整除 XLEN 的 2 的幂" +
      s"（收到 ${ALUProfile.AdderParams.CarrySelectGroup}，XLEN=$XLEN）"
  )
  private val mulParams        = MDUProfile.MUL
  private val divBackendParams = Seq(
    MDUProfile.DIV.Restoring,
    MDUProfile.DIV.NonRestoring,
    MDUProfile.DIV.SRT
  )
  require(
    MULBoothConfig.IsValidRadix(mulParams.Radix),
    "MULRadix必须是大于等于2的2的幂"
  )
  require(
    mulParams.Width >= 32 && Validation.IsPowerOfTwo(mulParams.Width),
    "MULWidth必须是不小于32的2的幂(32/64/128/... )"
  )
  // 乘法器内部操作数宽度至少覆盖架构 XLEN。RV32 时与 MULWidth 完全一致；
  // RV64 默认 MULWidth=32 会自动提升到 64，保证 MUL/MULH* 的 2*XLEN 乘积。
  final val MULEffectiveWidth: Int = math.max(XLEN, mulParams.Width)
  require(mulParams.ShiftAdd.IterBits >= 1 && mulParams.ShiftAdd.IterBits <= 8, "MULIterBits必须在1到8之间")
  require(mulParams.ShiftAdd.Split >= 1 && mulParams.ShiftAdd.Split <= 4, "MULSplit必须在1到4之间")
  require(mulParams.Compression.Pipeline >= 0 && mulParams.Compression.Pipeline <= 4, "MULPipeline必须在0到4之间")
  divBackendParams.foreach { params =>
    require(
      MULBoothConfig.IsValidRadix(params.Radix) && params.Radix <= 16,
      "DIVRadix必须是2/4/8/16之一，避免恢复余数除法器发生不可综合的静态展开"
    )
    require(params.IterBits >= 1 && params.IterBits <= 4, "DIVIterBits必须在1到4之间")
  }
  val RocketParams = MDUProfile.Rocket
  require(RocketParams.MULUnroll >= 1 && RocketParams.MULUnroll <= 8, "ROCKET_MUL_UNROLL必须在1到8之间")
  require(RocketParams.DIVUnroll >= 1 && RocketParams.DIVUnroll <= 8, "ROCKET_DIV_UNROLL必须在1到8之间")
  require(
    RocketParams.DIVEarlyOutGranularity >= 1 &&
      RocketParams.DIVEarlyOutGranularity <= 8,
    "ROCKET_DIV_EARLY_OUT_GRANULARITY必须在1到8之间"
  )
  // 压缩树核心包含 MULPipeline+1 个弹性结果槽。迭代移位加法核心始终只允许
  // 一笔在途请求，不受这个对它并不适用的设置影响。MDU 还会增加一个独立的
  // DIV 槽位。
  final val MULMaxInflight:        Int     = MULImpl match {
    case _root_.ysyx_26030103.config.MULImpl.ShiftAdd => 1
    case _                              => mulParams.Compression.Pipeline + 1
  }
  final val MDUMaxInflight:        Int     = MULMaxInflight + 1
  final val EnableDynamicGPRDebug: Boolean = SDBEnable || DiffTestEnable
  final val EnableDynamicFPRDebug: Boolean = DiffTestEnable
  final val EnableRetireTrace:     Boolean =
    SDBEnable || DiffTestEnable || MemoryTraceEnable || InstructionTraceEnable ||
      FloatTraceEnable || InstructionRingBufferEnable || DicArchCounterEnable
  // 性能统计也从注册后的 trap 事件计数，不能只保留 retire 事件。
  final val EnableTrapTrace:       Boolean =
    SDBEnable || DiffTestEnable || DicArchCounterEnable
  final val EnableCSRTrace:        Boolean = DiffTestEnable
  final val EnableMemoryTrace:     Boolean =
    SDBEnable || DiffTestEnable || MemoryTraceEnable

  // 性能计数器分组总开关。
  private val perfDicArchCounterGroupFlags:        Map[String, Boolean] =
    PerfDicArchCounterCatalog.PerfDicArchCounterGroups.map { case (group, _) =>
      group -> PerfDicArchCounterGroupFlags.getOrElse(group, true)
    }.toMap
  // 单计数器实际生效集合 = 主开关 ∩ 组总开关 ∩ 单计数器开关。
  final val EnabledPerfDicArchCounters:            Set[String]          = {
    if (!DicArchCounterEnable) { Set.empty }
    else {
      PerfDicArchCounterCatalog.PerfDicArchCounterGroups.flatMap { case (group, counters) =>
        if (perfDicArchCounterGroupFlags(group)) {
          counters.filter(PerfDicArchCounters.contains(_))
        } else { Seq.empty }
      }.toSet
    }
  }
  final def EnablePerfDicArchCounter(key: String): Boolean              =
    EnabledPerfDicArchCounters.contains(key)
  // 事件分类码与执行活跃电平是多个单计数器的公共信号：消费方任一开启
  // 就生成，否则绑常量以便综合裁剪。
  final val EnablePerfEventKind:                   Boolean              = Seq(
    "alu_op",
    "mem_op",
    "csr_op",
    "branch_op",
    "jal_op",
    "jalr_op"
  ).exists(EnablePerfDicArchCounter)
  final val EnablePerfExecutionActive:             Boolean              =
    EnablePerfDicArchCounter("execution_active") ||
      Seq("alu_op", "mem_op", "csr_op", "branch_op").exists(EnablePerfDicArchCounter)
  final val EnableAnyObservability:                Boolean              = EnableRetireTrace
  def ISAString:                                   String               = {
    val mExt = if (UseM) { "M" }
    else { "" }
    val aExt = if (UseA) { "A" }
    else { "" }
    val cExt = if (UseC) { "C" }
    else { "" }
    val fExt = if (UseF) { "F" }
    else { "" }
    val dExt = if (UseD) { "D" }
    else { "" }
    "RV" + XLEN.toString + "I" + mExt + aExt + cExt + fExt + dExt
  }
  private def PerfDicArchCounterList:              String               = {
    if (!DicArchCounterEnable) { "off" }
    else {
      val enabledGroups =
        PerfDicArchCounterCatalog.PerfDicArchCounterGroups.collect {
          case (group, _) if perfDicArchCounterGroupFlags(group) => group
        }
      val groupText     =
        if (enabledGroups.isEmpty) { "none" }
        else { enabledGroups.mkString("+") }
      s"$groupText(${EnabledPerfDicArchCounters.size}/${PerfDicArchCounterCatalog.AllPerfDicArchCounters.size})"
    }
  }
  def PiptLineReport:                              Option[String]       =
    if (!PiptCacheLineExceedsPage) { None }
    else {
      Some(
        "PIPT cache line 大于 MMU 页大小：" +
          "索引与 refill 使用完整物理地址，不按页内偏移截断；" +
          "VIPT 下该几何会在 elaboration 期被拒绝。"
      )
    }
  def VIPTAliasReport:                             Option[String]       = {
    if (!ICacheVIPTAliasHardware && !DCacheVIPTAliasHardware) { None }
    else {
      val mode   = MMU.cacheVIPTAliasScanMode
      val detail = mode match {
        case "parallel_n" =>
          s"ICache=$ICacheVIPTAliasScanWidth/" +
            s"DCache=$DCacheVIPTAliasScanWidth set/拍；"
        case "directory"  =>
          s"目录项 ICache=$ICacheVIPTAliasDirectoryEntries/" +
            s"DCache=$DCacheVIPTAliasDirectoryEntries；"
        case "serial"     => "serial 模式在扫描期间反压新请求；"
        case _            => ""
      }
      Some(
        s"VIPT alias 维护已生成：scan_mode=$mode；$detail" +
          "refill/store/snoop 在旧副本清理完成前不交付新请求。"
      )
    }
  }
  def ICacheCoherenceReport:                       String               =
    s"ICache 一致性: ${ICacheCoherence.Name}" +
      (if (ICacheCoherence == _root_.ysyx_26030103.config.ICacheCoherence.HardwareSnoop) {
         if (ICacheEnable) "（store B 完成时失效对应行；仍需 fence.i）"
         else "（未生效：ICACHE=n）"
       } else "（标准语义：store 后需执行 fence.i）")
  def DMACoherenceReport:                          String               =
    s"DMA 一致性: ${DMACoherence.Name}" +
      (if (DMACoherence == _root_.ysyx_26030103.config.DMACoherence.Uncached) {
         if (DMAWindowPresent)
           "（ChipLink DMA 窗口在 CPU 侧不可缓存，绕过 DCache/ICache）"
         else "（未生效：当前 PMA 没有可代理的 DMA 窗口，CHIPLINK=n？）"
       } else if (DMACoherence == _root_.ysyx_26030103.config.DMACoherence.HardwareSnoop) {
         if (!DMAWindowPresent)
           "（未生效：当前 PMA 没有可代理的 DMA 窗口，CHIPLINK=n？）"
         else if (!ICacheEnable && !DCacheEnable)
           "（未生效：ICACHE=n 且 DCACHE=n，没有可失效的缓存）"
         else
           "（DMA 写 B 到达后按物理字节范围失效对应行，B 等待失效完成；" +
             "DMA 读不产生动作，已取入流水线的旧指令仍需 fence.i）"
       } else "（保持 DMA 写 B 完成时失效 DCache；软件负责 DMA 完成顺序）")
  def Describe:                                    String               = {
    val isa                 = ISAString
    val mOff                = Validation.OnOff(UseM)
    val aOff                = Validation.OnOff(UseA)
    val cOff                = Validation.OnOff(UseC)
    val fOff                = Validation.OnOff(UseF)
    val dOff                = Validation.OnOff(UseD)
    val iCacheDesc          =
      if (ICacheEnable) {
        s"${1 << ICacheBlockSizeLog2}B/${1 << ICacheIndexBits}sets"
      } else { "off" }
    val dCacheDesc          =
      if (DCacheEnable) {
        s"${1 << DCacheBlockSizeLog2}B/${1 << DCacheIndexBits}sets"
      } else { "off" }
    // VIPT alias 模式必须显式出现在 elaboration 日志中，避免出现
    // “配置看起来是 VIPT、实际却静默退化”的情况。
    val viptAliasDesc       =
      if (!viptCacheEnabled) { "" }
      else {
        val active     =
          if (ICacheVIPTAliasHardware || DCacheVIPTAliasHardware) { "(hw)" }
          else { "" }
        val scanDetail =
          if (MMU.cacheVIPTAliasScanMode == "parallel_n") {
            s"(${ICacheVIPTAliasScanWidth}/${DCacheVIPTAliasScanWidth})"
          } else { "" }
        val dirDetail  =
          if (MMU.cacheVIPTAliasScanMode == "directory") {
            s"(entries=${ICacheVIPTAliasDirectoryEntries}/" +
              s"${DCacheVIPTAliasDirectoryEntries})"
          } else { "" }
        s",vipt_alias_safe=${Validation.OnOff(MMU.cacheVIPTAliasSafe)}$active" +
          s",vipt_alias_scan=${MMU.cacheVIPTAliasScanMode}$scanDetail$dirDetail"
      }
    // PIPT 是唯一允许 line > page 的模式；把它显式打印出来，避免出现
    // “配置成大头行却按页内截断索引”的误解。
    val largeLineDesc       =
      if (!PiptCacheLineExceedsPage) { "" }
      else {
        val which =
          Seq(
            if (ICacheLineExceedsPage) Some("ICache") else None,
            if (DCacheLineExceedsPage) Some("DCache") else None
          ).flatten.mkString("+")
        s",pipt_line_gt_page=$which(${1 << MMU.pageBits}B-page)"
      }
    // 一致性模式必须显式出现在 elaboration 日志里。ICache snoop 关闭
    // ICache 时不生成硬件；DMA uncached 在没有 DMA 窗口的配置里也不会
    // 改变任何 Cache 行为，因此把“配置值”和“实际生效”分开标注。
    val iCacheCoherenceDesc =
      if (ICacheCoherence == _root_.ysyx_26030103.config.ICacheCoherence.HardwareSnoop) {
        if (ICacheEnable) "hardware_snoop(hw)"
        else "hardware_snoop(inactive:ICache=off)"
      } else ICacheCoherence.Name
    val DMACoherenceDesc    =
      if (DMACoherence == _root_.ysyx_26030103.config.DMACoherence.Uncached) {
        if (DMAWindowPresent) "uncached(dma_window)"
        else "uncached(inactive:no-DMA-window)"
      } else if (DMACoherence == _root_.ysyx_26030103.config.DMACoherence.HardwareSnoop) {
        val which =
          Seq(
            if (ICacheEnable) Some("ICache") else None,
            if (DCacheEnable) Some("DCache") else None
          ).flatten.mkString("+")
        if (!DMAWindowPresent) "hardware_snoop(inactive:no-DMA-window)"
        else if (which.isEmpty) "hardware_snoop(inactive:no-cache)"
        else s"hardware_snoop(line-invalidate:$which)"
      } else "software_flush(legacy-b-invalidate)"
    s"ISA=$isa, M=$mOff, A=$aOff, C=$cOff, F=$fOff, D=$dOff, " +
      s"fpu=${FPUImpl.Name}/flen=$FPULen, " +
      s"fpu_params=${FPUProfile.Describe(FPUImpl)}, " +
      s"alu=${ALUImpl.Name}, " +
      s"alu_params=${ALUProfile.Describe(ALUImpl)}, " +
      s"idu_decode=${IDUDecodeMinimizer.Name}, " +
      s"addr_w=$AddressWidth, " +
      s"internal_bus_w=$EffectiveInternalBusWidth" +
      s"${if (InternalBusWidthFollowCPU) "(follow)" else ""}, " +
      s"soc_xlen=$EffectiveSocXLEN${if (SOCXLENFollowCPU) "(follow)" else ""}, " +
      s"apb_xlen=$EffectiveApbXLEN${if (APBXLENFollowSOC) "(follow)" else ""}, " +
      s"MDU=${MDUImpl.Name}, " +
      s"mul=${MULImpl.Name}/${mulParams.Encoding.Name}, " +
      s"mul_width=${mulParams.Width}, " +
      s"mul_gpc=${mulParams.Compression.Compressor.Describe}, " +
      s"mul_radix=${mulParams.Radix}, " +
      s"div=${DIVImpl.Name}, " +
      s"div_radix=${MDUProfile.DIV.For(DIVImpl).Radix}, " +
      s"div_iter=${MDUProfile.DIV.For(DIVImpl).IterBits}, " +
      s"iter=${mulParams.ShiftAdd.IterBits}, " +
      s"pipeline=${mulParams.Compression.Pipeline}, " +
      s"split=${mulParams.ShiftAdd.Split}, " +
      s"mul_early_out=${Validation.OnOff(mulParams.ShiftAdd.EarlyOut)}, " +
      s"div_early_out=${Validation.OnOff(MDUProfile.DIV.For(DIVImpl).EarlyOut)}, " +
      s"ICache=$iCacheDesc, DCache=$dCacheDesc$viptAliasDesc$largeLineDesc, " +
      s"icache_coherence=$iCacheCoherenceDesc, dma_coherence=$DMACoherenceDesc, " +
      s"icache_storage=${ICacheStorage.Name}, dcache_storage=${DCacheStorage.Name}, WBuf=$WBufDepth, " +
      s"BTB=${1 << BTBBits}x$BTBWays, JalBTB=${1 << JalBTBBits}x$JalBTBWays, " +
      s"RAS=${1 << RASBits}, simulation_abi=${Validation.OnOff(SimulationABI)}, " +
      s"observe=${Validation.OnOff(EnableAnyObservability)}, " +
      s"gpr_debug=${Validation.OnOff(EnableDynamicGPRDebug)}, dic_arch_counter=${Validation.OnOff(DicArchCounterEnable)}, " +
      s"riscv_arch_pmu=${Validation.OnOff(RISCVArchPMU)}, " +
      s"riscv_arch_pmu_zihpm=${Validation.OnOff(RiscvArchPMUZihpm)}, " +
      s"riscv_arch_pmu_sscofpmf=${Validation.OnOff(RiscvArchPMUSscofpmf)}, " +
      s"dic_arch_counter_events=${PerfDicArchCounterList}, " +
      s"mmu=${MMU.describe}, " +
      s"reset=0x${ResetAddress.toHexString}"
  }
}
