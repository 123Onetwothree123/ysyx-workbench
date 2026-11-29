package ysyx_26030103.config

//由Kconfig选择的缓存存储介质。
sealed trait CacheStorage {
  def Name: String
}
object CacheStorage {
  case object Reg extends CacheStorage {
    val Name = "reg"
  }
  case object SRAM extends CacheStorage {
    val Name = "sram"
  }
  // 同步读SRAM但"不旁路"：命中响应老实打一拍(晚一拍)，用于量化偷懒的代价
  case object SRAMNoBypass extends CacheStorage {
    val Name = "sram_nobypass"
  }
  def FromString(value: String): CacheStorage = {
    val table: Seq[(String, CacheStorage)] =
      Seq("reg" -> Reg, "sram" -> SRAM, "sram_nobypass" -> SRAMNoBypass)
    NameEnum.Select(
      value,
      table,
      other => s"这个缓存存储没有实现: $other"
    )
  }
}
