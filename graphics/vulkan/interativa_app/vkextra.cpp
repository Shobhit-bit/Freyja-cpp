static uint32_t bytesPerTexFormat(VkFormat fmt){
    switch(fmt){
        case VK_FORMAT_R8_UNORM:
        case VK_FORMAT_R8_SNORM: return 1;
        case VK_FORMAT_R16_SFLOAT: return 2;
        case VK_FORMAT_R16G16B16A16_SFLOAT: return 8;
        case VK_FORMAT_R32G32B32A32_SFLOAT: return 16;
        default: return 4;}}   // R8G8B8A8, R16G16, R32 ...
static bool createImageLayers(VkDevice device,VkPhysicalDevice physicalDevice,uint32_t width,uint32_t height,VkFormat format,VkImageTiling tiling,VkImageUsageFlags usage,VkMemoryPropertyFlags properties,VkImage& image,VkDeviceMemory& imageMemory,uint32_t layerCount,VkImageCreateFlags flags){
    const VkImageCreateInfo imageInfo = {.sType=VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,.pNext=nullptr,.flags=flags,.imageType=VK_IMAGE_TYPE_2D,.format=format,.extent=VkExtent3D{.width=width,.height=height,.depth=1},.mipLevels=1,.arrayLayers=layerCount,.samples=VK_SAMPLE_COUNT_1_BIT,.tiling=tiling,.usage=usage,.sharingMode=VK_SHARING_MODE_EXCLUSIVE,.queueFamilyIndexCount=0,.pQueueFamilyIndices=nullptr,.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED};
    VK_CHECK(vkCreateImage(device,&imageInfo,nullptr,&image));
    VkMemoryRequirements memRequirements;
    vkGetImageMemoryRequirements(device,image,&memRequirements);
    const VkMemoryAllocateInfo ai = {.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.pNext=nullptr,.allocationSize=memRequirements.size,.memoryTypeIndex = findMemoryType(physicalDevice,memRequirements.memoryTypeBits,properties)};
    VK_CHECK(vkAllocateMemory(device,&ai,nullptr,&imageMemory));
    VK_CHECK(vkBindImageMemory(device,image,imageMemory,0));
    return true;}
static void copyBufferToImageLayers(VulkanRenderDevice& vkDev,VkBuffer buffer,VkImage image,uint32_t width,uint32_t height,uint32_t layerCount,VkDeviceSize layerSize){
    std::vector<VkBufferImageCopy> regions(layerCount);
    for(uint32_t l=0;l<layerCount;l++)
        regions[l] = VkBufferImageCopy{.bufferOffset = l*layerSize,.bufferRowLength=0,.bufferImageHeight=0,.imageSubresource=VkImageSubresourceLayers{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,.mipLevel=0,.baseArrayLayer=l,.layerCount=1},.imageOffset=VkOffset3D{0,0,0},.imageExtent=VkExtent3D{width,height,1}};
    VkCommandBuffer commandBuffer = beginSingleTimeCommands(vkDev);
    vkCmdCopyBufferToImage(commandBuffer,buffer,image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,layerCount,regions.data());
    endSingleTimeCommands(vkDev,commandBuffer);}
// used by createFontTexture() (ImGui)
bool createTextureImageFromData(VulkanRenderDevice& vkDev,VkImage& textureImage,VkDeviceMemory& textureImageMemory,void* imageData,uint32_t texWidth,uint32_t texHeight,VkFormat texFormat,uint32_t layerCount = 1,VkImageCreateFlags flags = 0){
    const VkDeviceSize layerSize = (VkDeviceSize)texWidth * texHeight * bytesPerTexFormat(texFormat);
    const VkDeviceSize imageSize = layerSize * layerCount;
    VkBuffer stagingBuffer;
    VkDeviceMemory stagingMemory;
    createBuffer(vkDev.device,vkDev.physicalDevice,imageSize,VK_BUFFER_USAGE_TRANSFER_SRC_BIT,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,stagingBuffer,stagingMemory);
    void* data;
    vkMapMemory(vkDev.device,stagingMemory,0,imageSize,0,&data);
    memcpy(data,imageData,static_cast<size_t>(imageSize));
    vkUnmapMemory(vkDev.device,stagingMemory);
    createImageLayers(vkDev.device,vkDev.physicalDevice,texWidth,texHeight,texFormat,VK_IMAGE_TILING_OPTIMAL,VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,textureImage,textureImageMemory,layerCount,flags);
    transitionImageLayout(vkDev,textureImage,texFormat,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,layerCount);
    copyBufferToImageLayers(vkDev,stagingBuffer,textureImage,texWidth,texHeight,layerCount,layerSize);
    transitionImageLayout(vkDev,textureImage,texFormat,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,layerCount);
    vkDestroyBuffer(vkDev.device,stagingBuffer,nullptr);
    vkFreeMemory(vkDev.device,stagingMemory,nullptr);
    return true;}
// equirectangular .hdr -> 6-face cube map (R32G32B32A32_SFLOAT), used by CubeRenderer
bool createCubeTextureImage(VulkanRenderDevice& vkDev,const char* fileName,VkImage& textureImage,VkDeviceMemory& textureImageMemory){
    int w,h,comp;
    float* img = stbi_loadf(fileName,&w,&h,&comp,4);
    if(!img){
        printf("Failed to load [%s] texture\n",fileName);
        return false;}
    const int N = w/4;
    std::vector<float> faces((size_t)6*N*N*4);
    auto texel = [&](int x,int y)->const float*{
        x = ((x % w) + w) % w;
        y = std::min(std::max(y,0),h-1);
        return &img[((size_t)y*w + x)*4];};
    auto sample = [&](glm::vec3 d,float* out){
        d = glm::normalize(d);
        const float u = atan2f(d.z,d.x)/(2.0f*glm::pi<float>()) + 0.5f;
        const float v = acosf(std::min(std::max(d.y,-1.0f),1.0f))/glm::pi<float>();
        const float x = u*w - 0.5f, y = v*h - 0.5f;
        const int x0 = (int)floorf(x), y0 = (int)floorf(y);
        const float fx = x - x0, fy = y - y0;
        for(int c=0;c<4;c++){
            const float top = texel(x0,y0)[c]*(1-fx) + texel(x0+1,y0)[c]*fx;
            const float bot = texel(x0,y0+1)[c]*(1-fx) + texel(x0+1,y0+1)[c]*fx;
            out[c] = top*(1-fy) + bot*fy;}};
    for(int f=0;f<6;f++)
        for(int j=0;j<N;j++)
            for(int i=0;i<N;i++){
                const float a = 2.0f*(i+0.5f)/N - 1.0f;
                const float b = 2.0f*(j+0.5f)/N - 1.0f;
                glm::vec3 d;
                switch(f){   // +X,-X,+Y,-Y,+Z,-Z (Vulkan cube face order)
                    case 0: d = glm::vec3( 1,-b,-a); break;
                    case 1: d = glm::vec3(-1,-b, a); break;
                    case 2: d = glm::vec3( a, 1, b); break;
                    case 3: d = glm::vec3( a,-1,-b); break;
                    case 4: d = glm::vec3( a,-b, 1); break;
                    default: d = glm::vec3(-a,-b,-1); break;}
                sample(d,&faces[(((size_t)f*N + j)*N + i)*4]);}
    stbi_image_free(img);
    return createTextureImageFromData(vkDev,textureImage,textureImageMemory,faces.data(),N,N,VK_FORMAT_R32G32B32A32_SFLOAT,6,VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT);}
