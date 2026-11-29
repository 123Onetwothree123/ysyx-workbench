package ysyx_26030103.io.axi5.slave
import chisel3._
import _root_.ysyx_26030103.IOParams
import _root_.ysyx_26030103.AXI5RPayload
private[ysyx_26030103] trait SlaveRPorts
    extends AXI5RPayload
    with SlavePortDirection {
  this: Bundle with IOParams =>
}
