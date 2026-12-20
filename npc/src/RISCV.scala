package RISCV
import chisel3._
import chisel3.util._
class RISCV(val EnableDebug: Boolean = true, val EnablePerf: Boolean = true) extends Module {
  val io = IO(new RISCVIO(EnableDebug, EnablePerf))
  private val PerfEnabled = EnableDebug && EnablePerf
  val IFUModule = Module(new IFU)
  val IDUModule = Module(new IDU)
  val EXUModule = Module(new EXU(PerfEnabled))
  val LSUModule = Module(new LSU(PerfEnabled))
  val WBUModule = Module(new WBU)
  val GPRModule = Module(new GPR(EnableDebug))
  val CSRModule = Module(new CSR)
  val CommitUnitModule = Module(new CommitUnit(EnableDebug, PerfEnabled))
  val HazardUnitModule = Module(new HazardUnit(PerfEnabled))
  val ICacheModule = Module(new ICache(EnablePerf = PerfEnabled))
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
  if (EnableDebug) {
    GPRModule.io.DebugReadAddress.get := io.debug.get.GPRRaddr
  }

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
      LSUModule.io.in.bits.WritebackSelect === WritebackSelect.ALUResult
  EXUModule.io.EXMEMValid := EXMEMValid
  EXUModule.io.EXMEMRd := LSUModule.io.in.bits.Rd
  EXUModule.io.EXMEMRegisterWrite := LSUModule.io.in.bits.RegisterWrite
  EXUModule.io.EXMEMForwardData := LSUModule.io.in.bits.ALUResult

  EXUModule.io.MEMWBValid :=
    WBUModule.io.in.valid && !WBUModule.io.in.bits.ExceptionValid
  EXUModule.io.MEMWBRd := WBUModule.io.in.bits.Rd
  EXUModule.io.MEMWBRegisterWrite := WBUModule.io.in.bits.RegisterWrite
  EXUModule.io.MEMWBForwardData := WBUModule.io.in.bits.WritebackData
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

