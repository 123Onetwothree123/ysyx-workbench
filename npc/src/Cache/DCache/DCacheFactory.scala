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
  private def MakeReg(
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
  ): DCacheBase =
    Module(
      new DCacheReg(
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
    )

  private def MakeSram(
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
      PMARegions: Seq[PMARegion],
      bypass: Boolean
  ): DCacheBase =
    Module(
      new DCacheSRAM(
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
        Bypass = bypass,
        DrainTimeout = DrainTimeout,
        PMARegions = PMARegions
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
    Storage match {
      case CacheStorage.Reg =>
        MakeReg(Enable, BlockSizeLog2, IndexBits, AddressWidth, DataWidth,
          BusDataWidth, VIPT, VIPTAliasSafe, VIPTAliasScanMode, DMASnoop,
          VIPTAliasScanWidth, VIPTAliasDirectoryEntries,
          VIPTAliasEventQueueDepth, CacheableBase, CacheableMask,
          DrainTimeout, PMARegions)
      case CacheStorage.SRAM =>
        MakeSram(Enable, BlockSizeLog2, IndexBits, AddressWidth, DataWidth,
          BusDataWidth, VIPT, VIPTAliasSafe, VIPTAliasScanMode, DMASnoop,
          VIPTAliasScanWidth, VIPTAliasDirectoryEntries,
          VIPTAliasEventQueueDepth, CacheableBase, CacheableMask,
          DrainTimeout, PMARegions, true)
      case CacheStorage.SRAMNoBypass =>
        MakeSram(Enable, BlockSizeLog2, IndexBits, AddressWidth, DataWidth,
          BusDataWidth, VIPT, VIPTAliasSafe, VIPTAliasScanMode, DMASnoop,
          VIPTAliasScanWidth, VIPTAliasDirectoryEntries,
          VIPTAliasEventQueueDepth, CacheableBase, CacheableMask,
          DrainTimeout, PMARegions, false)
    }
  }
}
