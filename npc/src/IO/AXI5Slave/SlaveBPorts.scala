package ysyx_26030103.io.axi5.slave
import chisel3._
import _root_.ysyx_26030103.IOParams
import _root_.ysyx_26030103.AXI5BPayload
private[ysyx_26030103] trait SlaveBPorts
    extends AXI5BPayload
    with SlavePortDirection {
  this: Bundle with IOParams =>
}
