package ysyx_26030103.exu
import chisel3._
import _root_.ysyx_26030103.config._
//按MULImpl选择乘法后端。
object MULCoreFactory {
  def Create(config: NPCConfig): MULCore = {
    config.MULImpl match {
      case MULImpl.ShiftAdd =>
        Module(new MULShiftAddCore(config))
      case MULImpl.Wallace =>
        Module(new MULWallaceCore(config))
      case MULImpl.Dadda =>
        Module(new MULDaddaCore(config))
    }
  }
}
