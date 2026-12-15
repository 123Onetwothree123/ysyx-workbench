package RISCV
import chisel3._
import chisel3.util._
object StageConnect {
  def apply[T <: Data](
      upstream: DecoupledIO[T],
      downstream: DecoupledIO[T],
      flush: StageFlush
  ): Unit = {
    val PayloadRegister = Reg(chiselTypeOf(upstream.bits))
    val ValidRegister = RegInit(false.B)
    val CanAccept = !ValidRegister || downstream.ready
    val KillYounger = flush.kind =/= StageFlushKind.normal
    val KillCurrent = flush.kind === StageFlushKind.DropAll
    // 这是AI给的建议，flush时强制ready=1，目的不是接收上游，而是把上游年轻指令直接丢掉，不让它因为下游不ready而卡住
    upstream.ready := CanAccept || KillYounger
    // 主要是如果只丢年轻指令的时候，下游还能看，但是如果是全丢，就要关闭valid，毕竟现在的指令也不能用
    downstream.valid := ValidRegister && !KillCurrent
    // 这个我是真的不知道该怎么解决，毕竟现在这个新的分支已经失去了我的kconfig可配置参数模式
    // 如果我要是继续用makefile，那么也是非常复杂的命令的
    // 所以我目前我能想到的最好的办法就是，即使valid都是0了，依然输出bit，但是下游强制忽略
    downstream.bits := PayloadRegister
    when(KillCurrent) {
      ValidRegister := false.B
    }.elsewhen(KillYounger) {
      when(downstream.fire) {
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
