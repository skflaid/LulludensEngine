#include "RenderGraph.h"

#include <map>
#include <stdexcept>
#include <string>

namespace
{
    bool IsRead(RenderResourceUsage usage) noexcept
    {
        switch (usage)
        {
        case RenderResourceUsage::ShaderReadPixel:
        case RenderResourceUsage::ShaderReadCompute:
        case RenderResourceUsage::DepthRead:
        case RenderResourceUsage::CopySource:
        case RenderResourceUsage::Present:
            return true;

        case RenderResourceUsage::RenderTarget:
        case RenderResourceUsage::DepthWrite:
        case RenderResourceUsage::UnorderedAccess:
        case RenderResourceUsage::CopyDestination:
            return false;
        }

        throw std::invalid_argument("Unknown render resource usage");
    }

    struct ResourceAccesses
    {
        size_t writer = static_cast<size_t>(-1);
        std::vector<size_t> readers;
    };
}

void RenderGraph::Clear()
{
    m_Passes.clear();
    m_ExecutionOrder.clear();
}

void RenderGraph::AddPass(std::unique_ptr<IRenderPass> pass)
{
    if (!pass)
        throw std::invalid_argument("Render graph pass is null");

    m_ExecutionOrder.clear();
    m_Passes.push_back(std::move(pass));
}

void RenderGraph::Compile()
{
    m_ExecutionOrder.clear();

    std::map<RenderResource, ResourceAccesses> resources;
    for (size_t passIndex = 0; passIndex < m_Passes.size(); ++passIndex)
    {
        const IRenderPass& pass = *m_Passes[passIndex];
        std::map<RenderResource, bool> declared;
        for (const ResourceUsage& usage : pass.GetResourceUsages())
        {
            if (!declared.emplace(usage.resource, true).second)
                throw std::invalid_argument("Duplicate resource in render pass " + std::string(pass.GetName()));

            ResourceAccesses& accesses = resources[usage.resource];
            if (IsRead(usage.usage))
            {
                accesses.readers.push_back(passIndex);
            }
            else
            {
                if (accesses.writer != static_cast<size_t>(-1))
                    throw std::invalid_argument("Multiple writers for a render resource");
                accesses.writer = passIndex;
            }
        }
    }

    const size_t passCount = m_Passes.size();
    std::vector<std::vector<size_t>> edges(passCount);
    std::vector<size_t> inDegree(passCount, 0);
    for (const auto& entry : resources)
    {
        const RenderResource resource = entry.first;
        const ResourceAccesses& accesses = entry.second;
        const bool history = resource == RenderResource::SSGIPrevious;

        if (!history && accesses.writer == static_cast<size_t>(-1) && !accesses.readers.empty())
            throw std::invalid_argument("Render resource is read without a producer");

        if (accesses.writer == static_cast<size_t>(-1))
            continue;

        for (size_t reader : accesses.readers)
        {
            const size_t before = history ? reader : accesses.writer;
            const size_t after = history ? accesses.writer : reader;
            edges[before].push_back(after);
            ++inDegree[after];
        }
    }

    // Stable topological order keeps registration order for independent passes.
    std::vector<bool> scheduled(passCount, false);
    while (m_ExecutionOrder.size() < passCount)
    {
        size_t next = passCount;
        for (size_t index = 0; index < passCount; ++index)
        {
            if (!scheduled[index] && inDegree[index] == 0)
            {
                next = index;
                break;
            }
        }

        if (next == passCount)
        {
            m_ExecutionOrder.clear();
            throw std::invalid_argument("Render graph contains a dependency cycle");
        }

        scheduled[next] = true;
        m_ExecutionOrder.push_back(next);
        for (size_t dependent : edges[next])
            --inDegree[dependent];
    }
}

void RenderGraph::Execute(const RenderPassContext& context, const PrepareFunction& prepare) const
{
    if (m_ExecutionOrder.size() != m_Passes.size())
        throw std::logic_error("Render graph must be compiled before execution");

    for (size_t index : m_ExecutionOrder)
    {
        IRenderPass& pass = *m_Passes[index];
        prepare(pass);
        pass.Execute(context);
    }
}
