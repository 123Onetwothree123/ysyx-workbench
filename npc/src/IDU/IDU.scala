package RISCV
import chisel3._
import chisel3.util._
import opcode._
class IDUIO extends Bundle {
  val in = Flipped(Decoupled(new IFUMessage))
  val out = Decoupled(new IDUMessage)
  val stall = Input(Bool()) // 我是真的不知道该怎么去设计，这个是留给load-use和CSR RAW阻塞的
  // GPR
  val ReadAddress1 = Output(UInt(5.W))
  val ReadAddress2 = Output(UInt(5.W))
  val ReadData1 = Input(UInt(32.W))
  val ReadData2 = Input(UInt(32.W))
}
class IDU extends Module {
  val io = IO(new IDUIO)
  val instruction = io.in.bits.instruction
  val OpcodeField = instruction(6, 0)
  val funct3 = instruction(14, 12)
  val funct7 = instruction(31, 25)
  val rs1 = instruction(19, 15)
  val rs2 = instruction(24, 20)
  val rd = instruction(11, 7)
  val CSRAddress = instruction(31, 20)
  val ControlDecoderModule = Module(new ControlDecoder)
  ControlDecoderModule.io.OpcodeField := OpcodeField
  ControlDecoderModule.io.funct3 := funct3
  ControlDecoderModule.io.funct7 := funct7
  val ImmediateGeneratorModule = Module(new ImmediateGenerator)
  ImmediateGeneratorModule.io.Instruction := instruction
  val UsesRs1 =
    (OpcodeField === OPCODE_Register) ||
      (OpcodeField === OPCODE_Immediate) ||
      (OpcodeField === OPCODE_Immediate_LOAD) ||
      (OpcodeField === OPCODE_Store) ||
      (OpcodeField === OPCODE_Branch) ||
      (OpcodeField === OPCODE_Immediate_jalr) ||
      (ControlDecoderModule.io.IsCSR && !ControlDecoderModule.io.CSRImmediate)
  val UsesRs2 =
    (OpcodeField === OPCODE_Register) ||
      (OpcodeField === OPCODE_Store) ||
      (OpcodeField === OPCODE_Branch)
  io.ReadAddress1 := Mux(UsesRs1, rs1, 0.U(5.W))
  io.ReadAddress2 := Mux(UsesRs2, rs2, 0.U(5.W))
  // 之前为了简单设计（完整设计我现在是真的设计不来了，而且现在要严格控制面积了，我是一点办法都没有）
  // SystemTable目前把funct3=000默认是直接当成是非法的指令（我要修就得重来），所以这里直接写死完整的指令
  val IsEcallInstruction = instruction === "h00000073".U
  val IsEbreakInstruction = instruction === "h00100073".U
  val IsMretInstruction = instruction === "h30200073".U
  val CSRAddressValid =
    (CSRAddress === CSRAddressMap.mstatus) ||
      (CSRAddress === CSRAddressMap.mtvec) ||
      (CSRAddress === CSRAddressMap.mepc) ||
      (CSRAddress === CSRAddressMap.mcause) ||
      (CSRAddress === CSRAddressMap.mtval) ||
      (CSRAddress === CSRAddressMap.mcycle) ||
      (CSRAddress === CSRAddressMap.mcycleh) ||
      (CSRAddress === CSRAddressMap.mvendorid) ||
      (CSRAddress === CSRAddressMap.marchid)
  val CSRInstructionIllegal =
    ControlDecoderModule.io.IsCSR && !CSRAddressValid
  // 这是AI的防御代码建议，低位禁止11，因为现在并不做C扩展，超过16寄存器就报错
  // 但是问题是我NEMU是32寄存器啊，好像一开始就是32的，difftest也会报错啊
  // 之前为了解决difftest的问题，GPR就没管，就改成返回0，但是现在又这样
  // 真的是设计不出来了
  val CompressedInstructionIllegal =
    instruction(1, 0) =/= "b11".U
  val HighRegisterIllegal =
    (UsesRs1 && rs1(4)) ||
      (UsesRs2 && rs2(4)) ||
      (ControlDecoderModule.io.RegisterWrite && rd(4))
  val IsEcall = IsEcallInstruction
  val IsEbreak = IsEbreakInstruction
  val IsMret = IsMretInstruction
  val IllegalInstruction =
    (ControlDecoderModule.io.illegal &&
      !IsEcallInstruction && !IsEbreakInstruction && !IsMretInstruction) ||
      CSRInstructionIllegal ||
      CompressedInstructionIllegal ||
      HighRegisterIllegal
  val IFUException = io.in.bits.ExceptionValid
  val IFUExceptionCause = io.in.bits.ExceptionCause
  val IFUAccessFaultResponse = io.in.bits.AccessFaultResponse // AXI错误码
  val IsEcallValid = IsEcall && !IFUException
  val IsEbreakValid = IsEbreak && !IFUException
  val IsMretValid = IsMret && !IFUException && !IllegalInstruction
  val ExceptionTaken =
    IFUException || IllegalInstruction || IsEcallValid || IsEbreakValid
  val ExceptionCause = Mux(
    // IFU的时候就已经是异常了的话，就直接传下去
    IFUException,
    IFUExceptionCause,
    Mux(
      IsEcallValid,
      11.U(4.W),
      Mux(
        IsEbreakValid,
        3.U(4.W),
        Mux(IllegalInstruction, 2.U(4.W), 0.U(4.W))
      )
    )
  )
  val IsCSRImmediate =
    ControlDecoderModule.io.IsCSR && ControlDecoderModule.io.CSRImmediate
  val CSRImmediateValue = Cat(0.U(27.W), rs1)
  io.out.valid := io.in.valid && !io.stall
  // 下面这行是AI写的，如果stall=1，就输出valid=0，输入ready=0，上游StageConnect会保持当前的IFUMessage，下游看到气泡
  // out.bits即使valid=0也会被组合计算出来，但下游不会采样
  io.in.ready := io.out.ready && !io.stall
  io.out.bits.ProgramCounter := io.in.bits.ProgramCounter
  io.out.bits.instruction := instruction
  io.out.bits.Rs1 := Mux(
    UsesRs1 || IsCSRImmediate,
    rs1,
    0.U(5.W)
  )
  io.out.bits.Rs2 := Mux(UsesRs2, rs2, 0.U(5.W))
  io.out.bits.Rd := rd
  io.out.bits.Rs1Data := Mux(
    IsCSRImmediate,
    CSRImmediateValue,
    Mux(UsesRs1, io.ReadData1, 0.U(32.W))
  )
  io.out.bits.Rs2Data := Mux(UsesRs2, io.ReadData2, 0.U(32.W))
  io.out.bits.immediate := ImmediateGeneratorModule.io.Immediate
  // io.out.bits.X := Mux(ExceptionTaken, 0/false, ControlDecoderModule.io.X)
  // 如果ET激活了，就直接清零，防止指令控制开始跑，但是异常消息继续传递消息
  io.out.bits.ALUControl := Mux(
    ExceptionTaken,
    0.U(4.W),
    ControlDecoderModule.io.ALUControl
  )
  io.out.bits.ALUASelect := Mux(
    ExceptionTaken,
    0.U(2.W),
    ControlDecoderModule.io.ALUASelect
  )
  io.out.bits.ALUBSelect := Mux(
    ExceptionTaken,
    0.U(2.W),
    ControlDecoderModule.io.ALUBSelect
  )
  io.out.bits.BranchControl := Mux(
    ExceptionTaken,
    0.U(3.W),
    ControlDecoderModule.io.BranchControl
  )
  io.out.bits.IsBranch := Mux(
    ExceptionTaken,
    false.B,
    ControlDecoderModule.io.IsBranch
  )
  io.out.bits.IsJal := Mux(
    ExceptionTaken,
    false.B,
    ControlDecoderModule.io.IsJal
  )
  io.out.bits.IsJalr := Mux(
    ExceptionTaken,
    false.B,
    ControlDecoderModule.io.IsJalr
  )
  io.out.bits.MemoryValid := Mux(
    ExceptionTaken,
    false.B,
    ControlDecoderModule.io.MemoryValid
  )
  io.out.bits.MemoryWrite := Mux(
    ExceptionTaken,
    false.B,
    ControlDecoderModule.io.MemoryWrite
  )
  io.out.bits.MemoryWidth := Mux(
    ExceptionTaken,
    0.U(2.W),
    ControlDecoderModule.io.MemoryWidth
  )
  io.out.bits.LoadSigned := Mux(
    ExceptionTaken,
    false.B,
    ControlDecoderModule.io.LoadSigned
  )
  io.out.bits.RegisterWrite := Mux(
    ExceptionTaken,
    false.B,
    ControlDecoderModule.io.RegisterWrite
  )
  io.out.bits.WritebackSelect := Mux(
    ExceptionTaken,
    0.U(2.W),
    ControlDecoderModule.io.WritebackSelect
  )
  io.out.bits.IsCSR := Mux(
    ExceptionTaken,
    false.B,
    ControlDecoderModule.io.IsCSR
  )
  io.out.bits.CSROperation := Mux(
    ExceptionTaken,
    0.U(2.W),
    ControlDecoderModule.io.CSROperation
  )
  io.out.bits.CSRImmediate := Mux(
    ExceptionTaken,
    false.B,
    ControlDecoderModule.io.CSRImmediate
  )
  io.out.bits.CSRAddress := CSRAddress
  io.out.bits.IsEcall := IsEcallValid
  io.out.bits.IsEbreak := IsEbreakValid
  io.out.bits.IsMret := IsMretValid
  io.out.bits.IsFence := Mux(
    ExceptionTaken,
    false.B,
    ControlDecoderModule.io.IsFence
  )
  io.out.bits.IsFenceI := Mux(
    ExceptionTaken,
    false.B,
    ControlDecoderModule.io.IsFenceI
  )
  io.out.bits.ExceptionValid := ExceptionTaken
  io.out.bits.ExceptionCause := ExceptionCause
  io.out.bits.AccessFaultResponse := Mux(
    IFUException,
    IFUAccessFaultResponse,
    0.U(2.W)
  )
}
