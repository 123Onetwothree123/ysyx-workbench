package ysyx_26030103.infra

import chisel3._
import chisel3.util._
import _root_.ysyx_26030103.common._

private[infra] trait AXI5XbarDecode {
  this: AXI5Xbar =>

  private val busLaneBits = log2Ceil(DataWidth / 8)

  def isCLINT(address: UInt, length: UInt, size: UInt, burst: UInt): Bool =
    AXI5Burst.WithinWindow(
      address,
      length,
      size,
      burst,
      CLINTBaseValue,
      CLINTBaseValue + CLINTSizeBytes
    )
  def isPLIC(address: UInt, length: UInt, size: UInt, burst: UInt): Bool =
    AXI5Burst.WithinWindow(
      address,
      length,
      size,
      burst,
      PLICBaseValue,
      PLICBaseValue + PLICSizeBytes
    )
  private val readableRegions = PMARegions.filter(_.Readable)
  private val writableRegions = PMARegions.filter(_.Writable)
  // PLIC/CLINT 同样要过 PMA：要求某个可读/可写区域完整覆盖整个窗口。
  private def coversRegion(region: PMARegion,
                           base: BigInt,
                           size: BigInt): Boolean =
    region.Covers(base.toLong, size.toLong)
  private val ReadableCLINT = readableRegions.exists(region =>
    coversRegion(region, CLINTBaseValue, CLINTSizeBytes))
  private val WritableCLINT = writableRegions.exists(region =>
    coversRegion(region, CLINTBaseValue, CLINTSizeBytes))
  private val ReadablePLIC = readableRegions.exists(region =>
    coversRegion(region, PLICBaseValue, PLICSizeBytes))
  private val WritablePLIC = writableRegions.exists(region =>
    coversRegion(region, PLICBaseValue, PLICSizeBytes))

  def decode(
      address: UInt,
      length: UInt,
      size: UInt,
      burst: UInt,
      isWrite: Boolean
  ): UInt = {
    val configSupported =
      size <= busLaneBits.U && (burst === 0.U || burst === 1.U)
    val CLINTPermitted = if (isWrite) WritableCLINT else ReadableCLINT
    val PLICPermitted = if (isWrite) WritablePLIC else ReadablePLIC
    // PLIC 叶子只做单拍：不处理 AWLEN/WLAST，读响应只在首拍置 RLAST；
    // burst 非单拍或 PMA 未授权时必须本地判非法，不能按起始地址转发。
    val PLICAddress = isPLIC(address, 0.U, size, burst)
    Mux(
      !configSupported,
      targetInvalid,
      Mux(
        CLINTPermitted.B && isCLINT(address, length, size, burst),
        TargetCLINT,
        Mux(
          PLICAddress,
          Mux(
            PLICPermitted.B && length === 0.U && size <= 2.U,
            TargetPLIC,
            targetInvalid
          ),
          // 开放地址空间：NPC 只把 CLINT/PLIC 留在内部，其余地址全部
          // 转发到 SoCBus。PMA 不再作为“哪些地址存在”的白名单，地址
          // 是否有效、设备是否存在由下游 SoC 的 AXI 响应决定。
          targetSoCBus
        )
      )
    )
  }
}
