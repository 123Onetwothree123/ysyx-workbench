package ysyx_26030103
import chisel3._
import _root_.ysyx_26030103.io.axi5.master.AXI5MasterIO
import _root_.ysyx_26030103.io.axi5.slave.AXI5SlaveIO
import _root_.ysyx_26030103.io.debug.DebugIO
import _root_.ysyx_26030103.io.perf.PerfIO
//把原本的AI代码删掉了，太难看了，还有一大堆莫名其妙的注释，只能古法重写IO接口，并且拆分成多个文件
class IO(val SocXLEN: Int = 32) extends Bundle {
  require(
    SocXLEN == 32 || SocXLEN == 64,
    s"顶层 IO 的 SocXLEN 只允许 32 或 64，收到 $SocXLEN"
  )
  val interrupt = Input(Bool())
  val UARTIRQ = Input(Bool())
  val trap = new TrapIO
  val master = new AXI5MasterIO(SocXLEN)
  val slave = new AXI5SlaveIO(SocXLEN)
  val debug = new DebugIO
  val perf = new PerfIO
}
