package RISCV
import chisel3._
import chisel3.util._
object AXIReadState extends ChiselEnum {
  val idle, address, data = Value // address是发AR，data是收R
}
object AXIWriteState extends ChiselEnum {
  val idle, address, data, response = Value // address是发AW，data是发W，response是等B
}
class AXIMaster extends Module {
  val io = IO(new Bundle {
    val ReadRequest = Flipped(Decoupled(new AXIReadRequest))
    val ReadResponse = Decoupled(new AXIReadResponse)
    val LSUWriteAddress = Flipped(Decoupled(new AXIWriteAddress))
    val LSUWriteData = Flipped(Decoupled(new AXIWriteData))
    val LSUWriteResponse = Decoupled(new AXIWriteResponse)
    val Master = new AXIIO
  })
  val ReadStateRegister = RegInit(AXIReadState.idle)
  val ReadRequestRegister = Reg(new AXIReadRequest)
  val WriteStateRegister = RegInit(AXIWriteState.idle)
  val WriteAddressRegister = Reg(new AXIWriteAddress)
  // 默认
  io.Master.awvalid := false.B
  io.Master.awid := 0.U
  io.Master.awaddr := 0.U
  io.Master.awlen := 0.U
  io.Master.awsize := 0.U
  io.Master.awburst := 0.U
  io.Master.awlock := false.B
  io.Master.awcache := 0.U
  io.Master.awprot := 0.U
  io.Master.awqos := 0.U
  io.Master.wvalid := false.B
  io.Master.wdata := 0.U
  io.Master.wstrb := 0.U
  io.Master.wlast := false.B
  io.Master.bready := false.B
  io.Master.arvalid := false.B
  io.Master.arid := 0.U
  io.Master.araddr := 0.U
  io.Master.arlen := 0.U
  io.Master.arsize := 0.U
  io.Master.arburst := 0.U
  io.Master.arlock := false.B
  io.Master.arcache := 0.U
  io.Master.arprot := 0.U
  io.Master.arqos := 0.U
  io.Master.rready := false.B
  io.ReadRequest.ready := false.B
  io.LSUWriteAddress.ready := false.B
  io.LSUWriteData.ready := false.B
  io.ReadResponse.valid := false.B
  io.ReadResponse.bits := 0.U.asTypeOf(new AXIReadResponse)
  io.LSUWriteResponse.valid := false.B
  io.LSUWriteResponse.bits := 0.U.asTypeOf(new AXIWriteResponse)
  switch(ReadStateRegister) {
    is(AXIReadState.idle) {
      io.ReadRequest.ready := true.B // 因为现在是空闲的时候，就可以直接一直激活，懒得做确认器了
      when(io.ReadRequest.valid) {
        ReadRequestRegister := io.ReadRequest.bits
        ReadStateRegister := AXIReadState.address // 进发地址状态，AXI这边简化设计，就不抄RV32AND64GC分支的复杂设计了吧
      }
    }
    is(AXIReadState.address) {
      io.Master.arvalid := true.B
      io.Master.arid := ReadRequestRegister.id
      io.Master.araddr := ReadRequestRegister.address
      io.Master.arlen := ReadRequestRegister.length
      io.Master.arsize := ReadRequestRegister.size
      io.Master.arburst := ReadRequestRegister.burst
      io.Master.arlock := ReadRequestRegister.lock
      io.Master.arcache := ReadRequestRegister.cache
      io.Master.arprot := ReadRequestRegister.protection
      io.Master.arqos := ReadRequestRegister.qos
      when(io.Master.arready) {
        ReadStateRegister := AXIReadState.data
      }
    }
    is(AXIReadState.data) {
      io.Master.rready := io.ReadResponse.ready
      io.ReadResponse.valid := io.Master.rvalid
      io.ReadResponse.bits.data := io.Master.rdata
      io.ReadResponse.bits.response := io.Master.rresp
      io.ReadResponse.bits.last := io.Master.rlast
      io.ReadResponse.bits.id := io.Master.rid
      when(io.Master.rvalid && io.ReadResponse.ready && io.Master.rlast) {
        ReadStateRegister := AXIReadState.idle
      }
    }
  }
  switch(WriteStateRegister) {
    is(AXIWriteState.idle) {
      io.LSUWriteAddress.ready := true.B
      when(io.LSUWriteAddress.valid) {
        WriteAddressRegister := io.LSUWriteAddress.bits
        WriteStateRegister := AXIWriteState.address
      }
    }
    is(AXIWriteState.address) {
      io.Master.awvalid := true.B
      io.Master.awid := 1.U
      io.Master.awaddr := WriteAddressRegister.address
      io.Master.awlen := WriteAddressRegister.length
      io.Master.awsize := WriteAddressRegister.size
      io.Master.awburst := WriteAddressRegister.burst
      io.Master.awlock := WriteAddressRegister.lock
      io.Master.awcache := WriteAddressRegister.cache
      io.Master.awprot := WriteAddressRegister.protection
      io.Master.awqos := WriteAddressRegister.qos
      when(io.Master.awready) {
        WriteStateRegister := AXIWriteState.data
      }
    }
    is(AXIWriteState.data) {
      io.Master.wvalid := io.LSUWriteData.valid
      io.Master.wdata := io.LSUWriteData.bits.data
      io.Master.wstrb := io.LSUWriteData.bits.strobe
      io.Master.wlast := io.LSUWriteData.bits.last
      io.LSUWriteData.ready := io.Master.wready
      when(io.LSUWriteData.valid && io.Master.wready) {
        when(io.LSUWriteData.bits.last) {
          WriteStateRegister := AXIWriteState.response
        }
      }
    }
    is(AXIWriteState.response) {
      io.Master.bready := io.LSUWriteResponse.ready
      io.LSUWriteResponse.valid := io.Master.bvalid
      io.LSUWriteResponse.bits.response := io.Master.bresp
      io.LSUWriteResponse.bits.id := io.Master.bid
      when(io.Master.bvalid && io.LSUWriteResponse.ready) {
        WriteStateRegister := AXIWriteState.idle
      }
    }
  }
}
