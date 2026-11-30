import _root_.ysyx_26030103.config._
import _root_.ysyx_26030103.common.PMAOptions
import _root_.ysyx_26030103.common.KconfigDefaults
object ElaborateConfig {
  def build(
    config: JsonConfig.Config
  ): ElaborateSettings = {
    val blockSizeLog2       = config.int("cache.block_size_log2", KconfigDefaults.NpcBlockSizeLog2)
    val indexBits           = config.int("cache.index_bits", KconfigDefaults.NpcIndexBits)
    val iCacheBlockSizeLog2 =
      config.int("cache.ICache.block_size_log2", blockSizeLog2)
    val iCacheIndexBits     = config.int("cache.ICache.index_bits", indexBits)
    val dCacheBlockSizeLog2 =
      config.int("cache.DCache.block_size_log2", blockSizeLog2)
    val dCacheIndexBits     = config.int("cache.DCache.index_bits", indexBits)
    val iCacheEnable        = config.bool("cache.ICache.enabled", true)
    val iCacheStorageName   = config.string("cache.ICache.storage", "reg")
    val dCacheEnable        = config.bool("cache.DCache.enabled", false)
    val dCacheStorageName   = config.string("cache.DCache.storage", "reg")
    val iCacheCoherenceName =
      config.string("cache.ICache.coherence", "fence_i")
    val DMACoherenceName    =
      config.string("cache.dma_coherence", "software_flush")
    val WBufDepth           = config.int("cache.wbuf_depth", KconfigDefaults.NpcWBufDepth)
    val BTBBits             = config.int("frontend.btb_bits", KconfigDefaults.NpcBTBBits)
    val BTBWays             = config.int("frontend.btb_ways", KconfigDefaults.NpcBTBWays)
    val JalBTBBits          = config.int("frontend.jal_btb_bits", KconfigDefaults.NpcJalBTBBits)
    val JalBTBWays          = config.int("frontend.jal_btb_ways", KconfigDefaults.NpcJalBTBWays)
    val RASBits             = config.int("frontend.ras_bits", KconfigDefaults.NpcRASBits)
    val cachePadding        = config.int("platform.cache_padding", KconfigDefaults.NpcCachePadding)
    val NpcRAMSize: Long =
      config.long(
        "platform.ram_size",
        KconfigDefaults.NpcRamSize
      )
    val NpcRAMBase: Long =
      config.long(
        "platform.ram_base",
        KconfigDefaults.NpcRamBase
      )
    require(NpcRAMSize >= 4096L, s"NPC_RAM_SIZE=$NpcRAMSize 太小")
    println(
      s"[NPC config] direct-NPC RAM: 0x${NpcRAMSize.toHexString}" +
        s" ($NpcRAMSize bytes)"
    )
    PMAOptions.ValidateNpcRam(
      NpcRAMBase,
      NpcRAMSize,
      s"NPC_RAM_SIZE=$NpcRAMSize 必须是 2 的幂",
      s"NPC_RAM_SIZE=$NpcRAMSize 必须是 4 字节的倍数",
      s"NPC_RAM_BASE=0x${NpcRAMBase.toHexString} 必须非负且按 4 字节对齐",
      "NPC_RAM_BASE + NPC_RAM_SIZE 超出 32 位地址空间"
    )
    val hasChipLink               = config.bool("platform.chip_link", false)
    val PMADefaults               = KconfigDefaults.Pma
    val PMA                       = PMAOptions
      .FromConfig((k, dv) => config.long(k, dv), PMADefaults)
      .copy(NpcRAMBase = NpcRAMBase)
    val XLEN                      = config.int("isa.xlen", KconfigDefaults.NpcXlen)
    val addressWidth              =
      config.int("platform.address_width", if (XLEN == 64) 64 else 32)
    val SOCXLENFollowCPU          = config.bool("isa.soc_xlen_follow_cpu", false)
    val SOCXLEN                   = config.int("isa.soc_xlen", KconfigDefaults.NpcSocXlen)
    val APBXLENFollowSOC          = config.bool("SOC.apb_xlen_follow_soc", true)
    val APBXLEN                   =
      config.int("SOC.apb_xlen", KconfigDefaults.NpcApbXlen)
    val internalBusWidthFollowCPU =
      config.bool("isa.internal_bus_width_follow_cpu", true)
    val internalBusWidth          =
      config.int("isa.internal_bus_width", if (XLEN == 64) 64 else 32)
    val useM                      = config.bool("isa.m", false)
    val useA                      = config.bool("isa.a", false)
    val useC                      = config.bool("isa.c", false)
    val useF                      = config.bool("isa.f", false)
    val useD                      = config.bool("isa.d", false)
    val FPUImplName               = config.string("fpu.impl", "none")
    val FPULength                 = config.int("fpu.flen", KconfigDefaults.NpcFPULen)
    val ALUImplName               = config.string("alu.impl", "standard")
    val IDUDecodeMinimizerName    =
      config.string("idu.decode_minimizer", "qmc")
    val MDUImplName               = config.string("MDU.impl", "standard")
    val mulImplName               = config.string("MDU.mul_impl", "shift_add")
    val divImplName               = config.string("MDU.div_impl", "restoring")
    val sdbEnable                 = config.bool("debug.sdb", false)
    val diffTestEnable            = config.bool("debug.difftest", false)
    val MemoryTraceEnable         = config.bool("debug.mtrace", false)
    val InstructionTraceEnable    = config.bool("debug.itrace", false)
    val FloatTraceEnable          = config.bool("debug.ftrace", false)
    val IringBufferEnable         = config.bool("debug.iringbuf", false)
    val dicArchCounterEnable      = config.bool("debug.dic_arch_counter", false)
    val riscvArchPMU              = config.bool("debug.riscv_arch_pmu", false)
    val riscvArchPMUZihpm         =
      config.bool("debug.riscv_arch_pmu_zihpm", true)
    val riscvArchPMUSscofpmf      =
      config.bool("debug.riscv_arch_pmu_sscofpmf", true)
    // 非对齐访存策略直接读 typed JSON 的 flat 投影；不能只读生成物
    // KconfigDefaults，否则手写/覆盖 JSON 中的 MISALIGNED_* 不会进入 RTL。
    val misalignedSupport         =
      config.bool("MISALIGNED_SUPPORT", KconfigDefaults.NpcMisalignedSupport != 0)
    val misalignedGranuleBytes    =
      config.int("MISALIGNED_GRANULE_BYTES", KconfigDefaults.NpcMisalignedGranuleBytes)
    val misalignedNCSplit         =
      config.bool("MISALIGNED_NC_SPLIT", KconfigDefaults.NpcMisalignedNCSplit != 0)
    val misalignedMMIOFault       =
      config.bool("MISALIGNED_MMIO_FAULT", KconfigDefaults.NpcMisalignedMMIOFault != 0)
    val perf                      = ElaborateProfiles.perfSwitches(config)
    val perfCounters              = ElaborateProfiles.perfCounters(
      config,
      dicArchCounterEnable
    )
    val MDUProfile                = ElaborateProfiles.buildMDUProfile(config)
    val MMUProfile                =
      ElaborateProfiles.buildMMUProfile(config, XLEN)
    val npcConfig                 = NPCConfig(
      XLEN = XLEN,
      AddressWidth = addressWidth,
      SOCXLENFollowCPU = SOCXLENFollowCPU,
      SocXLEN = SOCXLEN,
      APBXLENFollowSOC = APBXLENFollowSOC,
      ApbXLEN = APBXLEN,
      InternalBusWidthFollowCPU = internalBusWidthFollowCPU,
      InternalBusWidth = internalBusWidth,
      UseM = useM,
      UseA = useA,
      UseC = useC,
      UseF = useF,
      UseD = useD,
      FPUImpl = FPUImpl.FromString(FPUImplName),
      FPULen = FPULength,
      FPUProfile = ElaborateProfiles.fpuProfile(config),
      ALUImpl = ALUImpl.FromString(ALUImplName),
      ALUProfile = ElaborateProfiles.aluProfile(config),
      IDUDecodeMinimizer = IDUDecodeMinimizer.FromString(
        IDUDecodeMinimizerName
      ),
      MDUImpl = MDUImpl.FromString(MDUImplName),
      MULImpl = MULImpl.FromString(mulImplName),
      DIVImpl = DIVImpl.FromString(divImplName),
      MDUProfile = MDUProfile,
      ICacheEnable = iCacheEnable,
      ICacheStorage = CacheStorage.FromString(iCacheStorageName),
      DCacheEnable = dCacheEnable,
      DCacheStorage = CacheStorage.FromString(dCacheStorageName),
      ICacheCoherence = ICacheCoherence.FromString(iCacheCoherenceName),
      DMACoherence = DMACoherence.FromString(DMACoherenceName),
      PMARegions = PMA.socRegions(
        hasChipLink,
        MMUProfile.PLICBase,
        MMUProfile.PLICSize
      ),
      ResetAddress = PMA.SOCResetAddress,
      CLINTBase = PMA.CLINTBase,
      CLINTSize = PMA.CLINTSize,
      ChipLinkMemoryBase = PMA.chipLinkMemBase,
      ChipLinkMemorySize = PMA.chipLinkMemSize,
      ICacheDrainTimeout =
        config.int("platform.icache_drain_timeout", KconfigDefaults.ICacheDrainTimeout),
      DCacheDrainTimeout =
        config.int("platform.dcache_drain_timeout", KconfigDefaults.DCacheDrainTimeout),
      LSUDrainTimeout = config.int("platform.lsu_drain_timeout", KconfigDefaults.LSUDrainTimeout),
      ArbiterGrantTimeout =
        config.int("platform.arbiter_grant_timeout", KconfigDefaults.ArbiterGrantTimeout),
      AXIArbCpuResponseQueueDepth =
        config.int("platform.axi_arb_cpu_resp_queue_depth", KconfigDefaults.AXIArbCpuResponseQueueDepth),
      AXIArbDMAResponseQueueDepth =
        config.int("platform.axi_arb_dma_resp_queue_depth", KconfigDefaults.AXIArbDMAResponseQueueDepth),
      AXIXbarResponseQueueDepth =
        config.int("platform.axi_xbar_resp_queue_depth", KconfigDefaults.AXIXbarResponseQueueDepth),
      BlockSizeLog2 = blockSizeLog2,
      IndexBits = indexBits,
      ICacheBlockSizeLog2 = iCacheBlockSizeLog2,
      ICacheIndexBits = iCacheIndexBits,
      DCacheBlockSizeLog2 = dCacheBlockSizeLog2,
      DCacheIndexBits = dCacheIndexBits,
      MisalignedSupport = misalignedSupport,
      MisalignedGranuleBytes = misalignedGranuleBytes,
      MisalignedNCSplit = misalignedNCSplit,
      MisalignedMMIOFault = misalignedMMIOFault,
      WBufDepth = WBufDepth,
      BTBBits = BTBBits,
      BTBWays = BTBWays,
      JalBTBBits = JalBTBBits,
      JalBTBWays = JalBTBWays,
      RASBits = RASBits,
      SimulationABI = config.bool("debug.simulation_abi", true),
      SDBEnable = sdbEnable,
      DiffTestEnable = diffTestEnable,
      MemoryTraceEnable = MemoryTraceEnable,
      InstructionTraceEnable = InstructionTraceEnable,
      FloatTraceEnable = FloatTraceEnable,
      InstructionRingBufferEnable = IringBufferEnable,
      DicArchCounterEnable = dicArchCounterEnable,
      PerfDicArchCounterGroupFlags = perf,
      RISCVArchPMU = riscvArchPMU,
      RiscvArchPMUZihpm = riscvArchPMUZihpm,
      RiscvArchPMUSscofpmf = riscvArchPMUSscofpmf,
      PerfDicArchCounters = perfCounters,
      MMU = MMUProfile
    )
    ElaborateSettings(
      config = npcConfig,
      cachePadding = cachePadding,
      NpcRAMSize = NpcRAMSize,
      hasChipLink = hasChipLink,
      PMA = PMA
    )
  }
}
