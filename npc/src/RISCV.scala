package RISCV
import chisel3._
import chisel3.util._
class RISCV extends Module {
  val io = IO(new RISCVIO)
  val IFUModule = Module(new IFU)
  val IDUModule = Module(new IDU)
  val EXUModule = Module(new EXU)
  val LSUModule = Module(new LSU)
  val WBUModule = Module(new WBU)
  val GPRModule = Module(new GPR)
  val CSRModule = Module(new CSR)
  val CommitUnitModule = Module(new CommitUnit)
  val HazardUnitModule = Module(new HazardUnit)
  val ICacheModule = Module(new ICache)
  val AXIArbiterModule = Module(new AXIArbiter)
  val AXIMasterModule = Module(new AXIMaster)

  val StageFlushVector = Wire(Vec(4, new StageFlush))
  StageFlushVector(0).kind := Mux(
    WBUModule.io.SimulationHaltCommit,
    StageFlushKind.DropAll,
    CommitUnitModule.io.flush(0).kind
  )
  StageFlushVector(1).kind := Mux(
    WBUModule.io.SimulationHaltCommit,
    StageFlushKind.DropAll,
    CommitUnitModule.io.flush(1).kind
  )
  StageFlushVector(2).kind := Mux(
    WBUModule.io.SimulationHaltCommit,
    StageFlushKind.DropAll,
    CommitUnitModule.io.flush(2).kind
  )
  StageFlushVector(3).kind := CommitUnitModule.io.flush(3).kind
  StageConnect(IFUModule.io.IFUOut, IDUModule.io.in, StageFlushVector(0))
  StageConnect(IDUModule.io.out, EXUModule.io.in, StageFlushVector(1))
  StageConnect(EXUModule.io.out, LSUModule.io.in, StageFlushVector(2))
  StageConnect(LSUModule.io.out, WBUModule.io.in, StageFlushVector(3))

  ICacheModule.io.FetchAddress := IFUModule.io.FetchAddress
  ICacheModule.io.FetchValid := IFUModule.io.FetchValid
  IFUModule.io.FetchReady := ICacheModule.io.FetchReady
  IFUModule.io.ResponseData := ICacheModule.io.ResponseData
  IFUModule.io.ResponseAddress := ICacheModule.io.ResponseAddress
  IFUModule.io.ResponseFault := ICacheModule.io.ResponseFault
  IFUModule.io.AccessFaultResponse := ICacheModule.io.AccessFaultResponse
  IFUModule.io.ResponseValid := ICacheModule.io.ResponseValid
  ICacheModule.io.ResponseReady := IFUModule.io.ResponseReady
  IFUModule.io.redirect := CommitUnitModule.io.redirect
  IFUModule.io.RedirectTarget := CommitUnitModule.io.RedirectTarget
  ICacheModule.io.kill := CommitUnitModule.io.ICacheKill
  ICacheModule.io.flush := CommitUnitModule.io.ICacheFlush

  GPRModule.io.ReadAddress1 := IDUModule.io.ReadAddress1
  GPRModule.io.ReadAddress2 := IDUModule.io.ReadAddress2
  IDUModule.io.ReadData1 := GPRModule.io.ReadData1
  IDUModule.io.ReadData2 := GPRModule.io.ReadData2
  GPRModule.io.WriteData := WBUModule.io.GPRWriteData
  GPRModule.io.WriteAddress := WBUModule.io.GPRWriteAddress
  GPRModule.io.WriteEnable := WBUModule.io.GPRWriteEnable
  GPRModule.io.DebugReadAddress := io.debug.GPRRaddr

  HazardUnitModule.io.IDUValid := IDUModule.io.in.valid
  HazardUnitModule.io.IDURs1 := IDUModule.io.out.bits.Rs1
  HazardUnitModule.io.IDURs2 := IDUModule.io.out.bits.Rs2
  HazardUnitModule.io.IDUCSRImmediate := IDUModule.io.out.bits.CSRImmediate
  HazardUnitModule.io.IDUExceptionValid := IDUModule.io.out.bits.ExceptionValid
  HazardUnitModule.io.EXValid := EXUModule.io.in.valid
  HazardUnitModule.io.EXRd := EXUModule.io.in.bits.Rd
  HazardUnitModule.io.EXRegisterWrite := EXUModule.io.in.bits.RegisterWrite
  HazardUnitModule.io.EXMemoryValid := EXUModule.io.in.bits.MemoryValid
  HazardUnitModule.io.EXMemoryWrite := EXUModule.io.in.bits.MemoryWrite
  HazardUnitModule.io.EXIsCSR := EXUModule.io.in.bits.IsCSR
  HazardUnitModule.io.LSUBusy := LSUModule.io.LSUBusy
  IDUModule.io.stall := HazardUnitModule.io.IDUStall

