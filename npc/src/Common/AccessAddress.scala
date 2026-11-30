package ysyx_26030103.common

import chisel3._
import chisel3.util._

// VA/PA 共用的纯组合地址 helper；页内偏移在翻译前后不变。
object AccessAddress {
  final val PageOffsetBits: Int = 12

  // resultWidth 保持调用方原表达式的位宽。
  def LastByteOffset(width: UInt, resultWidth: Int): UInt =
    MuxLookup(width, 0.U(resultWidth.W))(Seq(
      0.U -> 0.U(resultWidth.W),
      1.U -> 1.U(resultWidth.W),
      2.U -> 3.U(resultWidth.W),
      3.U -> 7.U(resultWidth.W)
    ))

  def LastByte(address: UInt, size: UInt): UInt =
    address + size - 1.U

  def CrossesPage(first: UInt, last: UInt, addressWidth: Int): Bool =
    first(addressWidth - 1, PageOffsetBits) =/=
      last(addressWidth - 1, PageOffsetBits)

  def Page1Address(address: UInt, addressWidth: Int): UInt =
    Cat(address(addressWidth - 1, PageOffsetBits) + 1.U, 0.U(PageOffsetBits.W))

  // width=0 时恒对齐。
  def AtomicAligned(address: UInt, width: UInt): Bool =
    Mux(width === "b11".U, address(2, 0) === 0.U,
      Mux(width === "b10".U, address(1, 0) === 0.U,
        Mux(width === "b01".U, !address(0), true.B)))

  // granuleLog2=0（1 字节粒度）时偏移为 0，公式退化为访问字节数。
  def GranuleCount(address: UInt, size: UInt, granuleLog2: Int): UInt = {
    val offset = if (granuleLog2 == 0) 0.U else address(granuleLog2 - 1, 0)
    (((offset + size) - 1.U) >> granuleLog2) +& 1.U
  }
  def GranuleSpan(address: UInt, size: UInt, granuleLog2: Int): (UInt, Bool) = {
    val count = GranuleCount(address, size, granuleLog2)
    (count, count === 1.U)
  }
}
