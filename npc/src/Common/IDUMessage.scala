package RISCV
import chisel3._
class IDUMessage extends Bundle {
  val ProgramCounter = UInt(32.W)
  val instruction = UInt(32.W)
  // 现在虽然分支命名为RV32E，但是很矛盾啊，不知道到底要不要做RV32I，而且difftest这边还是32寄存器，反正加1bit也不是什么太大的面积
  val Rs1 = UInt(5.W)
  val Rs2 = UInt(5.W)
  val Rd = UInt(5.W)
  val Rs1Data = UInt(32.W)
  val Rs2Data = UInt(32.W)
  val immediate = UInt(32.W) // 立即数
  val ALUControl = UInt(4.W)
  val ALUASelect = UInt(2.W)
  val ALUBSelect = UInt(2.W)
  val BranchControl = UInt(3.W)
  val IsBranch = Bool()
  // 这次本来想做成一体的，但是还是考虑到太复杂了，主要是两个设计的思路不一样
  // jal=pc+imm
  // jalr=(rs1+imm)& ~1
  val IsJal = Bool()
  val IsJalr = Bool()
  // load=valid激活，write不激活
  // store=两个都激活
  val MemoryValid = Bool()
  val MemoryWrite = Bool()
  val MemoryWidth = UInt(2.W)
  val LoadSigned = Bool() // 符号扩展
  val RegisterWrite = Bool() // 先标记一下，这是WB的写使能，是看看是否要写回GPR
  val WritebackSelect = UInt(2.W)
  val IsCSR = Bool()
  val CSROperation = UInt(2.W)
  val CSRAddress = UInt(12.W)
  val IsEcall = Bool()
  val IsEbreak = Bool()
  val IsMret = Bool()
  val IsFence = Bool()
  val IsFenceI = Bool()
  val ExceptionValid = Bool() // 现在的指令带异常
  val ExceptionCause = UInt(4.W)//异常的原因，不知道4bit够不够，不够的话后面就去加大吧
  val AccessFaultResponse = UInt(2.W)//AXI的RRESP BRESP
  val PredictedTaken = Bool()
  val PredictedTarget = UInt(32.W)
}
