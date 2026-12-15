package RISCV
import chisel3._
import chisel3.util._
class IFUIO(val AddressWidth: Int = AXIParameters.AddressWidth)
    extends Bundle {
  val redirect = Input(Bool())
  val RedirectTarget = Input(UInt(AddressWidth.W))
  val FetchAddress = Output(UInt(AddressWidth.W))
  val FetchValid = Output(Bool())
  val FetchReady = Input(Bool())
  val ResponseData = Input(UInt(32.W))
  val ResponseAddress = Input(UInt(AddressWidth.W))
  val ResponseFault = Input(Bool())
  val AccessFaultResponse = Input(UInt(2.W))
  val ResponseValid = Input(Bool())
  val ResponseReady = Output(Bool())
  val IFUOut = Decoupled(new IFUMessage)
}
class IFU(val AddressWidth: Int = AXIParameters.AddressWidth)
    extends Module {
  val io = IO(new IFUIO(AddressWidth))
  io := DontCare
}
