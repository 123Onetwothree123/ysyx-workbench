package RISCV
import chisel3._
import chisel3.util._
import chisel3.util.experimental.decode._
import ControlWord._
object MiscellaneousMemoryTable {
  private val rows = Seq(
    BitPat("b000") -> encode(IsFence = true),
    BitPat("b001") -> encode(IsFenceI = true)
  )
  val table = TruthTable(rows, encode(illegal = true))
}
