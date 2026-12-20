package RISCV
import chisel3._
import chisel3.util._
object CommitEvent extends ChiselEnum {
  val normal, branch, trap, mret, IRQ = Value
}
class CommitUnitIO(EnablePerf: Boolean = true, EnableDebug: Boolean = true) extends Bundle {
  val EXURedirectValid = Input(Bool())
  val EXURedirectTarget = Input(UInt(32.W))
  val EXUFenceI = Input(Bool())
  val EXUReady = Input(Bool())
  val LSUTrapValid = Input(Bool())
  val LSUTrapCause = Input(UInt(32.W))
  val LSUTrapPC = Input(UInt(32.W))
  val LSUTrapTval = Input(UInt(32.W))
  val LSUMretValid = Input(Bool())
  val LSUBusy = Input(Bool())
  val WBUValid = Input(Bool())
  val WBUNextPC = Input(UInt(32.W))
  val IRQPending = Input(Bool())
  val IRQCause = Input(UInt(4.W))
  val MstatusMIE = Input(Bool())
  val CSRTrapTarget = Input(UInt(32.W))
  val CSRMretTarget = Input(UInt(32.W))
  // 0是IFU到IDU，1是IDU到EXU，2是EXU到LSU，3是LSU到WBU
  val flush = Output(Vec(4, new StageFlush))
  // 下4个，下一拍才有效
  val redirect = Output(Bool())
  val RedirectTarget = Output(UInt(32.W))
  val ICacheKill = Output(Bool())
  val ICacheFlush = Output(Bool())
  // 下6个，当拍发生
  val CSRWriteEnableGate = Output(Bool())
  val CSRTrapRequest = Output(Bool())
  val CSRTrapPC = Output(UInt(32.W))
  val CSRTrapCause = Output(UInt(32.W))
  val CSRTrapTval = Output(UInt(32.W))
  val CSRMretRequest = Output(Bool())
  // 剩下的是debug锁存用的
  val TrapCommit = if (EnableDebug) Some(Output(Bool())) else None
  val TrapPC = if (EnableDebug) Some(Output(UInt(32.W))) else None
  val TrapCause = if (EnableDebug) Some(Output(UInt(32.W))) else None
  val TrapTval = if (EnableDebug) Some(Output(UInt(32.W))) else None
  val PerfRedirectBranch = if (EnablePerf) Some(Output(Bool())) else None
  val PerfRedirectFenceI = if (EnablePerf) Some(Output(Bool())) else None
  val PerfRedirectTrap = if (EnablePerf) Some(Output(Bool())) else None
  val PerfRedirectMret = if (EnablePerf) Some(Output(Bool())) else None
  val PerfInterruptTaken = if (EnablePerf) Some(Output(Bool())) else None
}
class CommitUnit(val EnableDebug: Boolean = true, val EnablePerf: Boolean = true) extends Module {
  val io = IO(new CommitUnitIO(EnablePerf, EnableDebug))
  val EventReg = RegInit(CommitEvent.normal)
  val TargetReg = RegInit(0.U(32.W))
  val FenceIReg = RegInit(false.B)
  val EventActive = EventReg =/= CommitEvent.normal
  // WB中断
  val WBUIRQ =
    !EventActive && io.WBUValid && io.IRQPending &&
      io.MstatusMIE && !io.LSUBusy
  val MemTrap =
    !EventActive && io.LSUTrapValid && !WBUIRQ
  val MemMret =
    !EventActive && io.LSUMretValid && !WBUIRQ && !MemTrap
  val EXURedirect =
    !EventActive && io.EXURedirectValid && io.EXUReady &&
      (!io.EXUFenceI || !io.LSUBusy) &&
      !WBUIRQ && !MemTrap && !MemMret
  val winner =
    Mux(
      WBUIRQ,
      CommitEvent.IRQ,
      Mux(
        MemTrap,
        CommitEvent.trap,
        Mux(
          MemMret,
          CommitEvent.mret,
          Mux(EXURedirect, CommitEvent.branch, CommitEvent.normal)
        )
      )
    )
  val WinnerTarget =
    Mux(
      WBUIRQ,
      io.WBUNextPC,
      Mux(
        MemTrap,
        io.CSRTrapTarget,
        Mux(
          MemMret,
          io.CSRMretTarget,
          Mux(EXURedirect, io.EXURedirectTarget, 0.U)
        )
      )
    )
  val accept = winner =/= CommitEvent.normal
  when(accept) {
    EventReg := winner
    TargetReg := WinnerTarget
    FenceIReg := (winner === CommitEvent.branch) && io.EXUFenceI
  }.otherwise {
    EventReg := CommitEvent.normal
    FenceIReg := false.B
  }
  io.redirect := EventActive
  io.RedirectTarget := TargetReg
  io.ICacheKill := EventActive
  io.ICacheFlush := EventActive && FenceIReg
  val FlushVec = Wire(Vec(4, new StageFlush))
  FlushVec(0).kind := Mux(
    EventActive,
    StageFlushKind.DropAll,
    StageFlushKind.normal
  )
  FlushVec(1).kind := Mux(
    EventActive,
    StageFlushKind.DropAll,
    StageFlushKind.normal
  )
  FlushVec(2).kind := Mux(
    EventActive,
    Mux(
      EventReg === CommitEvent.branch,
      StageFlushKind.normal,
      StageFlushKind.DropAll
    ),
    StageFlushKind.normal
  )
  FlushVec(3).kind := Mux(
    EventReg === CommitEvent.trap,
    StageFlushKind.DropYounger,
    Mux(
      EventReg === CommitEvent.IRQ,
      StageFlushKind.DropAll,
      StageFlushKind.normal
    )
  )
  io.flush := FlushVec
  io.CSRWriteEnableGate := !EventActive && !WBUIRQ && !MemTrap
  io.CSRMretRequest := MemMret
  val TrapCommit = WBUIRQ || MemTrap
  val TrapPC = Mux(WBUIRQ, io.WBUNextPC, io.LSUTrapPC)
  val TrapCause = Mux(
    WBUIRQ,
    Cat(1.U(1.W), 0.U(27.W), io.IRQCause),
    io.LSUTrapCause
  )
  val TrapTval = Mux(WBUIRQ, 0.U, io.LSUTrapTval)
  io.CSRTrapRequest := TrapCommit
  io.CSRTrapPC := TrapPC
  io.CSRTrapCause := TrapCause
  io.CSRTrapTval := TrapTval
  if (EnableDebug) {
    io.TrapCommit.get := TrapCommit
    io.TrapPC.get := TrapPC
    io.TrapCause.get := TrapCause
    io.TrapTval.get := TrapTval
  }
  if (EnablePerf) {
    io.PerfRedirectBranch.get := EXURedirect && !io.EXUFenceI
    io.PerfRedirectFenceI.get := EXURedirect && io.EXUFenceI
    io.PerfRedirectTrap.get := MemTrap
    io.PerfRedirectMret.get := MemMret
    io.PerfInterruptTaken.get := WBUIRQ
  }
}
