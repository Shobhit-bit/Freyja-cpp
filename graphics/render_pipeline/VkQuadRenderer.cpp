struct QuadRenderer: public Renderer{
    QuadRenderer(VulkanRenderContext& ctx,const std::vector<VulkanTexture>& textures,const std::vector<VulkanTexture>& outputs = {} , RenderPass screenRenderPass = RenderPass()) : Renderer(ctx){
        const PipelineInfo pINfo = initRenderPass(PipelineINfo {},outputs,screenRenderPass,ctx.screenRenderPass_NoDepth);
        uint32_t vertexBufferSize = MAX_QUADS * 6 * sizeof(vertexData);
        const size_t imgCOunt = ctx.vkDev.swapchainImages.size();
        descriptorSets_.resize(imgCount);
        storages_.resize(imgCount);
        DescriptorSetInfo dsInfo = {.buffers = {storageBufferAttachment(VulkanBuffer{},0,vertexBufferSize,VK_SHADER_STAGE_VERTEX_BIT)},.textureArrays = {fdsTextureArrayAttachment(textures)}};