  if (EnableDebug) {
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
    when(CommitUnitModule.io.TrapCommit.get) {
      ArchitecturalProgramCounterRegister := CSRModule.io.TrapTarget
    }
    val DebugTrapValidRegister =
      RegNext(CommitUnitModule.io.TrapCommit.get, false.B)
    io.debug.get.GPRRdata := GPRModule.io.DebugReadData.get
    io.debug.get.GPRWen := WBUModule.io.GPRWriteEnable
    io.debug.get.GPRWaddr := WBUModule.io.GPRWriteAddress
    io.debug.get.PC := DebugProgramCounterRegister
    io.debug.get.NextPC := DebugNextProgramCounterRegister
    io.debug.get.ArchPC := ArchitecturalProgramCounterRegister
    io.debug.get.instructions := DebugInstructionRegister
    io.debug.get.MTraceValid := false.B
    io.debug.get.MTracePC := 0.U
    io.debug.get.MTraceWen := false.B
    io.debug.get.MTraceAddress := 0.U
    io.debug.get.MTraceWdata := 0.U
    io.debug.get.MTraceRdata := 0.U
    io.debug.get.MTraceWidth := 0.U
    io.debug.get.AccessFault :=
      LSUModule.io.LSUTrapValid &&
        (LSUModule.io.LSUTrapCause === 5.U || LSUModule.io.LSUTrapCause === 7.U)
    io.debug.get.AccessFaultPC := LSUModule.io.LSUTrapPC
    io.debug.get.AccessFaultResponse := 0.U
    io.debug.get.commit := DebugCommitRegister
    io.debug.get.TrapValid := DebugTrapValidRegister
    io.debug.get.TrapPC := CSRModule.io.mepc
    io.debug.get.TrapTarget := CSRModule.io.TrapTarget
    io.debug.get.TrapCause := CSRModule.io.mcause
    io.debug.get.TrapTval := CSRModule.io.mtval
    io.debug.get.CSRMstatus := CSRModule.io.mstatus
    io.debug.get.CSRMtvec := CSRModule.io.mtvec
    io.debug.get.CSRMepc := CSRModule.io.mepc
    io.debug.get.CSRMcause := CSRModule.io.mcause
    io.debug.get.TrapMstatus := CSRModule.io.mstatus
    io.debug.get.TrapMtvec := CSRModule.io.mtvec
    io.debug.get.TrapMepc := CSRModule.io.mepc
    io.debug.get.TrapMcause := CSRModule.io.mcause
    if (PerfEnabled) {
      val Perf = io.perf.get
      val ExuInput = EXUModule.io.in.bits
      val ExuOutput = EXUModule.io.out.bits
      val ExuCommit = EXUModule.io.EXUReady && !ExuOutput.ExceptionValid &&
        !CommitUnitModule.io.TrapCommit.get
      val ExuAluEligible = ExuCommit && !ExuInput.MemoryValid &&
        !ExuInput.IsCSR && !ExuInput.IsBranch && !ExuInput.IsJal &&
        !ExuInput.IsJalr && !ExuInput.IsEcall && !ExuInput.IsEbreak &&
        !ExuInput.IsMret && !ExuInput.IsFence && !ExuInput.IsFenceI
      Perf.exu_event_kind := Mux(
        !ExuCommit,
        0.U(3.W),
        Mux(
          ExuInput.MemoryValid,
          2.U(3.W),
          Mux(
            ExuInput.IsCSR,
            3.U(3.W),
            Mux(
              ExuInput.IsJal,
              5.U(3.W),
              Mux(
                ExuInput.IsJalr,
                6.U(3.W),
                Mux(
                  ExuInput.IsBranch,
                  4.U(3.W),
                  Mux(ExuAluEligible, 1.U(3.W), 0.U(3.W))
                )
              )
            )
          )
        )
      )
      val IllegalInst =
        CommitUnitModule.io.TrapCommit.get &&
          CommitUnitModule.io.TrapCause.get === 2.U(32.W)
      val IrqPending =
        (io.interrupt || io.UARTIRQ) && CSRModule.io.mstatus(3)
      Perf.ifu_fetch :=
        ICacheModule.io.ResponseValid && IFUModule.io.ResponseReady
      Perf.exu_done := EXUModule.io.EXUReady
      Perf.lsu_load := LSUModule.io.PerfLoad.get
      Perf.lsu_store := LSUModule.io.PerfStore.get
      Perf.ifu_stall_pipeline :=
        ICacheModule.io.ResponseValid && !IFUModule.io.ResponseReady
      Perf.ifu_stall_ar := ICacheModule.io.PerfRefillRequestActive.get
      Perf.ifu_stall_r := ICacheModule.io.PerfRefillResponseActive.get
      Perf.ifu_stall_idle := !IFUModule.io.FetchValid
      Perf.lsu_load_active := LSUModule.io.PerfLoadActive.get
      Perf.lsu_store_active := LSUModule.io.PerfStoreActive.get
      Perf.lsu_stall_read_ar := LSUModule.io.PerfStallReadAR.get
      Perf.lsu_stall_read_r := LSUModule.io.PerfStallReadR.get
      Perf.lsu_stall_write_b := LSUModule.io.PerfStallWriteB.get
      Perf.icache_hit := ICacheModule.io.PerfHit.get
      Perf.icache_miss := ICacheModule.io.PerfMiss.get
      Perf.idu_stall_raw := HazardUnitModule.io.IDUStallRaw.get
      Perf.idu_stall_raw_loaduse :=
        HazardUnitModule.io.IDUStallRawLoadUse.get
      Perf.branch_taken :=
        EXUModule.io.PerfBranchTaken.get && !CommitUnitModule.io.TrapCommit.get
      Perf.fence_op := EXUModule.io.EXUReady &&
        !CommitUnitModule.io.TrapCommit.get &&
        (ExuInput.IsFence || ExuInput.IsFenceI)
      Perf.system_op := EXUModule.io.EXUReady &&
        !CommitUnitModule.io.TrapCommit.get &&
        (ExuInput.IsEcall || ExuInput.IsEbreak || ExuInput.IsMret)
      Perf.icache_refill := ICacheModule.io.PerfRefillRequest.get
      Perf.external_irq := io.interrupt || io.UARTIRQ
      Perf.interrupt_taken := CommitUnitModule.io.PerfInterruptTaken.get
      Perf.csr_write := LSUModule.io.CSRWriteEnable
      Perf.redirect_branch := CommitUnitModule.io.PerfRedirectBranch.get
      Perf.redirect_fence_i :=
        CommitUnitModule.io.PerfRedirectFenceI.get
      Perf.redirect_trap := CommitUnitModule.io.PerfRedirectTrap.get
      Perf.redirect_mret := CommitUnitModule.io.PerfRedirectMret.get
      Perf.illegal_inst := IllegalInst
      Perf.axi_stall :=
        (io.master.arvalid && !io.master.arready) ||
          (io.master.awvalid && !io.master.awready) ||
          (io.master.rvalid && !io.master.rready) ||
          (io.master.wvalid && !io.master.wready) ||
          (io.master.bvalid && !io.master.bready)
      Perf.axi_error :=
        (io.master.rvalid && io.master.rready && io.master.rresp =/= 0.U) ||
          (io.master.bvalid && io.master.bready && io.master.bresp =/= 0.U)
      Perf.csr_illegal := IllegalInst && LSUModule.io.LSUTrapCSR.get
      Perf.icache_line_fill := ICacheModule.io.PerfLineFill.get
      Perf.irq_pending := IrqPending
      Perf.issue_occupancy := EXUModule.io.in.valid
      Perf.retire_occupancy := LSUModule.io.in.valid
    }
  }
}
