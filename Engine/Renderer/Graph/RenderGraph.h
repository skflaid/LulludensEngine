#pragma once

#include "Renderer/Passes/IRenderPass.h"

#include <functional>
#include <cstddef>
#include <memory>
#include <vector>

class RenderGraph
{
public:
    using PrepareFunction = std::function<void(const IRenderPass&)>;

    void Clear();
    void AddPass(std::unique_ptr<IRenderPass> pass);
    void Compile();
    void Execute(const RenderPassContext& context, const PrepareFunction& prepare) const;

private:
    std::vector<std::unique_ptr<IRenderPass>> m_Passes;
    std::vector<size_t> m_ExecutionOrder;
};
