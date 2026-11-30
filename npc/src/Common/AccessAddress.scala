package ysyx_26030103.common

import chisel3._
import chisel3.util._

/** 访存地址的纯组合 helper。
  *
  * LSUMMU 的 VA 侧判定与 LSU 的 VA 分段/PA 对齐共用同一套公式：
  * 4KiB 页内偏移在 VA→PA 翻译前后不变，因此跨页、页 1 和自然对齐
  * 都可以直接对调用方给出的地址计算。这里只放无状态函数，不改变
  * MMIO、跨页或非对齐策略。
  */
object AccessAddress {
  final val PageOffsetBits: Int = 12

  /** 访问宽度选择 0/1/2/3（1/2/4/8 字节）对应的末字节偏移。
    *
    * resultWidth 必须与调用方原表达式的位宽一致，避免改变加法宽度。
    */
  def LastByteOffset(width: UInt, resultWidth: Int): UInt =
    MuxLookup(width, 0.U(resultWidth.W))(
      Seq(
        0.U -> 0.U(resultWidth.W),
        1.U -> 1.U(resultWidth.W),
        2.U -> 3.U(resultWidth.W),
        3.U -> 7.U(resultWidth.W)
      )
    )

  /** 访问末字节地址，size 为访问字节数。 */
  def LastByte(address: UInt, size: UInt): UInt =
    address + size - 1.U

  /** 两个地址是否落在不同 4KiB 页。 */
  def CrossesPage(first: UInt, last: UInt, addressWidth: Int): Bool =
    first(addressWidth - 1, PageOffsetBits) =/=
      last(addressWidth - 1, PageOffsetBits)

  /** 跨页访问的第二页地址：页号 +1，页内偏移清零。 */
  def Page1Address(address: UInt, addressWidth: Int): UInt =
    Cat(
      address(addressWidth - 1, PageOffsetBits) + 1.U,
      0.U(PageOffsetBits.W)
    )

  /** AMO/LR/SC 的自然对齐：地址低 width 位全为 0，width=0 恒对齐。 */
  def AtomicAligned(address: UInt, width: UInt): Bool =
    Mux(
      width === "b11".U,
      address(2, 0) === 0.U,
      Mux(
        width === "b10".U,
        address(1, 0) === 0.U,
        Mux(width === "b01".U, !address(0), true.B)
      )
    )

  /** [address, address+size) 覆盖的粒度块数。
    *
    * granuleLog2=0 时粒度块为 1 字节，页内/块内偏移恒为 0；
    * 此时公式退化为访问字节数，与原掩码比较在 granule=1 下的语义一致。
    */
  def GranuleCount(
      address: UInt,
      size: UInt,
      granuleLog2: Int
  ): UInt = {
    val offset =
      if (granuleLog2 == 0) 0.U else address(granuleLog2 - 1, 0)
    (((offset + size) - 1.U) >> granuleLog2) +& 1.U
  }

  /** 同 GranuleCount，并给出是否只覆盖一个粒度块。 */
  def GranuleSpan(
      address: UInt,
      size: UInt,
      granuleLog2: Int
  ): (UInt, Bool) = {
    val count = GranuleCount(address, size, granuleLog2)
    (count, count === 1.U)
  }
}