  val EXMEMValid =
    LSUModule.io.in.valid && !LSUModule.io.in.bits.ExceptionValid &&
      (LSUModule.io.in.bits.WritebackSelect === WritebackSelect.ALUResult ||
        LSUModule.io.in.bits.WritebackSelect === WritebackSelect.ProgramCounterPlusFour)
  val EXMEMProgramCounterPlusFour =
    (LSUModule.io.in.bits.ProgramCounter + 4.U)(31, 0)
  val EXMEMForwardData = Mux(
    LSUModule.io.in.bits.WritebackSelect === WritebackSelect.ProgramCounterPlusFour,
    EXMEMProgramCounterPlusFour,
    LSUModule.io.in.bits.ALUResult
  )
  EXUModule.io.EXMEMValid := EXMEMValid
  EXUModule.io.EXMEMRd := LSUModule.io.in.bits.Rd
  EXUModule.io.EXMEMRegisterWrite := LSUModule.io.in.bits.RegisterWrite
  EXUModule.io.EXMEMForwardData := EXMEMForwardData

  val MEMWBProgramCounterPlusFour =
    (WBUModule.io.in.bits.ProgramCounter + 4.U)(31, 0)
  val MEMWBForwardData =
    MuxLookup(WBUModule.io.in.bits.WritebackSelect, WBUModule.io.in.bits.ALUResult)(
      Seq(
        WritebackSelect.ALUResult -> WBUModule.io.in.bits.ALUResult,
        WritebackSelect.LoadData -> WBUModule.io.in.bits.LoadData,
        WritebackSelect.CSRReadData -> WBUModule.io.in.bits.CSRReadData,
        WritebackSelect.ProgramCounterPlusFour -> MEMWBProgramCounterPlusFour
      )
    )
  EXUModule.io.MEMWBValid :=
    WBUModule.io.in.valid && !WBUModule.io.in.bits.ExceptionValid
  EXUModule.io.MEMWBRd := WBUModule.io.in.bits.Rd
  EXUModule.io.MEMWBRegisterWrite := WBUModule.io.in.bits.RegisterWrite
  EXUModule.io.MEMWBForwardData := MEMWBForwardData
  EXUModule.io.LSUBusy := LSUModule.io.LSUBusy

  CSRModule.io.Address := LSUModule.io.CSRAddress
  CSRModule.io.WriteEnable := LSUModule.io.CSRWriteEnable
  CSRModule.io.WriteData := LSUModule.io.CSRWriteData
  LSUModule.io.CSRReadData := CSRModule.io.ReadData
  LSUModule.io.CSRMretTarget := CSRModule.io.MretTarget
  LSUModule.io.CSRWriteEnableGate := CommitUnitModule.io.CSRWriteEnableGate
  CSRModule.io.TrapRequest := CommitUnitModule.io.CSRTrapRequest
  CSRModule.io.TrapPC := CommitUnitModule.io.CSRTrapPC
  CSRModule.io.TrapCause := CommitUnitModule.io.CSRTrapCause
  CSRModule.io.TrapTval := CommitUnitModule.io.CSRTrapTval
  CSRModule.io.MretRequest := CommitUnitModule.io.CSRMretRequest

