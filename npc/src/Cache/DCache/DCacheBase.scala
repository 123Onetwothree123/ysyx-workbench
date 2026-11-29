package ysyx_26030103.cache
import _root_.ysyx_26030103.common.KconfigDefaults

import chisel3._

// 数据缓存实现的公共基类：IO在基类固定，保证所有实现端口一致。
abstract class DCacheBase(
    AddressWidth: Int = KconfigDefaults.NpcAddressWidth,
    DataWidth: Int = KconfigDefaults.NpcInternalBusWidth,
    BusDataWidth: Int = KconfigDefaults.NpcInternalBusWidth
) extends Module {
  final val io = IO(
    new DCacheInterface(AddressWidth, DataWidth, BusDataWidth))
}
