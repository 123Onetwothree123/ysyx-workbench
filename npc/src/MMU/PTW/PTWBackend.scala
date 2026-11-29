package ysyx_26030103.mmu
import _root_.ysyx_26030103.common.KconfigDefaults

import chisel3._
import chisel3.util._

// PTW 后端公共端口：independent 多 walker 簇与 pipelined 共用，MMU 按
// `MMU_PTW_ARCH` 选择实现；地址宽度按 XLEN/AddressWidth 参数化。
class PTWBackendIO(
    ResponsePorts: Int,
    XLEN: Int = KconfigDefaults.NpcXlen,
    AddressWidth: Int = KconfigDefaults.NpcAddressWidth,
    PTEWidth: Int = KconfigDefaults.MMUPTEWidth
) extends Bundle {
  val request = Flipped(Decoupled(new PTWRequest(XLEN, AddressWidth)))
  val response = Vec(ResponsePorts, Decoupled(
    new PTWResponse(XLEN, AddressWidth, PTEWidth)))
  val bus = new PTEBusIO(AddressWidth)
  val flush = Input(Bool())
}

// PTW 后端基类，统一 MMU 侧的类型。
abstract class PTWBackend(
    ResponsePorts: Int,
    XLEN: Int = KconfigDefaults.NpcXlen,
    AddressWidth: Int = KconfigDefaults.NpcAddressWidth,
    PTEWidth: Int = KconfigDefaults.MMUPTEWidth
) extends Module {
  val io = IO(new PTWBackendIO(ResponsePorts, XLEN, AddressWidth, PTEWidth))
}
