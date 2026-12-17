package RISCV
import chisel3._
class EXUMessage extends Bundle {
  val ProgramCounter = UInt(32.W)
  val instruction = UInt(32.W)
  val Rd = UInt(5.W)
  val RegisterWrite = Bool()
  val WritebackSelect = UInt(2.W)
  val ALUResult = UInt(32.W)
  // 所以现在应该要改成让CSR在MEM提交，EXU就不要分散责任了，就只把转发后的源操作数和写使能带下去
  // 所以可以让CSRReadData由MEM读CSR后填入LSUMessage？
  val IsCSR = Bool()
  val CSRAddress = UInt(12.W)
  val CSROperation = UInt(2.W)
  val CSRSourceData = UInt(32.W)
  val CSRWriteEnable = Bool()
  val IsMret = Bool()
  val NextPC = UInt(32.W)
  val MemoryValid = Bool()
  val MemoryWrite = Bool()
  val MemoryWidth = UInt(2.W)
  val LoadSigned = Bool()
  val StoreData = UInt(32.W)
  val ExceptionValid = Bool()
  val ExceptionCause = UInt(4.W)
  val TrapTval = UInt(32.W)
  val AccessFaultResponse = UInt(2.W)
}
