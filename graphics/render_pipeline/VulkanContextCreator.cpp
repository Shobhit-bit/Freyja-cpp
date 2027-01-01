struct VulkanContextCreator{
    VulkanInstance& instance;
    VulkanRenderDevice& vkDev;
    VulkanContextCreator(VulkanInstance& vk,VulkanRenderDevice& dev,void* window,int screenWidth,int screenHeight):instance(vk),vkDev(dev){
        createInstance(&vk.instance);
        if(!setupDebugCallbacks(vk.instance,&vk.messenger,vk.reportCallback) || glfwCreateWindowSurface(vk.instance,(GLFWwindow *)window,nullptr,&vk.surface) || !initVulkanRenderDevice3(vk,dev,screenWidth,screenHeight))
            exit(EXIT_FAILURE);
    }
    ~VulkanContextCreator(){
        destroyVulkanREnderDevice(vkDev);
        destroyVulkanINstance(instance);
    }
};
struct Renderer{
    Renderer(VulkanRenderContext& c);
    virtual void fillCommandBuffer(VkCommandBuffer cmdBuffer,size_t currentImage,VkFramebuffer fb = VK_NULL_HANDLE,VkRenderPass rp = VK_NULL_HANDLE) = 0;
    virtual void updateBuffers(size_t currentImage) {}};
struct RenderItem{
    Renderer& renderer_;
    bool enabled_ = true;
    bool useDepth_ = true;
    explicit RenderItem(Renderer& r,bool useDepth = true)
        : renderer_(r)
        ,useDepth_(useDepth)
        {}
};
struct VulkanRenderContext{
    VulkanInstance vk;
    VulkanRenderDevice vkDev;
    VulkanContextCreator ctxCreator;
    VulkanResources resources;
    std:: vector<RenderItem> onScreenRenderers_;
    VulkanTexture depthTexture;
    RenderPass screenRenderPass;
    RenderPass acreenRenderPass_NoDepth;
    RenderPass clearRenderPass,finalRenderPass;
    std::vector<VkFramebuffer> swapchainFramebuffers;
    std::vector<VkFramebuffer> swapchainFramebuffers_NoDepth;
    VulkanRenderContext(void* window,uint32_t screenWidth,uint32_t screenHeight) : ctxCreator(vk,vkDev,window,screenWidth,screenHeight),resources(vkDev),depthTexture(resources.addDepthTexture(0,0,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)),screenRenderPass(resources.addFullScreenPass()),screenRenderPass_NpDepth(resources.addFullScreenPass(false)),finalRenderPass(resources.addFullScreenPass(true,RenderPassCreateInfo{.clearColor_=false,.clearDepth_=false,.flags_=eRenderPassBit_Last})),clearRenderPass(resources.addFullScreenPass(true,RenderPassCreateInfo{.clearColor_ = true,.clearDepth_ = true,.flags_= eRenderPassBit_First})),swapchainFramebuffer(resources.addFrameBuffers(screenRenderPass.handle,depthTexture.image.imageView)),swapchainFramebuffers_NoDepth(resources.addFraneBuffers(screenRenderPass_NoDepth.handle))
    {}
    void updateBuffers(uint32_T imageIndex){
        for(auto& r:onScreenRenderers_)
            if(r.enabled_)
                r.renderer_.updateBuffers(imageIndex);
    }
    void beginRenderPass(VkCommandBuffer cmdBuffer,VkRenderPass pass,size_t currentImage,const VkRect2D area,VkFramebuffer fb = VK_NULL_HANDLE,uint32_t clearValueCount = 0,const VkClearValue* clearValues = nullptr){
        const VkRenderPassBeginInfo renderPassInfo = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,.renderPass = pass,.framebuffer = (fb != VK_NULL_HANDLE) ? fb:swapchainFramebuffers[currentImage],.renderArea = area,.clearValueCount = clearValueCount,.pClearValues = clearValues};
        vkCmdBeginRenderPass(cmdBuffer,&renderPassInfo,VK_SUBPASS_CONTENTS_INLINE);}};
void VulkanRenderContext::composeFrame(VkCOmmandBuffer commandBuffer,uint32_t imageIndex){
    const VkRect2D defaultScreenRect{.offset ={0,0},.extent = {.width = vkDev.framebufferWidth,.height = vkDev.framebufferHeight}};
    static const VkClearValue defaultClearValues[] = {VkClearValue{.color ={1.f,1.f,1.f,1.f}},VkClearValue{.depthStencil = {1.f,0}}};
    beginRenderPass(commandBuffer,clearRenderPass.handle,imageIndex,defaultScreenRect,VK_NULL_HANDLE,2u,defaultCLearValues);
    vkCmdEndRenderPass(commandBuffer);
    for(auto& r:onScreenRenders_)
        if(r.enabled_){
            RenderPass rp = r.useDepth_ ? screenRenderPass : screenRenderPass_NoDepth;
        vkFramebuffer fb = (r.useDepth_ ? swapchainFramebuffers: swapchainFrameBuffers_NoDepth)[imageIndex];
        if(r.renderer_.renderPass_.handle != VK_NULL_HANDLE)
            rp = r.renderer_.renderPass_;
        if(r.renderer_.framebuffer_ !=VK_NULL_HANDLE)
            fb = r.renderer_.framebuffer_;
        r.renderer_fillCommandBuffer(commandBuffer,imageIndex,fb,rp.handle);}
    beginRender{ass(commandBuffer,finalRenderPass.handle,imageIndex,defaultScreenRect);
    vkCmdEndRenderPass(commandBuffer);
    }


