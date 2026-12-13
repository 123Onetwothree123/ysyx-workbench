package RISCV
import chisel3._
import chisel3.util._
object AXIArbiterState extends ChiselEnum {
  val idle, response = Value // 简化设计，就定两个状态吧
}
class AXIArbiter extends Module {
  val io = IO(new Bundle {
    val IFUReadRequest = Flipped(Decoupled(new AXIReadRequest))
    val IFUReadResponse = Decoupled(new AXIReadResponse)
    val LSUReadRequest = Flipped(Decoupled(new AXIReadRequest))
    val LSUReadResponse = Decoupled(new AXIReadResponse)
    val ReadRequest = Decoupled(new AXIReadRequest) // 合并后发给master的
    val ReadResponse = Flipped(Decoupled(new AXIReadResponse)) // master返回的
  })
  val StateRegister = RegInit(AXIArbiterState.idle)
  val OwnerRegister = RegInit(false.B) // 所有权的设计是AI给的方案
  val LastReadOwnerIsLSU = RegInit(false.B)
  // 默认的
  io.IFUReadRequest.ready := false.B
  io.LSUReadRequest.ready := false.B
  io.ReadRequest.valid := false.B
  io.ReadRequest.bits := 0.U.asTypeOf(new AXIReadRequest)
  io.IFUReadResponse.valid := false.B
  io.IFUReadResponse.bits := 0.U.asTypeOf(new AXIReadResponse)
  io.LSUReadResponse.valid := false.B
  io.LSUReadResponse.bits := 0.U.asTypeOf(new AXIReadResponse)
  io.ReadResponse.ready := false.B
  val ChooseIFU =
    io.IFUReadRequest.valid && (!io.LSUReadRequest.valid || LastReadOwnerIsLSU)
  val ChooseLSU =
    io.LSUReadRequest.valid && (!io.IFUReadRequest.valid || !LastReadOwnerIsLSU)
  switch(StateRegister) {
    is(AXIArbiterState.idle) {
      io.IFUReadRequest.ready := ChooseIFU && io.ReadRequest.ready
      io.LSUReadRequest.ready := ChooseLSU && io.ReadRequest.ready
      io.ReadRequest.valid := ChooseIFU || ChooseLSU
      io.ReadRequest.bits := Mux(
        ChooseIFU,
        io.IFUReadRequest.bits,
        io.LSUReadRequest.bits
      )
      io.ReadRequest.bits.id := Mux(ChooseIFU, 0.U, 1.U) // 先标记一下，LSU是1
      when(io.ReadRequest.valid && io.ReadRequest.ready) {
        OwnerRegister := ChooseLSU
        LastReadOwnerIsLSU := ChooseLSU
        StateRegister := AXIArbiterState.response
      }
    }
    is(AXIArbiterState.response) {
      val ReadResponseReady = Mux(
        OwnerRegister,
        io.LSUReadResponse.ready,
        io.IFUReadResponse.ready
      )
      // 把这个ready交给主设备，主设备来根据这个决定这一拍能不能把数据送出去
      io.ReadResponse.ready := ReadResponseReady
      when(OwnerRegister) {
        io.LSUReadResponse.valid := io.ReadResponse.valid
        io.LSUReadResponse.bits := io.ReadResponse.bits
      }.otherwise {
        io.IFUReadResponse.valid := io.ReadResponse.valid
        io.IFUReadResponse.bits := io.ReadResponse.bits
      }
      when(
        io.ReadResponse.valid && ReadResponseReady && io.ReadResponse.bits.last
      ) {
        StateRegister := AXIArbiterState.idle
      }
    }
  }
}
