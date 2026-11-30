package ysyx_26030103.exu

import org.scalatest.flatspec.AnyFlatSpec
import org.scalatest.matchers.should.Matchers

import _root_.ysyx_26030103.config.MStatusMasks

class MStatusMaskTest extends AnyFlatSpec with Matchers {
  "MStatusMasks" should "保持既有 mstatus 字段掩码" in {
    MStatusMasks.FieldMask should be(BigInt("007e19aa", 16))
    MStatusMasks.SOnlyFields should be(BigInt("00740122", 16))
    MStatusMasks.SumField should be(BigInt("00040000", 16))
    MStatusMasks.SstatusMask should be(BigInt("000c0122", 16))
  }

  it should "FieldMask 等于字段列表的并集" in {
    val union = MStatusMasks.fields.iterator.map(_._2).foldLeft(BigInt(0))(_ | _)
    MStatusMasks.FieldMask should be(union)
  }
}
