package RISCV
import chisel3._
class EXUMessage extends Bundle {
  val ProgramCounter = UInt(32.W)
  val instruction = UInt(32.W)
  val Rd = UInt(5.W)
  val RegisterWrite = Bool()
  val WritebackSelect = UInt(2.W)
  val ALUResult = UInt(32.W)
  val CSRReadData = UInt(32.W)//得WritebackSelect=CSR
  val NextPC = UInt(32.W)
  val MemoryValid = Bool()
  val MemoryWrite = Bool()
  val MemoryWidth = UInt(2.W)
  val LoadSigned = Bool()
  val StoreData = UInt(32.W)
  val ExceptionValid = Bool()
  val ExceptionCause = UInt(4.W)
  val AccessFaultResponse = UInt(2.W)
}
