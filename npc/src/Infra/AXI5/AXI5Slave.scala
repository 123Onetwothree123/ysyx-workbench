package ysyx_26030103.infra
import _root_.ysyx_26030103.common.KconfigDefaults
import chisel3._
class AXI5Slave(
    AddressWidth: Int = KconfigDefaults.NpcAddressWidth,
    DataWidth: Int = KconfigDefaults.NpcInternalBusWidth,
    IDWidth: Int = KconfigDefaults.AXIIDWidth
) extends Bundle {
  val AW = Flipped(new AXI5AW(AddressWidth, IDWidth))
  val W = Flipped(new AXI5W(DataWidth))
  val B = Flipped(new AXI5B(IDWidth))
  val AR = Flipped(new AXI5AR(AddressWidth, IDWidth))
  val R = Flipped(new AXI5R(DataWidth, IDWidth))
}
