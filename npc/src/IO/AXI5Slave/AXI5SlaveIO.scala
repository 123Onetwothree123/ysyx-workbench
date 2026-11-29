package ysyx_26030103.io.axi5.slave
import chisel3._
import _root_.ysyx_26030103.IOParams
class AXI5SlaveIO(val SocXLEN: Int = 32)
    extends Bundle
    with IOParams
    with SlaveAWPorts
    with SlaveWPorts
    with SlaveBPorts
    with SlaveARPorts
    with SlaveRPorts {
  IOParams.requireSocXLEN(SocXLEN, "AXI5SlaveIO")
}
