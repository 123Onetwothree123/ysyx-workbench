package ysyx_26030103.config

//由Kconfig选择的除法器结构。
sealed trait DIVImpl {
  def Name: String
}
object DIVImpl {
  case object Restoring extends DIVImpl {
    val Name = "restoring"
  }
  case object NonRestoring extends DIVImpl {
    val Name = "nonrestoring"
  }
  case object SRT extends DIVImpl {
    val Name = "srt"
  }
  def FromString(value: String): DIVImpl = {
    val table: Seq[(String, DIVImpl)] =
      Seq("restoring" -> Restoring, "nonrestoring" -> NonRestoring, "srt" -> SRT)
    NameEnum.Select(
      value,
      table,
      other => s"这个除法器没有实现: $other"
    )
  }
}
