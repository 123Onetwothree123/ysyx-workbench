package RISCV

import chisel3._
import chisel3.util._

object StageConnect {
  def apply[T <: Data](
      upstream: DecoupledIO[T],
      downstream: DecoupledIO[T],
      flush: Bool,
      DiscardCurrent: Bool // 看看丢不丢现在的硬件的寄存器的指令信息
  ): Unit = {
    val PayloadRegister = Reg(chiselTypeOf(upstream.bits)) // 存数据用的
    val ValidRegister = RegInit(false.B) // 实在是想不到用什么命名了，拿来确认现在寄存器里面有没有信息
    val CanAccept = !ValidRegister || downstream.ready
    upstream.ready := CanAccept || flush // flush激活的时候，丢到上游的信息，继续往下跑
    downstream.valid := ValidRegister && !DiscardCurrent
    downstream.bits := PayloadRegister
    assert( // 这是防御代码，怕出事写的
      !DiscardCurrent || flush,
      "StageConnect这边报错了，DiscardCurrent为1时，flush必须也为1"
    )
    when(flush) {
      when(DiscardCurrent || downstream.fire) {
        ValidRegister := false.B
      }
    }.elsewhen(CanAccept) {
      ValidRegister := upstream.valid
      when(upstream.valid) {
        PayloadRegister := upstream.bits
      }
    }
  }
}
