package RISCV
import chisel3._
class RISCV extends Module {
  val io = IO(new RISCVIO)
  val BusMaster = Module(new AXIMaster)
  val BusArbiter = Module(new AXIArbiter)
  val CSR = Module(new CSR)

  CSR.io.Address := 0.U(12.W)
  CSR.io.WriteEnable := false.B
  CSR.io.WriteData := 0.U(32.W)
  CSR.io.TrapRequest := false.B
  CSR.io.TrapPC := 0.U(32.W)
  CSR.io.TrapCause := 0.U(32.W)
  CSR.io.TrapTval := 0.U(32.W)
  CSR.io.MretRequest := false.B

  BusArbiter.io.IFUReadRequest.valid := false.B
  BusArbiter.io.IFUReadRequest.bits := 0.U.asTypeOf(new AXIReadRequest)
  BusArbiter.io.IFUReadResponse.ready := false.B

  BusArbiter.io.LSUReadRequest.valid := false.B
  BusArbiter.io.LSUReadRequest.bits := 0.U.asTypeOf(new AXIReadRequest)
  BusArbiter.io.LSUReadResponse.ready := false.B

  BusMaster.io.ReadRequest <> BusArbiter.io.ReadRequest
  BusArbiter.io.ReadResponse <> BusMaster.io.ReadResponse

  BusMaster.io.LSUWriteAddress.valid := false.B
  BusMaster.io.LSUWriteAddress.bits := 0.U.asTypeOf(new AXIWriteAddress)
  BusMaster.io.LSUWriteData.valid := false.B
  BusMaster.io.LSUWriteData.bits := 0.U.asTypeOf(new AXIWriteData)
  BusMaster.io.LSUWriteResponse.ready := false.B

  io.master <> BusMaster.io.Master
  io.slave.awready := false.B
  io.slave.wready := false.B
  io.slave.bvalid := false.B
  io.slave.bid := 0.U(4.W)
  io.slave.bresp := 0.U(2.W)
  io.slave.arready := false.B
  io.slave.rvalid := false.B
  io.slave.rid := 0.U(4.W)
  io.slave.rdata := 0.U(32.W)
  io.slave.rresp := 0.U(2.W)
  io.slave.rlast := false.B
  io.trap.valid := false.B
  io.trap.PC := 0.U(32.W)
  io.debug.GPRRdata := 0.U(32.W)
  io.debug.GPRWen := false.B
  io.debug.GPRWaddr := 0.U(5.W)
  io.debug.PC := 0.U(32.W)
  io.debug.NextPC := 0.U(32.W)
  io.debug.ArchPC := 0.U(32.W)
  io.debug.instructions := 0.U(32.W)
  io.debug.MTraceValid := false.B
  io.debug.MTracePC := 0.U(32.W)
  io.debug.MTraceWen := false.B
  io.debug.MTraceAddress := 0.U(32.W)
  io.debug.MTraceWdata := 0.U(32.W)
  io.debug.MTraceRdata := 0.U(32.W)
  io.debug.MTraceWidth := 0.U(2.W)
  io.debug.AccessFault := false.B
  io.debug.AccessFaultPC := 0.U(32.W)
  io.debug.AccessFaultResponse := 0.U(2.W)
  io.debug.commit := false.B
  io.debug.TrapValid := false.B
  io.debug.TrapPC := 0.U(32.W)
  io.debug.TrapTarget := 0.U(32.W)
  io.debug.TrapCause := 0.U(32.W)
  io.debug.TrapTval := 0.U(32.W)
  io.debug.CSRMstatus := CSR.io.mstatus
  io.debug.CSRMtvec := CSR.io.mtvec
  io.debug.CSRMepc := CSR.io.mepc
  io.debug.CSRMcause := CSR.io.mcause
  io.debug.TrapMstatus := 0.U(32.W)
  io.debug.TrapMtvec := 0.U(32.W)
  io.debug.TrapMepc := 0.U(32.W)
  io.debug.TrapMcause := 0.U(32.W)
  io.perf.elements.foreach { case (_, u: UInt) =>
    u := 0.U
  }
}
