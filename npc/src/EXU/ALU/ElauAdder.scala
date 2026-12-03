package ysyx_26030103.exu

import chisel3._
import chisel3.util.HasBlackBoxPath
import _root_.ysyx_26030103.config._

/** PULP ELAU AddC 的 Chisel 边界。
  *
  * 上游是 SystemVerilog 的 `AddC`：`{CO,S}=A+B+CI`，支持 width 和
  * `SLOW/MEDIUM/FAST` 三种 prefix 结构。这里只保留整数 speed 参数，
  * 避免把 `lau_pkg::speed_e` 暴露给 Chisel/Kconfig。
  */
class ElauAdder(
    val width: Int,
    val speed: ElauSpeed = ElauSpeed.Fast
) extends BlackBox(Map(
  "WIDTH" -> IntParam(width),
  "SPEED" -> IntParam(speed.Code)
)) with HasBlackBoxPath {
  require(width == 32 || width == 64, s"ELAU AddC width 非法: $width")

  val io = IO(new Bundle {
    val A = Input(UInt(width.W))
    val B = Input(UInt(width.W))
    val CI = Input(Bool())
    val S = Output(UInt(width.W))
    val CO = Output(Bool())
  })

  // addPath 让 firtool 把 upstream 源码按依赖顺序纳入 elaboration 输出：
  // lau_pkg -> PrefixAndOr -> AddC -> NPC adapter。
  ElauAdder.SourcePaths.foreach(addPath)
}

object ElauAdder {
  /** 从 mill 的 npc/ 工作目录、测试 sandbox 或仓库根目录都能定位
    * vendor/elau 与 NPC adapter。测试 sandbox 位于 out/test/.../sandbox，
    * 不能依赖固定相对层级，因此向上查找包含 vendor/elau/src/AddC.sv
    * 的仓库根目录。
    */
  lazy val SourcePaths: Seq[String] = {
    var current = new java.io.File(".").getAbsoluteFile
    var base: Option[java.io.File] = None
    var adapter: Option[java.io.File] = None
    while (current != null && base.isEmpty) {
      val vendorSource = new java.io.File(current, "vendor/elau/src/AddC.sv")
      val adapterSource = Seq(
        new java.io.File(current, "npc/src/EXU/ALU/ElauAddCAdapter.sv"),
        new java.io.File(current, "src/EXU/ALU/ElauAddCAdapter.sv")
      ).find(_.isFile)
      if (vendorSource.isFile && adapterSource.nonEmpty) {
        base = Some(current)
        adapter = adapterSource
      } else {
        current = current.getParentFile
      }
    }
    val root = base.getOrElse {
      throw new java.io.FileNotFoundException(
        "找不到 vendor/elau/src/AddC.sv 或 NPC ELAU adapter；" +
          "请从 NPC 仓库根目录或 npc/ 运行"
      )
    }
    val adapterFile = adapter.get
    val paths = Seq(
      new java.io.File(root, "vendor/elau/src/arith_utils.sv"),
      new java.io.File(root, "vendor/elau/src/PrefixAndOr.sv"),
      new java.io.File(root, "vendor/elau/src/AddC.sv"),
      adapterFile
    )
    paths.find(!_.isFile).foreach { missing =>
      throw new java.io.FileNotFoundException(
        s"找不到 ELAU 源文件: ${missing.getAbsolutePath}")
    }
    paths.map(_.getAbsolutePath)
  }
}
