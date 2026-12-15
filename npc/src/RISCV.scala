package RISCV
import chisel3._
class RISCV extends Module {
  val io = IO(new RISCVIO)
  io := DontCare
}