  CommitUnitModule.io.EXURedirectValid := EXUModule.io.EXURedirectValid
  CommitUnitModule.io.EXURedirectTarget := EXUModule.io.EXURedirectTarget
  CommitUnitModule.io.EXUFenceI := EXUModule.io.EXUFenceI
  CommitUnitModule.io.EXUReady := EXUModule.io.EXUReady
  CommitUnitModule.io.LSUTrapValid := LSUModule.io.LSUTrapValid
  CommitUnitModule.io.LSUTrapCause := LSUModule.io.LSUTrapCause
  CommitUnitModule.io.LSUTrapPC := LSUModule.io.LSUTrapPC
  CommitUnitModule.io.LSUTrapTval := LSUModule.io.LSUTrapTval
  CommitUnitModule.io.LSUMretValid := LSUModule.io.LSUMretValid
  CommitUnitModule.io.LSUBusy := LSUModule.io.LSUBusy
  CommitUnitModule.io.WBUValid := WBUModule.io.WBUValid
  CommitUnitModule.io.WBUNextPC := WBUModule.io.WBUNextPC
  CommitUnitModule.io.IRQPending := io.interrupt || io.UARTIRQ
  CommitUnitModule.io.IRQCause :=
    Mux(io.interrupt || io.UARTIRQ, 11.U(4.W), 0.U(4.W))
  CommitUnitModule.io.MstatusMIE := CSRModule.io.mstatus(3)
  CommitUnitModule.io.CSRTrapTarget := CSRModule.io.TrapTarget
  CommitUnitModule.io.CSRMretTarget := CSRModule.io.MretTarget

  AXIArbiterModule.io.IFUReadRequest <> ICacheModule.io.IFUReadRequest
  ICacheModule.io.IFUReadResponse <> AXIArbiterModule.io.IFUReadResponse
  AXIArbiterModule.io.LSUReadRequest <> LSUModule.io.LSUReadRequest
  LSUModule.io.LSUReadResponse <> AXIArbiterModule.io.LSUReadResponse
  AXIMasterModule.io.ReadRequest <> AXIArbiterModule.io.ReadRequest
  AXIArbiterModule.io.ReadResponse <> AXIMasterModule.io.ReadResponse
  AXIMasterModule.io.LSUWriteAddress <> LSUModule.io.LSUWriteAddress
  AXIMasterModule.io.LSUWriteData <> LSUModule.io.LSUWriteData
  LSUModule.io.LSUWriteResponse <> AXIMasterModule.io.LSUWriteResponse

  io.master.awvalid := AXIMasterModule.io.Master.awvalid
  io.master.awid := AXIMasterModule.io.Master.awid
  io.master.awaddr := AXIMasterModule.io.Master.awaddr
  io.master.awlen := AXIMasterModule.io.Master.awlen
  io.master.awsize := AXIMasterModule.io.Master.awsize
  io.master.awburst := AXIMasterModule.io.Master.awburst
  io.master.awlock := AXIMasterModule.io.Master.awlock
  io.master.awcache := AXIMasterModule.io.Master.awcache
  io.master.awprot := AXIMasterModule.io.Master.awprot
  io.master.awqos := AXIMasterModule.io.Master.awqos
  io.master.wvalid := AXIMasterModule.io.Master.wvalid
  io.master.wdata := AXIMasterModule.io.Master.wdata
  io.master.wstrb := AXIMasterModule.io.Master.wstrb
  io.master.wlast := AXIMasterModule.io.Master.wlast
  io.master.bready := AXIMasterModule.io.Master.bready
  io.master.arvalid := AXIMasterModule.io.Master.arvalid
  io.master.arid := AXIMasterModule.io.Master.arid
  io.master.araddr := AXIMasterModule.io.Master.araddr
  io.master.arlen := AXIMasterModule.io.Master.arlen
  io.master.arsize := AXIMasterModule.io.Master.arsize
  io.master.arburst := AXIMasterModule.io.Master.arburst
  io.master.arlock := AXIMasterModule.io.Master.arlock
  io.master.arcache := AXIMasterModule.io.Master.arcache
  io.master.arprot := AXIMasterModule.io.Master.arprot
  io.master.arqos := AXIMasterModule.io.Master.arqos
  io.master.rready := AXIMasterModule.io.Master.rready
  AXIMasterModule.io.Master.awready := io.master.awready
  AXIMasterModule.io.Master.wready := io.master.wready
  AXIMasterModule.io.Master.bvalid := io.master.bvalid
  AXIMasterModule.io.Master.bid := io.master.bid
  AXIMasterModule.io.Master.bresp := io.master.bresp
  AXIMasterModule.io.Master.arready := io.master.arready
  AXIMasterModule.io.Master.rvalid := io.master.rvalid
  AXIMasterModule.io.Master.rid := io.master.rid
  AXIMasterModule.io.Master.rdata := io.master.rdata
  AXIMasterModule.io.Master.rresp := io.master.rresp
  AXIMasterModule.io.Master.rlast := io.master.rlast

