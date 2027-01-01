module npc.expressions.DereferenceNode;
DereferenceNode::DereferenceNode(std::unique_ptr<ASTNode> address, std::size_t size)
{
    this->address = std::move(address);
    this->size = size;
}
std::uint32_t DereferenceNode::Evaluate(const EvaluationContext &context) const
{
    auto Address {address->Evaluate(context)};
    return context.ReadMemory(Address, size);// 从内存中读取值
}
