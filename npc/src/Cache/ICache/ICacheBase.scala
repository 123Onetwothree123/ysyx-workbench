package ysyx_26030103.cache
import _root_.ysyx_26030103.common.KconfigDefaults

import chisel3._

// 指令缓存实现的公共基类：IO在基类固定，保证所有实现端口一致。
abstract class ICacheBase(
    AddressWidth: Int = KconfigDefaults.NpcAddressWidth,
    DataWidth: Int = KconfigDefaults.NpcInternalBusWidth
) extends Module {
  final val io = IO(new ICacheInterface(AddressWidth, DataWidth))
}
