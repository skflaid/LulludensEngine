#include "Renderer/Graph/RenderGraph.h"

#include <algorithm>
#include <cassert>
#include <stdexcept>
#include <string>

namespace
{
    class TestPass final : public IRenderPass
    {
    public:
        TestPass(std::string name, std::vector<ResourceUsage> usages, std::vector<std::string>& log)
            : m_Name(std::move(name)), m_Usages(std::move(usages)), m_Log(log) {}

        std::string_view GetName() const noexcept override { return m_Name; }
        const std::vector<ResourceUsage>& GetResourceUsages() const noexcept override { return m_Usages; }
        void Execute(const RenderPassContext&) override { m_Log.push_back(m_Name); }

    private:
        std::string m_Name;
        std::vector<ResourceUsage> m_Usages;
        std::vector<std::string>& m_Log;
    };

    size_t Position(const std::vector<std::string>& log, const char* name)
    {
        return static_cast<size_t>(std::find(log.begin(), log.end(), name) - log.begin());
    }

    template<typename Action>
    void ExpectInvalid(Action action)
    {
        try
        {
            action();
        }
        catch (const std::invalid_argument&)
        {
            return;
        }
        assert(false && "Expected render graph compilation failure");
    }
}

int main()
{
    std::vector<std::string> log;
    RenderGraph graph;
    // Deliberately register consumers before their producers.
    graph.AddPass(std::make_unique<TestPass>("Lighting", std::vector<ResourceUsage>{
        {RenderResource::GBufferPosition, RenderResourceUsage::ShaderReadPixel},
        {RenderResource::SSGIFiltered, RenderResourceUsage::ShaderReadPixel},
        {RenderResource::ShadowMap, RenderResourceUsage::ShaderReadPixel},
        {RenderResource::BackBuffer, RenderResourceUsage::RenderTarget}}, log));
    graph.AddPass(std::make_unique<TestPass>("History Copy", std::vector<ResourceUsage>{
        {RenderResource::SSGIFiltered, RenderResourceUsage::CopySource},
        {RenderResource::SSGIPrevious, RenderResourceUsage::CopyDestination}}, log));
    graph.AddPass(std::make_unique<TestPass>("Denoise", std::vector<ResourceUsage>{
        {RenderResource::SSGIRaw, RenderResourceUsage::ShaderReadCompute},
        {RenderResource::SSGIPrevious, RenderResourceUsage::ShaderReadCompute},
        {RenderResource::SSGIFiltered, RenderResourceUsage::UnorderedAccess}}, log));
    graph.AddPass(std::make_unique<TestPass>("SSGI", std::vector<ResourceUsage>{
        {RenderResource::GBufferPosition, RenderResourceUsage::ShaderReadCompute},
        {RenderResource::SSGIRaw, RenderResourceUsage::UnorderedAccess}}, log));
    graph.AddPass(std::make_unique<TestPass>("GBuffer", std::vector<ResourceUsage>{
        {RenderResource::GBufferPosition, RenderResourceUsage::RenderTarget}}, log));
    graph.AddPass(std::make_unique<TestPass>("Shadow", std::vector<ResourceUsage>{
        {RenderResource::ShadowMap, RenderResourceUsage::DepthWrite}}, log));

    graph.Compile();
    RenderPassContext context{};
    graph.Execute(context, [&log](const IRenderPass& pass) {
        log.push_back("prepare " + std::string(pass.GetName()));
    });
    assert(log.size() == 12);
    assert(Position(log, "GBuffer") < Position(log, "SSGI"));
    assert(Position(log, "SSGI") < Position(log, "Denoise"));
    assert(Position(log, "Denoise") < Position(log, "History Copy"));
    assert(Position(log, "Denoise") < Position(log, "Lighting"));
    assert(Position(log, "Shadow") < Position(log, "Lighting"));
    for (size_t i = 0; i < log.size(); i += 2)
        assert(log[i] == "prepare " + log[i + 1]);

    RenderGraph missingProducer;
    missingProducer.AddPass(std::make_unique<TestPass>("Reader", std::vector<ResourceUsage>{
        {RenderResource::GBufferPosition, RenderResourceUsage::ShaderReadPixel}}, log));
    ExpectInvalid([&] { missingProducer.Compile(); });

    RenderGraph duplicateWriter;
    for (int i = 0; i < 2; ++i)
        duplicateWriter.AddPass(std::make_unique<TestPass>("Writer", std::vector<ResourceUsage>{
            {RenderResource::SSGIRaw, RenderResourceUsage::UnorderedAccess}}, log));
    ExpectInvalid([&] { duplicateWriter.Compile(); });

    RenderGraph duplicateDeclaration;
    duplicateDeclaration.AddPass(std::make_unique<TestPass>("Duplicate", std::vector<ResourceUsage>{
        {RenderResource::ShadowMap, RenderResourceUsage::DepthWrite},
        {RenderResource::ShadowMap, RenderResourceUsage::ShaderReadPixel}}, log));
    ExpectInvalid([&] { duplicateDeclaration.Compile(); });

    RenderGraph cycle;
    cycle.AddPass(std::make_unique<TestPass>("A", std::vector<ResourceUsage>{
        {RenderResource::SSGIRaw, RenderResourceUsage::ShaderReadCompute},
        {RenderResource::SSGIFiltered, RenderResourceUsage::UnorderedAccess}}, log));
    cycle.AddPass(std::make_unique<TestPass>("B", std::vector<ResourceUsage>{
        {RenderResource::SSGIFiltered, RenderResourceUsage::ShaderReadCompute},
        {RenderResource::SSGIRaw, RenderResourceUsage::UnorderedAccess}}, log));
    ExpectInvalid([&] { cycle.Compile(); });
}
