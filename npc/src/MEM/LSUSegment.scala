package ysyx_26030103.mem

import chisel3._
import chisel3.util._
import _root_.ysyx_26030103.common.AccessAddress

/** LSU 非对齐/跨页访存的纯地址 helper。
  *
  * 普通 load 分段、store 写缓冲分段和分段写数据拼装共用同一套
  * “段地址 / 页 1 判定 / 页 1 物理地址”规则；这里只放组合函数，
  * 不持有状态，也不改变 MMIO、跨页或非对齐策略。
  */
private[mem] object LSUSegment {
  /** 跨页访问的第二页虚拟地址：页号 +1，页内偏移清零。 */
  def Page1VirtualAddress(
      VirtualAddress: UInt,
      AddressWidth: Int
  ): UInt =
    AccessAddress.Page1Address(VirtualAddress, AddressWidth)

  /** 两个地址是否落在不同 4KiB 页。 */
  def CrossesPage(upper: UInt, base: UInt, AddressWidth: Int): Bool =
    AccessAddress.CrossesPage(upper, base, AddressWidth)

  /** 第 SegmentIndex 个粒度块的虚拟地址。
    *
    * 段按配置粒度对齐后递增，而不是简单 VA+offset；这样每一段都能
    * 独立产生 PMA/MMU 标签，和非对齐分段访存的语义一致。
    */
  def SegmentAddress(
      BaseVirtualAddress: UInt,
      SegmentIndex: UInt,
      SegmentLog2: Int,
      AddressWidth: Int
  ): UInt =
    Cat(BaseVirtualAddress(AddressWidth - 1, SegmentLog2), 0.U(SegmentLog2.W)) +
      (SegmentIndex << SegmentLog2)

  /** 当前粒度块是否已经跨到第二页。 */
  def SegmentUsesPage1(
      SegmentVirtualAddress: UInt,
      BaseVirtualAddress: UInt,
      AddressWidth: Int
  ): Bool =
    CrossesPage(SegmentVirtualAddress, BaseVirtualAddress, AddressWidth)

  /** 第二页物理地址：有翻译结果用翻译结果，否则按连续物理页外推。 */
  def Page1PhysicalAddress(
      base: UInt,
      Page1PhysicalAddress: UInt,
      Page1Valid: Bool,
      VirtualAddress: UInt,
      AddressWidth: Int
  ): UInt = {
    val Page1Base = Mux(
      Page1Valid,
      Page1PhysicalAddress & ~"hfff".U(AddressWidth.W),
      (base & ~"hfff".U(AddressWidth.W)) + "h1000".U(AddressWidth.W)
    )
    Page1Base | VirtualAddress(11, 0)
  }

  /** 某个粒度段的物理地址：第一页直接用基页，第二页走 Page1PhysicalAddress。
    *
    * `CrossPage` 是整笔访问是否跨页；只有跨页访问才可能落到第二页。
    */
  def SegmentPhysicalAddress(
      base: UInt,
      Page1PhysicalAddress: UInt,
      Page1Valid: Bool,
      SegmentVirtualAddress: UInt,
      BaseVirtualAddress: UInt,
      CrossPage: Bool,
      AddressWidth: Int
  ): UInt =
    Mux(
      CrossPage &&
        SegmentUsesPage1(
          SegmentVirtualAddress,
          BaseVirtualAddress,
          AddressWidth),
      // 形参 Page1PhysicalAddress 遮蔽了同名方法，这里显式限定 object。
      LSUSegment.Page1PhysicalAddress(
        base,
        Page1PhysicalAddress,
        Page1Valid,
        SegmentVirtualAddress,
        AddressWidth),
      (base & ~"hfff".U(AddressWidth.W)) | SegmentVirtualAddress(11, 0)
    )
}
