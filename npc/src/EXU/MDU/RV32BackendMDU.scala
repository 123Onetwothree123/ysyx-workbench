package ysyx_26030103.exu

import chisel3._
import _root_.ysyx_26030103.config._

/** RV32 专用 MDU 后端：把项目供应商 profile 映射到一个 StandardMDU。 */
class RV32BackendMDU(
    override val config: NPCConfig = NPCConfig(),
    mulImpl: MULImpl = MULImpl.ShiftAdd,
    divImpl: DIVImpl = DIVImpl.Restoring,
    mduProfile: MDUProfile = MDUProfile()
) extends MDU(config) {
  require(config.XLEN == 32, "RV32 专用 MDU 后端不能在 XLEN=64 下生成")
  private val backendConfig = config.copy(
    MDUImpl = MDUImpl.Standard,
    MULImpl = mulImpl,
    DIVImpl = divImpl,
    MDUProfile = mduProfile
  )
  private val core = Module(new StandardMDU(backendConfig))
  core.io.Request <> io.Request
  core.io.Response <> io.Response
  core.io.Flush := io.Flush
  io.PerfDivIterations := core.io.PerfDivIterations
  io.PerfDivEarlyOut := core.io.PerfDivEarlyOut
}

object RV32BackendMDU {
  // 每个 Kconfig 选项对应一套固定的 MUL/DIV/profile 组合。
  def create(config: NPCConfig): RV32BackendMDU = {
    val (mulImpl, divImpl, mduProfile) = config.MDUImpl match {
      case MDUImpl.Ibex =>
        (MULImpl.ShiftAdd, DIVImpl.Restoring,
          MDUProfile())
      case MDUImpl.Cve2 =>
        (MULImpl.Wallace, DIVImpl.NonRestoring,
          MDUProfile())
      case MDUImpl.Cv32e40p =>
        (MULImpl.Dadda, DIVImpl.SRT,
          MDUProfile())
      case MDUImpl.PicoRV32 =>
        (MULImpl.ShiftAdd, DIVImpl.Restoring,
          MDUProfile(
            MUL = MULProfile(
              ShiftAdd = MULShiftAddParams(
                IterBits = 2,
                Split = 2,
                EarlyOut = false
              )
            )
          ))
      case other =>
        throw new IllegalArgumentException(
          s"MDU_IMPL=${other.Name} 不是 RV32 backend")
    }
    new RV32BackendMDU(
      config,
      mulImpl,
      divImpl,
      mduProfile
    )
  }
}
