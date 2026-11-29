package ysyx_26030103.io.axi5.master
import chisel3._
import _root_.ysyx_26030103.IOParams
import _root_.ysyx_26030103.AXI5WPayload
private[ysyx_26030103] trait MasterWPorts
    extends AXI5WPayload
    with MasterPortDirection {
  this: Bundle with IOParams =>
}
