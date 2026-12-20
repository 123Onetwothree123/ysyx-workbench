package RISCV
import chisel3._
import chisel3.util._
class LSUIO(EnablePerf: Boolean = true) extends Bundle {
  val in = Flipped(Decoupled(new EXUMessage))
  val out = Decoupled(new LSUMessage)
  val LSUReadRequest = Decoupled(new AXIReadRequest)
  val LSUReadResponse = Flipped(Decoupled(new AXIReadResponse))
  val LSUWriteAddress = Decoupled(new AXIWriteAddress)
  val LSUWriteData = Decoupled(new AXIWriteData)
  val LSUWriteResponse = Flipped(Decoupled(new AXIWriteResponse))
  val CSRAddress = Output(UInt(12.W))
  val CSRWriteEnable = Output(Bool())
  val CSRWriteData = Output(UInt(32.W))
  val CSRReadData = Input(UInt(32.W))
  val CSRMretTarget = Input(UInt(32.W))
  val CSRWriteEnableGate = Input(Bool())
  val LSUTrapValid = Output(Bool())
  val LSUTrapCause = Output(UInt(32.W))
  val LSUTrapPC = Output(UInt(32.W))
  val LSUTrapTval = Output(UInt(32.W))
  val LSUTrapCSR = if (EnablePerf) Some(Output(Bool())) else None
  val LSUMretValid = Output(Bool())
  val LSUBusy = Output(Bool())
  val PerfLoad = if (EnablePerf) Some(Output(Bool())) else None
  val PerfStore = if (EnablePerf) Some(Output(Bool())) else None
  val PerfLoadActive = if (EnablePerf) Some(Output(Bool())) else None
  val PerfStoreActive = if (EnablePerf) Some(Output(Bool())) else None
  val PerfStallReadAR = if (EnablePerf) Some(Output(Bool())) else None
  val PerfStallReadR = if (EnablePerf) Some(Output(Bool())) else None
  val PerfStallWriteB = if (EnablePerf) Some(Output(Bool())) else None
}
object LSUState extends ChiselEnum {
  val idle, ReadRequest, ReadResponse, WriteAddress, WriteData, WriteResponse,
      MemoryOutput, MretOutput, TrapOutput = Value
}
class LSU(val EnablePerf: Boolean = true) extends Module {
  val io = IO(new LSUIO(EnablePerf))
  val InstructionMessageRegister = Reg(chiselTypeOf(io.in.bits))
  val InstructionValidRegister = RegInit(false.B)
  val StateRegister = RegInit(LSUState.idle)
  val ReadDataRegister = Reg(UInt(32.W))
  val AccessFaultResponseRegister = RegInit(0.U(2.W))
  val MemoryAccessFaultRegister = RegInit(false.B)
  val InputNeedsCapture =
    io.in.bits.ExceptionValid || io.in.bits.IsMret || io.in.bits.MemoryValid
  val DirectPathValid =
    io.in.valid && !InstructionValidRegister && !InputNeedsCapture
  val MemoryAccessFormatterModule = Module(new MemoryAccessFormatter)
  MemoryAccessFormatterModule.io.Address := InstructionMessageRegister.ALUResult
  MemoryAccessFormatterModule.io.MemoryWidth := InstructionMessageRegister.MemoryWidth
  MemoryAccessFormatterModule.io.StoreData := InstructionMessageRegister.StoreData
  MemoryAccessFormatterModule.io.ReadData := ReadDataRegister
  MemoryAccessFormatterModule.io.LoadSigned := InstructionMessageRegister.LoadSigned
  val AccessSize =
    MuxLookup(InstructionMessageRegister.MemoryWidth, AXISize.word)(
      Seq(
        MemoryWidth.byte -> AXISize.byte,
        MemoryWidth.halfword -> AXISize.half,
        MemoryWidth.word -> AXISize.word
      )
    )
  io.in.ready := !InstructionValidRegister && (InputNeedsCapture || io.out.ready)
  val InputHandshake = io.in.valid && io.in.ready
  val CaptureInstruction = InputHandshake && InputNeedsCapture
  io.LSUReadRequest.valid := StateRegister === LSUState.ReadRequest
  io.LSUReadRequest.bits := 0.U.asTypeOf(new AXIReadRequest)
  io.LSUReadRequest.bits.address := InstructionMessageRegister.ALUResult
  io.LSUReadRequest.bits.length := 0.U
  io.LSUReadRequest.bits.size := AccessSize
  io.LSUReadRequest.bits.burst := AXIBurst.increment
  io.LSUReadResponse.ready := StateRegister === LSUState.ReadResponse
  io.LSUWriteAddress.valid := StateRegister === LSUState.WriteAddress
  io.LSUWriteAddress.bits := 0.U.asTypeOf(new AXIWriteAddress)
  io.LSUWriteAddress.bits.address := InstructionMessageRegister.ALUResult
  io.LSUWriteAddress.bits.length := 0.U
  io.LSUWriteAddress.bits.size := AccessSize
  io.LSUWriteAddress.bits.burst := AXIBurst.increment
  io.LSUWriteData.valid := StateRegister === LSUState.WriteData
  io.LSUWriteData.bits := 0.U.asTypeOf(new AXIWriteData)
  io.LSUWriteData.bits.data := MemoryAccessFormatterModule.io.WriteData
  io.LSUWriteData.bits.strobe := MemoryAccessFormatterModule.io.WriteStrobe
  io.LSUWriteData.bits.last := true.B
  io.LSUWriteResponse.ready := StateRegister === LSUState.WriteResponse
  val MemoryOutputState = StateRegister === LSUState.MemoryOutput
  val MretOutputState = StateRegister === LSUState.MretOutput
  val TrapOutputState = StateRegister === LSUState.TrapOutput
  io.out.valid := DirectPathValid || MemoryOutputState || MretOutputState
  val DirectWritebackData =
    MuxLookup(io.in.bits.WritebackSelect, io.in.bits.ALUResult)(
      Seq(
        WritebackSelect.ALUResult -> io.in.bits.ALUResult,
        WritebackSelect.LoadData -> 0.U(32.W),
        WritebackSelect.CSRReadData -> Mux(io.in.bits.IsCSR, io.CSRReadData, 0.U(32.W))
      )
    )
  val DirectOutput = Wire(new LSUMessage)
  DirectOutput.ProgramCounter := io.in.bits.ProgramCounter
  DirectOutput.instruction := io.in.bits.instruction
  DirectOutput.Rd := io.in.bits.Rd
  DirectOutput.RegisterWrite := io.in.bits.RegisterWrite
  DirectOutput.WritebackData := DirectWritebackData
  DirectOutput.NextPC := io.in.bits.NextPC
  DirectOutput.ExceptionValid := io.in.bits.ExceptionValid
  DirectOutput.ExceptionCause := io.in.bits.ExceptionCause
  DirectOutput.AccessFaultResponse := io.in.bits.AccessFaultResponse
  val HeldWritebackData =
    Mux(
      MemoryOutputState && !InstructionMessageRegister.MemoryWrite,
      MemoryAccessFormatterModule.io.LoadData,
      InstructionMessageRegister.ALUResult
    )
  val HeldOutput = Wire(new LSUMessage)
  HeldOutput.ProgramCounter := InstructionMessageRegister.ProgramCounter
  HeldOutput.instruction := InstructionMessageRegister.instruction
  HeldOutput.Rd := InstructionMessageRegister.Rd
  HeldOutput.RegisterWrite := InstructionMessageRegister.RegisterWrite
  HeldOutput.WritebackData := HeldWritebackData
  HeldOutput.NextPC := Mux(
    MretOutputState,
    io.CSRMretTarget,
    InstructionMessageRegister.NextPC
  )
  HeldOutput.ExceptionValid := false.B
  HeldOutput.ExceptionCause := 0.U(4.W)
  HeldOutput.AccessFaultResponse := AccessFaultResponseRegister
  io.out.bits := Mux(InstructionValidRegister, HeldOutput, DirectOutput)
  io.CSRAddress := io.in.bits.CSRAddress
  io.CSRWriteData := MuxLookup(io.in.bits.CSROperation, 0.U(32.W))(
    Seq(
      CSROperation.ReadWrite -> io.in.bits.CSRSourceData,
      CSROperation.ReadSet -> (io.CSRReadData | io.in.bits.CSRSourceData),
      CSROperation.ReadClear -> (io.CSRReadData & ~io.in.bits.CSRSourceData)
    )
  )
  io.CSRWriteEnable := DirectPathValid && io.out.ready &&
    io.in.bits.IsCSR && io.in.bits.CSRWriteEnable &&
    !io.in.bits.ExceptionValid && io.CSRWriteEnableGate
  io.LSUTrapValid := TrapOutputState
  io.LSUTrapCause := Mux(
    MemoryAccessFaultRegister,
    Mux(InstructionMessageRegister.MemoryWrite, 7.U(32.W), 5.U(32.W)),
    Cat(0.U(28.W), InstructionMessageRegister.ExceptionCause)
  )
  io.LSUTrapPC := InstructionMessageRegister.ProgramCounter
  io.LSUTrapTval := Mux(
    MemoryAccessFaultRegister,
    InstructionMessageRegister.ALUResult,
    InstructionMessageRegister.TrapTval
  )
  io.LSUMretValid := MretOutputState && io.out.valid && io.out.ready
  val InputMemoryInstruction =
    io.in.valid && !InstructionValidRegister && !io.in.bits.ExceptionValid &&
      io.in.bits.MemoryValid
  io.LSUBusy := InputMemoryInstruction ||
    (InstructionValidRegister && InstructionMessageRegister.MemoryValid)
  if (EnablePerf) {
    val PerfMemoryActive = InstructionValidRegister &&
      InstructionMessageRegister.MemoryValid &&
      StateRegister =/= LSUState.idle
    val IsCSRInstruction =
      InstructionMessageRegister.instruction(6, 0) === "b1110011".U &&
        InstructionMessageRegister.instruction(13, 12) =/= 0.U(2.W)
    io.LSUTrapCSR.get := IsCSRInstruction
    io.PerfLoad.get :=
      StateRegister === LSUState.ReadResponse && io.LSUReadResponse.valid
    io.PerfStore.get :=
      StateRegister === LSUState.WriteResponse && io.LSUWriteResponse.valid
    io.PerfLoadActive.get :=
      PerfMemoryActive && !InstructionMessageRegister.MemoryWrite
    io.PerfStoreActive.get :=
      PerfMemoryActive && InstructionMessageRegister.MemoryWrite
    io.PerfStallReadAR.get := StateRegister === LSUState.ReadRequest
    io.PerfStallReadR.get := StateRegister === LSUState.ReadResponse
    io.PerfStallWriteB.get := StateRegister === LSUState.WriteResponse
  }
  when(CaptureInstruction) {
    InstructionMessageRegister := io.in.bits
    InstructionValidRegister := true.B
    ReadDataRegister := 0.U(32.W)
    AccessFaultResponseRegister := 0.U(2.W)
    MemoryAccessFaultRegister := false.B
    StateRegister := Mux(
      io.in.bits.ExceptionValid,
      LSUState.TrapOutput,
      Mux(
        io.in.bits.IsMret,
        LSUState.MretOutput,
        Mux(
          io.in.bits.MemoryValid,
          Mux(
            io.in.bits.MemoryWrite,
            LSUState.WriteAddress,
            LSUState.ReadRequest
          ),
          LSUState.idle
        )
      )
    )
  }.otherwise {
    when(StateRegister === LSUState.ReadRequest) {
      when(io.LSUReadRequest.valid && io.LSUReadRequest.ready) {
        StateRegister := LSUState.ReadResponse
      }
    }.elsewhen(StateRegister === LSUState.ReadResponse) {
      when(io.LSUReadResponse.valid) {
        ReadDataRegister := io.LSUReadResponse.bits.data
        AccessFaultResponseRegister := io.LSUReadResponse.bits.response
        MemoryAccessFaultRegister :=
          io.LSUReadResponse.bits.response =/= AXIResponse.okay
        StateRegister := Mux(
          io.LSUReadResponse.bits.response =/= AXIResponse.okay,
          LSUState.TrapOutput,
          LSUState.MemoryOutput
        )
      }
    }.elsewhen(StateRegister === LSUState.WriteAddress) {
      when(io.LSUWriteAddress.valid && io.LSUWriteAddress.ready) {
        StateRegister := LSUState.WriteData
      }
    }.elsewhen(StateRegister === LSUState.WriteData) {
      when(io.LSUWriteData.valid && io.LSUWriteData.ready) {
        StateRegister := LSUState.WriteResponse
      }
    }.elsewhen(StateRegister === LSUState.WriteResponse) {
      when(io.LSUWriteResponse.valid) {
        AccessFaultResponseRegister := io.LSUWriteResponse.bits.response
        MemoryAccessFaultRegister :=
          io.LSUWriteResponse.bits.response =/= AXIResponse.okay
        StateRegister := Mux(
          io.LSUWriteResponse.bits.response =/= AXIResponse.okay,
          LSUState.TrapOutput,
          LSUState.MemoryOutput
        )
      }
    }.elsewhen(
      StateRegister === LSUState.MemoryOutput ||
        StateRegister === LSUState.MretOutput
    ) {
      when(io.out.valid && io.out.ready) {
        InstructionValidRegister := false.B
        StateRegister := LSUState.idle
      }
    }.elsewhen(StateRegister === LSUState.TrapOutput) {
      InstructionValidRegister := false.B
      StateRegister := LSUState.idle
    }
  }
}
