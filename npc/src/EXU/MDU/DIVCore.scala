package ysyx_26030103.exu
import chisel3._
import _root_.ysyx_26030103.common._
//DIV算法后端边界。
abstract class DIVCore(val Width: Int) extends Module {
  final val IO = _root_.chisel3.IO(new DIVCoreInterface(Width)) //除法核心接口
}
