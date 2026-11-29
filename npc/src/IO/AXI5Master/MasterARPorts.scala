package ysyx_26030103.io.axi5.master
import chisel3._
import _root_.ysyx_26030103.IOParams
import _root_.ysyx_26030103.AXI5ARPayload
private[ysyx_26030103] trait MasterARPorts
    extends AXI5ARPayload
    with MasterPortDirection {
  this: Bundle with IOParams =>
}
