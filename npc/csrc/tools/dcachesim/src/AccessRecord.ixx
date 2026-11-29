export module AccessRecord;
import std;
import XLEN;

// 地址/块号使用 Addr。
export using Addr = Address;

export class AccessRecord
{
private:
    Addr addr; // 访存地址
    bool is_write; // 0=load，1=store
public:
    AccessRecord() = default;
    AccessRecord(Addr a, bool w);
    ~AccessRecord() = default;
    Addr GetAddr() const;
    bool GetIsWrite() const;
};
