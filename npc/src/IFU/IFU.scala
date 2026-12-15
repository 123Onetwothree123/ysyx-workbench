package RISCV
import chisel3._
import chisel3.util._
class IFUIO(val AddressWidth: Int = AXIParameters.AddressWidth) extends Bundle {
  val redirect = Input(Bool())
  val RedirectTarget = Input(UInt(AddressWidth.W)) // 重定向的跳转地址
  val FetchAddress = Output(UInt(AddressWidth.W))
  val FetchValid = Output(Bool())
  val FetchReady = Input(Bool())
  // icache返回的32bit指令，如果异常或者别的意外就是变成NPC指令0x00000013
  val ResponseData = Input(UInt(32.W))
  val ResponseAddress = Input(UInt(AddressWidth.W))
  val ResponseFault = Input(Bool())
  val AccessFaultResponse = Input(UInt(2.W)) // AXI错误码
  val ResponseValid = Input(Bool())
  val ResponseReady = Output(Bool())
  val IFUOut = Decoupled(new IFUMessage)
}
class IFU(
    val AddressWidth: Int = AXIParameters.AddressWidth,
    val ResetAddress: Long = 0x30000000L
) extends Module {
  val io = IO(new IFUIO(AddressWidth))
  val PCReg = RegInit(ResetAddress.U(AddressWidth.W))//下次要取的地址
}
