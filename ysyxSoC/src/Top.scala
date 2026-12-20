package ysyx

import chisel3._
import org.chipsalliance.cde.config.{Parameters, Config}
import freechips.rocketchip.system._
import freechips.rocketchip.diplomacy.LazyModule

object Config {
  def hasChipLink: Boolean = false

  def sdramUseAXI: Boolean = true

  // 固定 RV32E ysyxSoC 地址映射。
  def psramBase: Long = 0x80000000L
  def psramSize: Long = 0x00400000L
  def sdramBase: Long = 0xa0000000L
  def sdramSize: Long = 0x02000000L
  def mromBase: Long = 0x20000000L
  def mromSize: Long = 0x00001000L
  def flashBase: Long = 0x30000000L
  def flashSize: Long = 0x10000000L
  def spiBase: Long = 0x10001000L
  def spiSize: Long = 0x00001000L

  def linuxMemoryMap: Boolean = false

  def apbCpuFreqMhz: Int = 450
  def apbDeviceFreqMhz: Int = 100
  def apbDelayScale: Int = 64
  def axiCpuFreqMhz: Int = 450
  def axiDeviceFreqMhz: Int = 100
  def axiDelayScale: Int = 64

  def source: String = "fixed-rv32e"

  def enableDebug: Boolean =
    sys.env
      .get("NPC_DEBUG")
      .map(_.trim.toLowerCase)
      .exists(value => value != "n" && value != "no" && value != "false" && value != "0")

  def enablePerf: Boolean =
    enableDebug &&
      sys.env
        .get("NPC_PERF")
        .map(_.trim.toLowerCase)
        .exists(value => value != "n" && value != "no" && value != "false" && value != "0")
}

/** ysyxSoC硬编码器件地址的只读契约导出
  *
  * 这些常量是固定 RV32E ysyxSoC 的唯一地址来源。
  */
object SoCAddressMap {
  val uartBase = 0x10000000L
  val uartSize = 0x00001000L
  val gpioBase = 0x10002000L
  val gpioSize = 0x00000010L
  val keyboardBase = 0x10011000L
  val keyboardSize = 0x00000008L
  val vgaBase = 0x21000000L
  val vgaSize = 0x00200000L
  val sramBase = 0x0f000000L
  val sramSize = 0x00008000L
  val chiplinkMemBase = 0xc0000000L
  val chiplinkMemSize = 0x40000000L
  val chiplinkMmioBase = 0x40000000L
  val chiplinkMmioSize = 0x40000000L
}

class ysyxSoCTop extends Module {
  implicit val config: Parameters =
    new Config(new Edge32BitConfig ++ new DefaultRV32Config)

  val io = IO(new Bundle { })
  val dut = LazyModule(new ysyxSoCFull)
  val mdut = Module(dut.module)
  mdut.dontTouchPorts()
  mdut.externalPins := DontCare
  if (Config.enableDebug) {
    mdut.debug_gpr_raddr.get := 0.U
  }
}

object Elaborate extends App {
  println(
    s"[ysyxSoC] RV32-only config source: ${Config.source}; " +
      s"chiplink=${Config.hasChipLink}, " +
      s"sdram_axi=${Config.sdramUseAXI}, " +
      s"memory_map=${if (Config.linuxMemoryMap) "linux" else "act"} " +
      s"psram=0x${Config.psramBase.toHexString}+0x${Config.psramSize.toHexString} " +
      s"sdram=0x${Config.sdramBase.toHexString}+0x${Config.sdramSize.toHexString}, " +
      s"apb=${Config.apbCpuFreqMhz}/${Config.apbDeviceFreqMhz}MHz/S=${Config.apbDelayScale}, " +
      s"axi=${Config.axiCpuFreqMhz}/${Config.axiDeviceFreqMhz}MHz/S=${Config.axiDelayScale}"
  )
  val firtoolOptions = Array("--disable-annotation-unknown")
  circt.stage.ChiselStage.emitSystemVerilogFile(new ysyxSoCTop, args, firtoolOptions)
}
