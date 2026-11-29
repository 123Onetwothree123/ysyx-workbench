package ysyx_26030103.io.axi5.master
import chisel3._
import _root_.ysyx_26030103.IOParams
class AXI5MasterIO(val SocXLEN: Int = 32)
    extends Bundle
    with IOParams
    with MasterAWPorts
    with MasterWPorts
    with MasterBPorts
    with MasterARPorts
    with MasterRPorts {
  IOParams.requireSocXLEN(SocXLEN, "AXI5MasterIO")
}
