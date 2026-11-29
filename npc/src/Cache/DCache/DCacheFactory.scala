package ysyx_26030103.cache

import chisel3._
import _root_.ysyx_26030103.common.PMARegion
import _root_.ysyx_26030103.common.PhysicalMemoryMap
import _root_.ysyx_26030103.common.KconfigDefaults
import _root_.ysyx_26030103.config._

/** 按配置选择数据缓存实现。
  *
  * 存储介质由 Storage 选择：寄存器阵列(Reg)或同步读SRAM(SRAM/SRAMNoBypass)。
  * 公共 core + 两个存储适配：Reg 组合读，SRAM 同步读（响应多一拍）。
  * 修改任一实现后必须跑 csrc/Test/rtl/issue-audit-test 全套。
  */
object DCacheFactory {
  // Create 的参数集合。DCacheReg/DCacheSRAM 共用同一组几何、alias/PMA 与
  // 排空参数，集中在这里避免两个构造辅助函数各写一遍同样的形参表。
  private final case class DCacheBuildParams(
      Enable: Boolean,
      BlockSizeLog2: Int,
      IndexBits: Int,
      AddressWidth: Int,
      DataWidth: Int,
      BusDataWidth: Int,
      VIPT: Boolean,
      VIPTAliasSafe: Boolean,
      VIPTAliasScanMode: String,
      DMASnoop: Boolean,
      VIPTAliasScanWidth: Int,
      VIPTAliasDirectoryEntries: Int,
      VIPTAliasEventQueueDepth: Int,
      CacheableBase: Long,
      CacheableMask: Long,
      DrainTimeout: Int,
      PMARegions: Seq[PMARegion]
  )

  private def MakeReg(build: DCacheBuildParams): DCacheBase =
    Module(
      new DCacheReg(
        Enable = build.Enable,
        BlockSizeLog2 = build.BlockSizeLog2,
        IndexBits = build.IndexBits,
        AddressWidth = build.AddressWidth,
        DataWidth = build.DataWidth,
        BusDataWidth = build.BusDataWidth,
        VIPT = build.VIPT,
        VIPTAliasSafe = build.VIPTAliasSafe,
        VIPTAliasScanMode = build.VIPTAliasScanMode,
        DMASnoop = build.DMASnoop,
        VIPTAliasScanWidth = build.VIPTAliasScanWidth,
        VIPTAliasDirectoryEntries = build.VIPTAliasDirectoryEntries,
        VIPTAliasEventQueueDepth = build.VIPTAliasEventQueueDepth,
        CacheableBase = build.CacheableBase,
        CacheableMask = build.CacheableMask,
        DrainTimeout = build.DrainTimeout,
        PMARegions = build.PMARegions
      )
    )

  private def MakeSram(
      build: DCacheBuildParams,
      bypass: Boolean
  ): DCacheBase =
    Module(
      new DCacheSRAM(
        Enable = build.Enable,
        BlockSizeLog2 = build.BlockSizeLog2,
        IndexBits = build.IndexBits,
        AddressWidth = build.AddressWidth,
        DataWidth = build.DataWidth,
        BusDataWidth = build.BusDataWidth,
        VIPT = build.VIPT,
        VIPTAliasSafe = build.VIPTAliasSafe,
        VIPTAliasScanMode = build.VIPTAliasScanMode,
        DMASnoop = build.DMASnoop,
        VIPTAliasScanWidth = build.VIPTAliasScanWidth,
        VIPTAliasDirectoryEntries = build.VIPTAliasDirectoryEntries,
        VIPTAliasEventQueueDepth = build.VIPTAliasEventQueueDepth,
        CacheableBase = build.CacheableBase,
        CacheableMask = build.CacheableMask,
        Bypass = bypass,
        DrainTimeout = build.DrainTimeout,
        PMARegions = build.PMARegions
      )
    )

  def Create(
      Enable: Boolean = true,
      BlockSizeLog2: Int = KconfigDefaults.NpcDCacheBlockSizeLog2,
      IndexBits: Int = KconfigDefaults.NpcDCacheIndexBits,
      AddressWidth: Int = KconfigDefaults.NpcAddressWidth,
      DataWidth: Int = KconfigDefaults.NpcInternalBusWidth,
      BusDataWidth: Int = KconfigDefaults.NpcInternalBusWidth,
      CacheableBase: Long = 0L,
      CacheableMask: Long = 0L,
      DrainTimeout: Int = KconfigDefaults.DCacheDrainTimeout,
      PMARegions: Seq[PMARegion] =
        PhysicalMemoryMap.SoC(HasChipLink = false),
      Storage: CacheStorage = CacheStorage.Reg,
      VIPT: Boolean = false,
      VIPTAliasSafe: Boolean = false,
      VIPTAliasScanMode: String = "all_sets",
      DMASnoop: Boolean = false,
      VIPTAliasScanWidth: Int = 0,
      VIPTAliasDirectoryEntries: Int = 0,
      VIPTAliasEventQueueDepth: Int =
        KconfigDefaults.MMUCacheVIPTAliasEventQueueDepth
  ): DCacheBase = {
    val build = DCacheBuildParams(
      Enable = Enable,
      BlockSizeLog2 = BlockSizeLog2,
      IndexBits = IndexBits,
      AddressWidth = AddressWidth,
      DataWidth = DataWidth,
      BusDataWidth = BusDataWidth,
      VIPT = VIPT,
      VIPTAliasSafe = VIPTAliasSafe,
      VIPTAliasScanMode = VIPTAliasScanMode,
      DMASnoop = DMASnoop,
      VIPTAliasScanWidth = VIPTAliasScanWidth,
      VIPTAliasDirectoryEntries = VIPTAliasDirectoryEntries,
      VIPTAliasEventQueueDepth = VIPTAliasEventQueueDepth,
      CacheableBase = CacheableBase,
      CacheableMask = CacheableMask,
      DrainTimeout = DrainTimeout,
      PMARegions = PMARegions
    )
    Storage match {
      case CacheStorage.Reg =>
        MakeReg(build)
      case CacheStorage.SRAM =>
        MakeSram(build, bypass = true)
      case CacheStorage.SRAMNoBypass =>
        MakeSram(build, bypass = false)
    }
  }
}