  io.slave.awready := false.B
  io.slave.wready := false.B
  io.slave.bvalid := false.B
  io.slave.bid := 0.U
  io.slave.bresp := 0.U
  io.slave.arready := false.B
  io.slave.rvalid := false.B
  io.slave.rid := 0.U
  io.slave.rdata := 0.U
  io.slave.rresp := 0.U
  io.slave.rlast := false.B

  io.trap.valid := WBUModule.io.SimulationHaltValid
  io.trap.PC := WBUModule.io.SimulationHaltPC

  val DebugCommitRegister = RegNext(WBUModule.io.WBUValid, false.B)
  val DebugProgramCounterRegister = RegInit(0.U(32.W))
  val DebugNextProgramCounterRegister = RegInit(0.U(32.W))
  val DebugInstructionRegister = RegInit(0.U(32.W))
  when(WBUModule.io.WBUValid) {
    DebugProgramCounterRegister := WBUModule.io.in.bits.ProgramCounter
    DebugNextProgramCounterRegister := WBUModule.io.in.bits.NextPC
    DebugInstructionRegister := WBUModule.io.in.bits.instruction
  }
  val ArchitecturalProgramCounterRegister =
    RegInit(0x30000000.U(32.W))
  when(WBUModule.io.WBUValid) {
    ArchitecturalProgramCounterRegister := WBUModule.io.in.bits.NextPC
  }
  when(CommitUnitModule.io.TrapCommit) {
    ArchitecturalProgramCounterRegister := CSRModule.io.TrapTarget
  }
  val DebugTrapValidRegister =
    RegNext(CommitUnitModule.io.TrapCommit, false.B)
  val DebugTrapProgramCounterRegister = RegInit(0.U(32.W))
  val DebugTrapTargetRegister = RegInit(0.U(32.W))
  val DebugTrapCauseRegister = RegInit(0.U(32.W))
  val DebugTrapTvalRegister = RegInit(0.U(32.W))
  when(CommitUnitModule.io.TrapCommit) {
    DebugTrapProgramCounterRegister := CommitUnitModule.io.TrapPC
    DebugTrapTargetRegister := CSRModule.io.TrapTarget
    DebugTrapCauseRegister := CommitUnitModule.io.TrapCause
    DebugTrapTvalRegister := CommitUnitModule.io.TrapTval
  }
  io.debug.GPRRdata := GPRModule.io.DebugReadData
  io.debug.GPRWen := WBUModule.io.GPRWriteEnable
  io.debug.GPRWaddr := WBUModule.io.GPRWriteAddress
  io.debug.PC := DebugProgramCounterRegister
  io.debug.NextPC := DebugNextProgramCounterRegister
  io.debug.ArchPC := ArchitecturalProgramCounterRegister
  io.debug.instructions := DebugInstructionRegister
  io.debug.MTraceValid := false.B
  io.debug.MTracePC := 0.U
  io.debug.MTraceWen := false.B
  io.debug.MTraceAddress := 0.U
  io.debug.MTraceWdata := 0.U
  io.debug.MTraceRdata := 0.U
  io.debug.MTraceWidth := 0.U
  io.debug.AccessFault :=
    LSUModule.io.LSUTrapValid &&
      (LSUModule.io.LSUTrapCause === 5.U || LSUModule.io.LSUTrapCause === 7.U)
  io.debug.AccessFaultPC := LSUModule.io.LSUTrapPC
  io.debug.AccessFaultResponse := 0.U
  io.debug.commit := DebugCommitRegister
  io.debug.TrapValid := DebugTrapValidRegister
  io.debug.TrapPC := DebugTrapProgramCounterRegister
  io.debug.TrapTarget := DebugTrapTargetRegister
  io.debug.TrapCause := DebugTrapCauseRegister
  io.debug.TrapTval := DebugTrapTvalRegister
  io.debug.CSRMstatus := CSRModule.io.mstatus
  io.debug.CSRMtvec := CSRModule.io.mtvec
  io.debug.CSRMepc := CSRModule.io.mepc
  io.debug.CSRMcause := CSRModule.io.mcause
  io.debug.TrapMstatus := CSRModule.io.mstatus
  io.debug.TrapMtvec := CSRModule.io.mtvec
  io.debug.TrapMepc := CSRModule.io.mepc
  io.debug.TrapMcause := CSRModule.io.mcause
  io.perf := 0.U.asTypeOf(new PerfIO)
}
