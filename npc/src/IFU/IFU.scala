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
  val PCReg = RegInit(ResetAddress.U(AddressWidth.W)) // 下次要取的地址
  val aligned = PCReg(1, 0) === 0.U
  // 现在的icache回复本身是取指fault
  val CurrentFault = io.ResponseValid && io.ResponseFault
  // 这是AI推荐写的，要我加一个条件保险，已经交付过取指异常后置1，暂停发起新的请求，一直到redirect到来
  val FaultHoldReg = RegInit(false.B)
  val FetchValid = !io.redirect && !FaultHoldReg && aligned && !CurrentFault
  val FetchAccept = FetchValid && io.FetchReady
  io.FetchAddress := PCReg
  io.FetchValid := FetchValid
  val NormalValid = io.ResponseValid && !FaultHoldReg && aligned
  // 非对齐就不实现了，比较之前的分支做过了，这里就直接简化设计吧
  val SyntheticValid = !aligned && !FaultHoldReg
  // AI复查我的代码的时候发现的问题，重定向的时候，这一拍的时候是不允许把旧响应的状态送给StageConnect
  val IFUOutValid = !io.redirect && (NormalValid || SyntheticValid)
  io.IFUOut.valid := IFUOutValid
  val IFUOutBits = WireDefault(0.U.asTypeOf(new IFUMessage))
  IFUOutBits.ProgramCounter := Mux(SyntheticValid, PCReg, io.ResponseAddress)
  // 正常回应的时候就直接刷icache的数据，icache fault的时候已经是nop了，AI的建议是非对齐让IFU自己填标注RISC-V NOP
  IFUOutBits.instruction := Mux(
    SyntheticValid,
    "h00000013".U,
    io.ResponseAddress
  )
  // 也是AI给的防御编程的建议，本来是直接只看RF的，但是AI建议直接强制非对齐恒定为1
  IFUOutBits.ExceptionValid := Mux(SyntheticValid, true.B, io.ResponseFault)
  // 标记一下规则，虽然我觉得注释不太可靠
  // 取指access fault的cause是1
  // instruction address misaligned的cause是0
  IFUOutBits.ExceptionCause := Mux(
    SyntheticValid,
    0.U(4.W),
    Mux(io.ResponseFault, 1.U(4.W), 0.U(4.W))
  )
  // 也是AI建议的增加非对齐条件防御性编程代码
  // 正常是0，然后非对齐没有AXI错误码，所以也写成0
  IFUOutBits.AccessFaultResponse := Mux(
    SyntheticValid,
    0.U(2.W),
    Mux(io.ResponseFault, io.AccessFaultResponse, 0.U(2.W))
  )
  io.IFUOut.bits := IFUOutBits
  io.ResponseReady := !io.redirect && NormalValid && io.IFUOut.ready
  val IFUOutFire = IFUOutValid && io.IFUOut.ready
  when(io.redirect) {
    PCReg := io.RedirectTarget
    FaultHoldReg := false.B
  }.elsewhen(IFUOutFire && IFUOutBits.ExceptionValid) {
    FaultHoldReg := true.B
  }.elsewhen(FetchAccept) {
    PCReg := PCReg + 4.U
  }
}
