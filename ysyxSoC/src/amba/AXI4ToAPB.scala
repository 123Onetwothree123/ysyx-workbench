package ysyx

import chisel3._
import chisel3.util._

import org.chipsalliance.cde.config.Parameters
import freechips.rocketchip.amba._
import freechips.rocketchip.amba.axi4._
import freechips.rocketchip.amba.apb._
import freechips.rocketchip.diplomacy._
import freechips.rocketchip.util._

case class AXI4ToAPBNode()(implicit valName: ValName)
    extends MixedAdapterNode(AXI4Imp, APBImp)(
  dFn = { mp =>
    APBMasterPortParameters(
      masters = mp.masters.map { m => APBMasterParameters(name = m.name, nodePath = m.nodePath) },
      requestFields = mp.requestFields.filter(!_.isInstanceOf[AMBAProtField]),
      responseKeys  = mp.responseKeys
    )
  },
  uFn = { sp =>
    AXI4SlavePortParameters(
    slaves = sp.slaves.map { s =>
      AXI4SlaveParameters(
        address       = s.address,
        resources     = s.resources,
        regionType    = s.regionType,
        executable    = s.executable,
        nodePath      = s.nodePath,
        supportsWrite = if (s.supportsWrite) TransferSizes(1, 4) else TransferSizes.none,
        supportsRead  = if (s.supportsRead)  TransferSizes(1, 4) else TransferSizes.none,
        interleavedId = Some(0))}, // never interleaves D beats
    beatBytes = 4,
    responseFields = sp.responseFields,
    requestKeys    = sp.requestKeys.filter(_ != AMBAProt))
  }
)

class AXI4ToAPB()(implicit p: Parameters) extends LazyModule {
  val node = AXI4ToAPBNode()

  lazy val module = new LazyModuleImp(this) {
    (node.in zip node.out) foreach { case ((in, edgeIn), (out, edgeOut)) =>
      val axiDataBits = edgeIn.bundle.dataBits
      val apbDataBits = edgeOut.bundle.dataBits
      val apbBytes = apbDataBits / 8
      require(axiDataBits == 32,
        s"AXI4ToAPB 固定为 32 位 AXI，实际 $axiDataBits")
      require(apbBytes == 4,
        s"AXI4ToAPB 固定为 32 位 APB，实际 $apbDataBits")

      def fitAddr(value: UInt): UInt =
        if (value.getWidth == out.paddr.getWidth) value
        else if (value.getWidth < out.paddr.getWidth) value.pad(out.paddr.getWidth)
        else value(out.paddr.getWidth - 1, 0)

      def alignDown(value: UInt, bytes: Int): UInt =
        (value >> log2Ceil(bytes)) << log2Ceil(bytes)

      val (ar, r, aw, w, b) = (in.ar, in.r, in.aw, in.w, in.b)

      // s_setup 只用于拆分成多笔 APB 后的后续事务
      val s_idle :: s_setup :: s_inflight :: s_wait_rready_bready :: Nil = Enum(4)
      val state = RegInit(s_idle)
      val accept_read = (state === s_idle) && ar.valid
      val accept_write = !accept_read && (state === s_idle) && aw.valid && w.valid
      val is_write = accept_write holdUnless (state === s_idle)

      // burst 仍不支持；AXI 侧固定 32 位
      assert(!(ar.valid && ar.bits.len =/= 0.U))
      assert(!(aw.valid && aw.bits.len =/= 0.U))
      assert(!(ar.valid && ar.bits.size > 2.U))
      assert(!(aw.valid && aw.bits.size > 2.U))

      val rid_reg    = RegEnable(ar.bits.id, accept_read)
      val bid_reg    = RegEnable(aw.bits.id, accept_write)
      val araddr_reg = ar.bits.addr holdUnless accept_read
      val awaddr_reg = aw.bits.addr holdUnless accept_write
      val wdata_reg  =  w.bits.data holdUnless accept_write
      val wstrb_reg  =  w.bits.strb holdUnless accept_write

      // 写拆分状态：部分 WSTRB 逐字节，整字按 32 位 APB 一笔
      val WriteStrobeLeft = RegInit(0.U(4.W))
      val writeActiveStrobe = Mux(state === s_idle, wstrb_reg, WriteStrobeLeft)
      val writeFullWord = writeActiveStrobe.andR
      val writeByteIdx = PriorityEncoder(writeActiveStrobe)
      val writeClearMask =
        (1.U(4.W) << writeByteIdx)(3, 0)
      val writeNextStrobe = WriteStrobeLeft & ~writeClearMask
      val writeByteFinal = writeNextStrobe === 0.U
      val axiWriteBase = alignDown(awaddr_reg, 4)

      val writeBeatFinal = Mux(writeFullWord, true.B, writeByteFinal)
      val writeAddr =
        Mux(writeFullWord, axiWriteBase, axiWriteBase + writeByteIdx)
      val writeStrobe =
        Mux(writeFullWord, "hF".U(4.W),
          (1.U(4.W) << writeByteIdx)(3, 0))
      val writeData = wdata_reg

      val apbAddr = fitAddr(Mux(is_write, writeAddr, araddr_reg))
      val apbWriteStrobe =
        Mux(writeActiveStrobe === 0.U, 0.U(apbBytes.W), writeStrobe)

      out.psel    := (accept_read || accept_write) ||
        state === s_setup || state === s_inflight
      out.penable := state === s_inflight
      out.pwrite  := is_write
      out.paddr   := apbAddr
      out.pprot   := APBParameters.PROT_DEFAULT
      out.pwdata  := Mux(is_write, writeData, 0.U(apbDataBits.W))
      out.pstrb   := Mux(is_write, apbWriteStrobe, 0.U(apbBytes.W))

      ar.ready := accept_read
      w.ready  := accept_write
      aw.ready := accept_write

      val resp = Mux(out.pslverr, AXI4Parameters.RESP_SLVERR, AXI4Parameters.RESP_OKAY)
      val resp_hold = resp holdUnless (state === s_inflight)
      val apbRData = out.prdata

      r.valid  := !is_write && (((state === s_inflight) && out.pready) ||
        (state === s_wait_rready_bready))
      r.bits.data := (apbRData holdUnless (state === s_inflight)).pad(axiDataBits)
      r.bits.id   := rid_reg
      r.bits.resp := resp_hold
      r.bits.last := true.B

      b.valid  := is_write && (((state === s_inflight) && out.pready) ||
        (state === s_wait_rready_bready))
      b.bits.resp := resp_hold
      b.bits.id   := bid_reg

      switch(state) {
        is(s_idle) {
          state := Mux(ar.valid || (aw.valid && w.valid), s_inflight, s_idle)
          when(accept_write) {
            WriteStrobeLeft := wstrb_reg
          }
        }
        is(s_setup) {
          state := s_inflight
        }
        is(s_inflight) {
          when(out.pready) {
            when(is_write) {
              when(!writeBeatFinal) {
                WriteStrobeLeft := writeNextStrobe
                state := s_setup
              }.otherwise {
                state := Mux(b.fire, s_idle, s_wait_rready_bready)
              }
            }.otherwise {
              state := Mux(r.fire, s_idle, s_wait_rready_bready)
            }
          }
        }
        is(s_wait_rready_bready) {
          state := Mux(r.fire || b.fire, s_idle, s_wait_rready_bready)
        }
      }
    }
  }
}

object AXI4ToAPB {
  def apply()(implicit p: Parameters) = {
    val axi42apb = LazyModule(new AXI4ToAPB)
    axi42apb.node
  }
}
