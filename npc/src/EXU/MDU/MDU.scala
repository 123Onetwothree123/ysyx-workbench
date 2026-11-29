package ysyx_26030103.exu
import chisel3._
import chisel3.util._
import _root_.ysyx_26030103.common._
import _root_.ysyx_26030103.config._

//MDU请求。
class MDURequest(val XLEN: Int = 32) extends Bundle {
  XLENRequire(XLEN, "MDURequest")
  val LHS = UInt(XLEN.W) //左操作数
  val RHS = UInt(XLEN.W) //右操作数
  val MDUOp = UInt(MDUOperation.Width.W) //M扩展操作码
}
//MDU结果。
class MDUResponse(val XLEN: Int = 32) extends Bundle {
  XLENRequire(XLEN, "MDUResponse")
  val Result = UInt(XLEN.W) //指令结果
}
//MDU路由握手接口。
class MDUInterface(val XLEN: Int = 32) extends Bundle {
  val Request = Flipped(Decoupled(new MDURequest(XLEN))) //输入请求
  val Response = Decoupled(new MDUResponse(XLEN)) //输出结果
  val Flush = Input(Bool()) //取消事务
  val PerfDivIterations = Output(UInt(16.W)) //最近一次除法的实际迭代位数
  val PerfDivEarlyOut = Output(Bool()) //最近一次除法是否提前结束
}

abstract class MDU(
    val config: NPCConfig = NPCConfig()
) extends Module {
  require(config.UseM, "MDU 只能在 RISCV_M=y 时例化")
  require(config.MDUImpl != MDUImpl.External,
    "MDU_IMPL=external 只是预留接口，当前没有外部 MDU 实现")
  val io = IO(new MDUInterface(config.XLEN))
}

object MDU {
  def apply(config: NPCConfig): MDU = {
    require(config.UseM, "MDU 只能在 RISCV_M=y 时创建")
    config.MDUImpl match {
      case MDUImpl.Standard =>
        new StandardMDU(config)
      case MDUImpl.Rocket =>
        new RocketMDU(config)
      case MDUImpl.NutShell =>
        new NutShellMDU(config)
      case MDUImpl.Ibex | MDUImpl.Cve2 |
          MDUImpl.Cv32e40p |
          MDUImpl.PicoRV32 =>
        RV32BackendMDU.create(config)
      case MDUImpl.External =>
        throw new NotImplementedError(
          "MDU_IMPL=external 只是预留接口，当前没有外部 MDU 实现"
        )
    }
  }
}
