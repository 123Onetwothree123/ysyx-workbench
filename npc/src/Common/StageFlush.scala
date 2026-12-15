package RISCV
import chisel3._
import chisel3.util._
object StageFlushKind extends ChiselEnum {
  val normal, DropYounger, DropAll = Value//DropYounger只丢年轻指令，然后现在的指令保存到fire，DropAll就算全丢
}
class StageFlush extends Bundle {
  val kind = StageFlushKind()
}
