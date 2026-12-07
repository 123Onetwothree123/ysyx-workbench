package ysyx

import chisel3._
import chisel3.util._

import org.chipsalliance.cde.config.Parameters
import freechips.rocketchip.amba._
import freechips.rocketchip.amba.apb._
import freechips.rocketchip.diplomacy._
import freechips.rocketchip.util._

class APBDelayerIO(val addrBits: Int = 32, val dataBits: Int = 32) extends Bundle {
  val clock = Input(Clock())
  val reset = Input(Reset())
  val in = Flipped(new APBBundle(APBBundleParameters(addrBits, dataBits)))
  val out = new APBBundle(APBBundleParameters(addrBits, dataBits))
}

class apb_delayer(val addrBits: Int = 32, val dataBits: Int = 32) extends BlackBox {
  val io = IO(new APBDelayerIO(addrBits, dataBits))
}

class APBDelayerChisel(
    val addrBits: Int = 32,
    val CPU_MHZ: Int = Config.apbCpuFreqMhz,
    val DEVICE_MHZ: Int = Config.apbDeviceFreqMhz,
    val S: Int = Config.apbDelayScale
) extends Module {
  require(CPU_MHZ > 0, "APB CPU frequency must be positive")
  require(DEVICE_MHZ > 0, "APB device frequency must be positive")
  require(S > 0, "APB delay scale must be positive")
  private val dataBits = 32
  val io = IO(new APBDelayerIO(addrBits, dataBits))
  val RTS = CPU_MHZ * S / DEVICE_MHZ
  val AMT = if (RTS > S) {
    RTS - S
  } else {
    0
  }
  if (AMT == 0) {
    io.out <> io.in
  } else {
    val CounterWidth = 24
    val state_idle :: state_count :: state_delay :: Nil = Enum(3)
    val state = RegInit(state_idle)
    val counter = RegInit(0.S(CounterWidth.W))
    val rdata = RegInit(0.U(dataBits.W))
    val slverr = RegInit(false.B)
    // 延迟期间撤销psel/penable，避免从设备把同一事务重复执行
    io.out.psel := io.in.psel && (state =/= state_delay)
    io.out.penable := io.in.penable && (state =/= state_delay)
    io.out.pwrite := io.in.pwrite
    io.out.paddr := io.in.paddr
    io.out.pprot := io.in.pprot
    io.out.pwdata := io.in.pwdata
    io.out.pstrb := io.in.pstrb
    io.out.pauser := io.in.pauser
    io.in.pready := false.B
    io.in.prdata := 0.U(dataBits.W)
    io.in.pslverr := false.B
    io.in.pduser := io.out.pduser
    switch(state) {
      is(state_idle) {
        io.in.pready := io.out.pready
        io.in.prdata := io.out.prdata
        io.in.pslverr := io.out.pslverr
        when(io.in.psel && !io.in.penable) {
          state := state_count
          counter := AMT.S(CounterWidth.W)
        }
      }
      is(state_count) {
        when(!io.in.psel) {
          state := state_idle
        }.elsewhen(io.out.pready && io.in.penable) {
          state := state_delay
          rdata := io.out.prdata
          slverr := io.out.pslverr
        }.otherwise {
          counter := counter + AMT.S(CounterWidth.W)
        }
      }
      is(state_delay) {
        io.in.prdata := rdata
        io.in.pslverr := slverr
        when(counter <= 0.S) {
          state := state_idle
          io.in.pready := true.B
        }.otherwise {
          counter := counter - S.S
        }
      }
    }
  }
}

class APBDelayerWrapper(implicit p: Parameters) extends LazyModule {
  val node = APBIdentityNode()

  lazy val module = new Impl
  class Impl extends LazyModuleImp(this) {
    (node.in zip node.out) foreach { case ((in, edgeIn), (out, edgeOut)) =>
      require(edgeIn.bundle.dataBits == edgeOut.bundle.dataBits,
        "APBDelayer 两侧 APB 数据宽度必须一致")
      require(in.pwdata.getWidth == 32, "APBDelayer 固定为 32 位 APB")
      val delayer = Module(new APBDelayerChisel(in.paddr.getWidth))
      delayer.io.clock := clock
      delayer.io.reset := reset
      delayer.io.in <> in
      out <> delayer.io.out
    }
  }
}

object APBDelayer {
  def apply()(implicit p: Parameters): APBNode = {
    val apbdelay = LazyModule(new APBDelayerWrapper)
    apbdelay.node
  }
}
