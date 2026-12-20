package RISCV
import chisel3._
import circt.stage.FirtoolOption
object Elaborate extends App {
  private val targetDir: String =
    args
      .sliding(2)
      .collectFirst { case Array("--target-dir", dir) =>
        dir
      }
      .getOrElse("build/rtl")
//下面这段是AI写的
  // firtool 1.139 默认会生成 verification layer 文件，并在 RISCV.sv 里
  // `include "layers-RISCV-Verification.sv"`；当前 Makefile 只把 RISCV.sv
  // 交给 Verilator，所以这里直接关闭 Verification layer。
  private val firtoolOptions = Seq(
    FirtoolOption(
      "--lowering-options=disallowLocalVariables,disallowPackedArrays"
    ),
    FirtoolOption("--disable-layers=Verification")
  )

  private val enableDebug: Boolean =
    sys.env
      .get("NPC_DEBUG")
      .map(_.trim.toLowerCase)
      .exists(value => value != "n" && value != "no" && value != "false" && value != "0")

  private val enablePerf: Boolean =
    sys.env
      .get("NPC_PERF")
      .map(_.trim.toLowerCase)
      .exists(value => value != "n" && value != "no" && value != "false" && value != "0")

  emitVerilog(
    new RISCV(enableDebug, enablePerf),
    Array("--target-dir", targetDir),
    firtoolOptions
  )
}
