package RISCV
import chisel3._
class LSUMessage extends Bundle {
  val ProgramCounter = UInt(32.W)
  val instruction = UInt(32.W)
  val Rd = UInt(5.W) // WB写回
  val RegisterWrite = Bool()//WB写使能
  // MEM读出的CSR旧值，WB在WritebackSelect=CSR时写回
  val WritebackData = UInt(32.W)
  val NextPC = UInt(32.W)
  val ExceptionValid = Bool()//trap用
  val ExceptionCause = UInt(4.W)//mcause用
  val AccessFaultResponse = UInt(2.W)
}
