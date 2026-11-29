package ysyx_26030103.exu
import chisel3._
import _root_.ysyx_26030103.config.NPCConfig
import _root_.ysyx_26030103.config.DIVImpl
//选择除法后端。
object DIVCoreFactory {
  def Create(config: NPCConfig): DIVCore = {
    config.DIVImpl match {
      case DIVImpl.Restoring => Module(new DIVRestoringCore(config))
      case DIVImpl.NonRestoring => Module(new DIVNonRestoringCore(config))
      case DIVImpl.SRT => Module(new DIVSRTCore(config))
    }
  }
}
