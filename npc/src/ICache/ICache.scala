package RISCV
import chisel3._
import chisel3.util._
//先暂时学别人一样做64B试水一下看看，如果面积还是超了就直接砍掉缓存
class ICacheInterface(
    val AddressWidth: Int = AXIParameters.AddressWidth,
    EnablePerf: Boolean = true
) extends Bundle {
  // 取指令
  val FetchAddress = Input(UInt(AddressWidth.W))
  val FetchValid = Input(Bool())
  val FetchReady = Output(Bool())
  // 回应的
  val ResponseData = Output(UInt(32.W))
  val ResponseAddress = Output(UInt(AddressWidth.W)) // 这个响应对应的PC
  val ResponseFault = Output(Bool())
  val AccessFaultResponse = Output(UInt(2.W)) // AXI的RRESP错误码
  val ResponseValid = Output(Bool())
  val ResponseReady = Input(Bool())
  val kill = Input(Bool()) // 在重定向和异常的时候丢弃取指请求
  val flush = Input(Bool()) // fence.i的时候，直接清空icache
  // AXI交互的，经常忘记，标记一下
  val IFUReadRequest = Decoupled(new AXIReadRequest)
  val IFUReadResponse = Flipped(Decoupled(new AXIReadResponse))
  val PerfHit = if (EnablePerf) Some(Output(Bool())) else None
  val PerfMiss = if (EnablePerf) Some(Output(Bool())) else None
  val PerfRefillRequest = if (EnablePerf) Some(Output(Bool())) else None
  val PerfRefillResponse = if (EnablePerf) Some(Output(Bool())) else None
  val PerfLineFill = if (EnablePerf) Some(Output(Bool())) else None
  val PerfRefillRequestActive = if (EnablePerf) Some(Output(Bool())) else None
  val PerfRefillResponseActive = if (EnablePerf) Some(Output(Bool())) else None
}
class ICache(
    val Enable: Boolean = true,//预留下来一个使能参数先
    val BlockSizeLog2: Int = 4,
    val IndexBits: Int = 2,
    val AddressWidth: Int = AXIParameters.AddressWidth,
    val EnablePerf: Boolean = true
) extends Module {
  val io = IO(new ICacheInterface(AddressWidth, EnablePerf))
  require(BlockSizeLog2 >= 2)
  require(IndexBits >= 0)
  require(AddressWidth > IndexBits + BlockSizeLog2)
  val NumberBlocks = 1 << IndexBits
  val WordsPerBlock = 1 << (BlockSizeLog2 - 2)
  val TagBits = AddressWidth - IndexBits - BlockSizeLog2
  val BeatsPerBlock = WordsPerBlock
  val BeatCountBits = log2Ceil(BeatsPerBlock).max(1)
  val WordOffsetBits = (BlockSizeLog2 - 2).max(1)
  val IndexWidth = IndexBits.max(1)
  val ValidReg = RegInit(VecInit(Seq.fill(NumberBlocks)(false.B)))
  val TagReg = Reg(Vec(NumberBlocks, UInt(TagBits.W)))
  val DataReg = Reg(Vec(NumberBlocks, Vec(WordsPerBlock, UInt(32.W))))
  val FetchIndex =
    if (IndexBits > 0)
      io.FetchAddress(IndexBits + BlockSizeLog2 - 1, BlockSizeLog2)
    else 0.U(IndexWidth.W)
  val FetchTag = io.FetchAddress(AddressWidth - 1, IndexBits + BlockSizeLog2)
  val FetchHit = ValidReg(FetchIndex) && TagReg(FetchIndex) === FetchTag
  val StateIdle = 0.U(2.W)
  val StateRequest = 1.U(2.W)
  val StateResponse = 2.U(2.W)
  val StateDiscard = 3.U(2.W)
  val StateReg = RegInit(StateIdle)
  val RefillCountReg = RegInit(0.U(BeatCountBits.W))
  val RefillErrorReg = RegInit(false.B)
  val RefillCodeReg = RegInit(0.U(2.W))
  val ResponseValidReg = RegInit(false.B)
  val ResponseFaultReg = RegInit(false.B)
  val ResponseCodeReg = RegInit(0.U(2.W))
  val ResponseAddressReg = RegInit(0.U(AddressWidth.W))
  val ResponseIndex =
    if (IndexBits > 0)
      ResponseAddressReg(IndexBits + BlockSizeLog2 - 1, BlockSizeLog2)
    else
      0.U(IndexWidth.W)
  val ResponseOffset =
    if (WordsPerBlock > 1)
      ResponseAddressReg(BlockSizeLog2 - 1, 2)
    else
      0.U(WordOffsetBits.W)
  val ResponseTag =
    ResponseAddressReg(AddressWidth - 1, IndexBits + BlockSizeLog2)
  val ResponseLineBase =
    Cat(ResponseAddressReg(AddressWidth - 1, BlockSizeLog2), 0.U(BlockSizeLog2.W))
  val LastCount = (BeatsPerBlock - 1).U(BeatCountBits.W)
  io.FetchReady := (StateReg === StateIdle) &&
    (!ResponseValidReg || io.ResponseReady) &&
    !io.kill && !io.flush
  io.ResponseValid := ResponseValidReg
  io.ResponseAddress := ResponseAddressReg
  io.ResponseFault := ResponseFaultReg
  io.AccessFaultResponse := ResponseCodeReg
  val ResponseWord = if (WordsPerBlock > 1) {
    DataReg(ResponseIndex)(ResponseOffset)
  } else {
    DataReg(ResponseIndex)(0)
  }
  io.ResponseData := Mux(ResponseFaultReg, "h00000013".U(32.W), ResponseWord)
  io.IFUReadRequest.valid := (StateReg === StateRequest) && !io.kill && !io.flush
  io.IFUReadRequest.bits := 0.U.asTypeOf(new AXIReadRequest)
  io.IFUReadRequest.bits.address := ResponseLineBase
  io.IFUReadRequest.bits.length := (BeatsPerBlock - 1).U(
    AXIParameters.LengthWidth.W
  )
  io.IFUReadRequest.bits.size := 2.U(AXIParameters.SizeWidth.W)
  io.IFUReadRequest.bits.burst := 1.U(AXIParameters.BurstWidth.W)
  io.IFUReadRequest.bits.id := 0.U(AXIParameters.IdWidth.W)
  io.IFUReadResponse.ready := (StateReg === StateResponse) || (StateReg === StateDiscard)
  val FetchAccept = io.FetchValid && io.FetchReady
  val RequestFire = io.IFUReadRequest.valid && io.IFUReadRequest.ready
  val BeatFire = io.IFUReadResponse.valid && io.IFUReadResponse.ready
  val BeatError = io.IFUReadResponse.bits.response =/= 0.U
  if (EnablePerf) {
    io.PerfHit.get := false.B
    io.PerfMiss.get := false.B
    io.PerfRefillRequest.get := false.B
    io.PerfRefillResponse.get := false.B
    io.PerfLineFill.get := false.B
    io.PerfRefillRequestActive.get := StateReg === StateRequest
    io.PerfRefillResponseActive.get := StateReg === StateResponse
  }
  when(io.kill || io.flush) {
    ResponseValidReg := false.B
    ResponseFaultReg := false.B
    ResponseCodeReg := 0.U
  }.elsewhen(FetchAccept) {
    ResponseValidReg := FetchHit
  }.elsewhen(ResponseValidReg && io.ResponseReady) {
    ResponseValidReg := false.B
  }
  when(io.kill || io.flush) {
    when(StateReg === StateRequest) {
      StateReg := StateIdle
    }.elsewhen(StateReg === StateResponse) {
      when(BeatFire && io.IFUReadResponse.bits.last) {
        StateReg := StateIdle
      }.otherwise {
        StateReg := StateDiscard
      }
    }.elsewhen(StateReg === StateDiscard) {
      when(BeatFire && io.IFUReadResponse.bits.last) {
        StateReg := StateIdle
      }
    }
  }.otherwise {
    when(StateReg === StateIdle) {
      when(FetchAccept) {
        ResponseAddressReg := io.FetchAddress
        ResponseFaultReg := false.B
        ResponseCodeReg := 0.U
        when(FetchHit) {
          if (EnablePerf) {
            io.PerfHit.get := true.B
          }
        }.otherwise {
          ValidReg(FetchIndex) := false.B
          RefillCountReg := 0.U
          RefillErrorReg := false.B
          RefillCodeReg := 0.U
          StateReg := StateRequest
          if (EnablePerf) {
            io.PerfMiss.get := true.B
          }
        }
      }
    }.elsewhen(StateReg === StateRequest) {
      when(RequestFire) {
        StateReg := StateResponse
        if (EnablePerf) {
          io.PerfRefillRequest.get := true.B
        }
      }
    }.elsewhen(StateReg === StateResponse) {
      when(BeatFire) {
        if (WordsPerBlock > 1) {
          DataReg(ResponseIndex)(
            RefillCountReg
          ) := io.IFUReadResponse.bits.data
        } else {
          DataReg(ResponseIndex)(0) := io.IFUReadResponse.bits.data
        }
        when(BeatError) {
          RefillErrorReg := true.B
          when(!RefillErrorReg) {
            RefillCodeReg := io.IFUReadResponse.bits.response
          }
        }
        if (EnablePerf) {
          io.PerfRefillResponse.get := true.B
        }
        when(io.IFUReadResponse.bits.last) {
          when(RefillCountReg === LastCount && !RefillErrorReg && !BeatError) {
            TagReg(ResponseIndex) := ResponseTag
            ValidReg(ResponseIndex) := true.B
            ResponseValidReg := true.B
            ResponseFaultReg := false.B
            ResponseCodeReg := 0.U
            StateReg := StateIdle
            if (EnablePerf) {
              io.PerfLineFill.get := true.B
            }
          }.otherwise {
            ValidReg(ResponseIndex) := false.B
            ResponseValidReg := true.B
            ResponseFaultReg := true.B
            ResponseCodeReg := Mux(
              BeatError,
              io.IFUReadResponse.bits.response,
              Mux(RefillErrorReg, RefillCodeReg, 2.U)
            )
            StateReg := StateIdle
          }
        }.elsewhen(RefillCountReg === LastCount) {
          ValidReg(ResponseIndex) := false.B
          ResponseValidReg := true.B
          ResponseFaultReg := true.B
          ResponseCodeReg := 2.U
          StateReg := StateDiscard
        }.otherwise {
          RefillCountReg := RefillCountReg + 1.U
        }
      }
    }.elsewhen(StateReg === StateDiscard) {
      when(BeatFire && io.IFUReadResponse.bits.last) {
        StateReg := StateIdle
      }
    }
  }
  when(io.flush) {
    for (i <- 0 until NumberBlocks) {
      ValidReg(i) := false.B
    }
  }
}
