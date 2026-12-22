package RISCV
import chisel3._
import chisel3.util._
class ForwardingUnitIO extends Bundle {
  val Rs1 = Input(UInt(4.W))
  val Rs2 = Input(UInt(4.W))
  val Rs1Data = Input(UInt(32.W))
  val Rs2Data = Input(UInt(32.W))
  // 看看指令是不是CSR立即数形式，
  // 激活的时候，Rs1和Rs1Data实际是zimm，不是寄存器号，就不能做rs1转发
  val CSRImmediate = Input(Bool())
  val EXMEMValid = Input(Bool())
  val EXMEMRd = Input(UInt(4.W))
  val EXMEMRegisterWrite = Input(Bool()) // EX和MEM的数据会不会写回GPR
  val EXMEMForwardData = Input(UInt(32.W)) // 是不是可以转发的结果数据
  val MEMWBValid = Input(Bool())
  val MEMWBRd = Input(UInt(4.W))
  val MEMWBRegisterWrite = Input(Bool())
  // 这接口是AI提的意见，MEM和WB阶段最终用于写回的数据，可能是ALUResult、LoadData、CSRReadData或PC+4
  val MEMWBForwardData = Input(UInt(32.W))
  // 给EXU用的
  val Rs1ForwardData = Output(UInt(32.W))
  val Rs2ForwardData = Output(UInt(32.W))
}
class ForwardingUnit extends Module {
  val io = IO(new ForwardingUnitIO)
  val EXMEMRs1Hit =
    io.EXMEMValid && io.EXMEMRegisterWrite && io.EXMEMRd =/= 0.U && io.EXMEMRd === io.Rs1 && !io.CSRImmediate
  val MEMWBRs1Hit =
    io.MEMWBValid && io.MEMWBRegisterWrite && io.MEMWBRd =/= 0.U && io.MEMWBRd === io.Rs1 && !io.CSRImmediate
  val EXMEMRs2Hit =
    io.EXMEMValid && io.EXMEMRegisterWrite && io.EXMEMRd =/= 0.U && io.EXMEMRd === io.Rs2
  val MEMWBRs2Hit =
    io.MEMWBValid && io.MEMWBRegisterWrite && io.MEMWBRd =/= 0.U && io.MEMWBRd === io.Rs2
  io.Rs1ForwardData := Mux(
    EXMEMRs1Hit,
    io.EXMEMForwardData,
    Mux(MEMWBRs1Hit, io.MEMWBForwardData, io.Rs1Data)
  )
  io.Rs2ForwardData := Mux(
    EXMEMRs2Hit,
    io.EXMEMForwardData,
    Mux(MEMWBRs2Hit, io.MEMWBForwardData, io.Rs2Data)
  )
}
