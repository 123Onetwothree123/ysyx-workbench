package RISCV
import chisel3._
import chisel3.util._
class EXUIO(EnablePerf: Boolean = true) extends Bundle {
  val in = Flipped(Decoupled(new IDUMessage))
  val out = Decoupled(new EXUMessage)
  val EXMEMValid = Input(Bool())
  val EXMEMRd = Input(UInt(4.W))
  val EXMEMRegisterWrite = Input(Bool())
  val EXMEMForwardData = Input(UInt(32.W))
  val MEMWBValid = Input(Bool())
  val MEMWBRd = Input(UInt(4.W))
  val MEMWBRegisterWrite = Input(Bool())
  val MEMWBForwardData = Input(UInt(32.W))
  val LSUBusy = Input(Bool())
  val EXURedirectValid = Output(Bool())
  val EXURedirectTarget = Output(UInt(32.W))
  val EXUFenceI = Output(Bool())
  val EXUReady = Output(Bool())
  val PerfBranchTaken = if (EnablePerf) Some(Output(Bool())) else None
}
class EXU(val EnablePerf: Boolean = true) extends Module {
  val io = IO(new EXUIO(EnablePerf))
  val ForwardingUnitModule = Module(new ForwardingUnit)
  ForwardingUnitModule.io.Rs1 := io.in.bits.Rs1
  ForwardingUnitModule.io.Rs2 := io.in.bits.Rs2
  ForwardingUnitModule.io.Rs1Data := io.in.bits.Rs1Data
  ForwardingUnitModule.io.Rs2Data := io.in.bits.Rs2Data
  ForwardingUnitModule.io.CSRImmediate := io.in.bits.CSRImmediate
  ForwardingUnitModule.io.EXMEMValid := io.EXMEMValid
  ForwardingUnitModule.io.EXMEMRd := io.EXMEMRd
  ForwardingUnitModule.io.EXMEMRegisterWrite := io.EXMEMRegisterWrite
  ForwardingUnitModule.io.EXMEMForwardData := io.EXMEMForwardData
  ForwardingUnitModule.io.MEMWBValid := io.MEMWBValid
  ForwardingUnitModule.io.MEMWBRd := io.MEMWBRd
  ForwardingUnitModule.io.MEMWBRegisterWrite := io.MEMWBRegisterWrite
  ForwardingUnitModule.io.MEMWBForwardData := io.MEMWBForwardData
  val ForwardedRs1 = ForwardingUnitModule.io.Rs1ForwardData
  val ForwardedRs2 = ForwardingUnitModule.io.Rs2ForwardData
  val ALUOperandA = Mux(
    io.in.bits.ALUASelect === ALUASelect.ProgramCounter,
    io.in.bits.ProgramCounter,
    Mux(
      io.in.bits.ALUASelect === ALUASelect.zero,
      0.U(32.W),
      ForwardedRs1
    )
  )
  val ALUOperandB = Mux(
    io.in.bits.ALUBSelect === ALUBSelect.immediate,
    io.in.bits.immediate,
    ForwardedRs2
  )
  val ALUModule = Module(new ALU)
  ALUModule.io.ALUControl := io.in.bits.ALUControl
  ALUModule.io.OperandA := ALUOperandA
  ALUModule.io.OperandB := ALUOperandB
  val ALUResultRaw = ALUModule.io.Result
  val BranchComparatorModule = Module(new BranchComparator)
  BranchComparatorModule.io.BranchControl := io.in.bits.BranchControl
  BranchComparatorModule.io.OperandA := ForwardedRs1
  BranchComparatorModule.io.OperandB := ForwardedRs2
  val BranchTaken = io.in.bits.IsBranch && BranchComparatorModule.io.BranchTaken
  val ProgramCounterPlusFour = (io.in.bits.ProgramCounter + 4.U)(31, 0)
  // 不复用ALU的结果，单独算一遍，防止出现依赖IDU的JALR的ALU控制码
  val ControlFlowTarget =
    Mux(
      io.in.bits.IsJalr,
      Cat(ALUResultRaw(31, 1), 0.U(1.W)),
      ALUResultRaw
    )
  val ControlFlowCandidate =
    BranchTaken || io.in.bits.IsJal || io.in.bits.IsJalr
  val InputExceptionValid = io.in.bits.ExceptionValid
  val ControlFlowMisaligned =
    !InputExceptionValid && ControlFlowCandidate &&
      ControlFlowTarget(1, 0) =/= 0.U(2.W)
  // 先标记一下halfword的时候地址bit0必须为0，word地址低两位必须为00，byte不检查，永远对齐
  val MemoryMisalignedCondition =
    (io.in.bits.MemoryWidth === MemoryWidth.halfword && ALUResultRaw(0)) ||
      (io.in.bits.MemoryWidth === MemoryWidth.word &&
        ALUResultRaw(1, 0) =/= 0.U(2.W))
  val LoadMisaligned =
    !InputExceptionValid && io.in.bits.MemoryValid && !io.in.bits.MemoryWrite &&
      MemoryMisalignedCondition
  val StoreMisaligned =
    !InputExceptionValid && io.in.bits.MemoryValid && io.in.bits.MemoryWrite &&
      MemoryMisalignedCondition
  val EXUExceptionValid =
    ControlFlowMisaligned || LoadMisaligned || StoreMisaligned
  // EXU自己产生的异常合并
  val EXUExceptionCause = Mux(
    ControlFlowMisaligned,
    0.U(4.W),
    Mux(
      LoadMisaligned,
      4.U(4.W),
      Mux(StoreMisaligned, 6.U(4.W), 0.U(4.W))
    )
  )
  val ExceptionValid = InputExceptionValid || EXUExceptionValid
  // 优先报错用上游的IFU和IDU的
  val ExceptionCause = Mux(
    InputExceptionValid,
    io.in.bits.ExceptionCause,
    EXUExceptionCause
  )
  val TrapTval = Mux(
    !ExceptionValid,
    0.U(32.W),
    Mux(
      ControlFlowMisaligned,
      ControlFlowTarget,
      Mux(
        ExceptionCause === 0.U(4.W) || ExceptionCause === 1.U(4.W),
        io.in.bits.ProgramCounter,
        Mux(
          ExceptionCause === 2.U(4.W),
          io.in.bits.instruction,
          Mux(
            ExceptionCause === 4.U(4.W) || ExceptionCause === 6.U(4.W),
            ALUResultRaw,
            0.U(32.W)
          )
        )
      )
    )
  )
  val NextPC =
    Mux(ControlFlowCandidate, ControlFlowTarget, ProgramCounterPlusFour)
  val WritebackResult =
    Mux(io.in.bits.IsJal || io.in.bits.IsJalr, ProgramCounterPlusFour, ALUResultRaw)
  val ControlFlowRedirect =
    ControlFlowCandidate && !ControlFlowMisaligned &&
      ControlFlowTarget =/= ProgramCounterPlusFour
  val FenceIEvent =
    io.in.valid && io.in.bits.IsFenceI && !ExceptionValid
  val FenceIWait =
    io.in.valid && io.in.bits.IsFenceI && !ExceptionValid && io.LSUBusy
  val OutputValid = io.in.valid && !FenceIWait
  io.out.valid := OutputValid
  io.in.ready := io.out.ready && !FenceIWait
  io.out.bits.ProgramCounter := io.in.bits.ProgramCounter
  io.out.bits.instruction := io.in.bits.instruction
  io.out.bits.Rd := io.in.bits.Rd
  io.out.bits.RegisterWrite := io.in.bits.RegisterWrite && !ExceptionValid
  io.out.bits.WritebackSelect := Mux(
    ExceptionValid,
    0.U(2.W),
    io.in.bits.WritebackSelect
  )
  io.out.bits.ALUResult := WritebackResult
  io.out.bits.IsCSR := io.in.bits.IsCSR && !ExceptionValid
  io.out.bits.CSRAddress := io.in.bits.CSRAddress
  io.out.bits.CSROperation := Mux(
    ExceptionValid,
    0.U(2.W),
    io.in.bits.CSROperation
  )
  io.out.bits.CSRSourceData := Mux(
    io.in.bits.CSRImmediate,
    io.in.bits.Rs1Data,
    ForwardedRs1
  )
  val CSRSourceNonZero = Mux(
    io.in.bits.CSRImmediate,
    io.in.bits.Rs1Data =/= 0.U,
    io.in.bits.Rs1 =/= 0.U
  )
  io.out.bits.CSRWriteEnable :=
    io.in.bits.IsCSR && !ExceptionValid &&
      (io.in.bits.CSROperation === CSROperation.ReadWrite ||
        CSRSourceNonZero)
  io.out.bits.IsMret := io.in.bits.IsMret && !ExceptionValid
  io.out.bits.NextPC := NextPC
  io.out.bits.MemoryValid := io.in.bits.MemoryValid && !ExceptionValid
  io.out.bits.MemoryWrite :=
    io.in.bits.MemoryValid && io.in.bits.MemoryWrite && !ExceptionValid
  io.out.bits.MemoryWidth := Mux(
    ExceptionValid,
    0.U(2.W),
    io.in.bits.MemoryWidth
  )
  io.out.bits.LoadSigned := io.in.bits.LoadSigned && !ExceptionValid
  io.out.bits.StoreData := ForwardedRs2
  io.out.bits.ExceptionValid := ExceptionValid
  io.out.bits.ExceptionCause := ExceptionCause
  io.out.bits.TrapTval := TrapTval
  io.out.bits.AccessFaultResponse := io.in.bits.AccessFaultResponse
  io.EXURedirectValid :=
    OutputValid && !ExceptionValid && (ControlFlowRedirect || FenceIEvent)
  io.EXURedirectTarget := Mux(
    io.in.bits.IsFenceI,
    ProgramCounterPlusFour,
    ControlFlowTarget
  )
  io.EXUFenceI := OutputValid && FenceIEvent
  io.EXUReady := OutputValid && io.out.ready
  if (EnablePerf) {
    io.PerfBranchTaken.get := io.EXUReady && !ExceptionValid && BranchTaken
  }
}
