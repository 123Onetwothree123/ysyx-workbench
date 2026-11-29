package ysyx_26030103.io.axi5.master
import chisel3._
import _root_.ysyx_26030103.IOParams
import _root_.ysyx_26030103.AXI5Payload
private[ysyx_26030103] trait MasterPortDirection
    extends AXI5Payload {
  this: Bundle with IOParams =>
  override protected final def masterInput[T <: Data](d: T): T = Input(d)
  override protected final def masterOutput[T <: Data](d: T): T = Output(d)
}
