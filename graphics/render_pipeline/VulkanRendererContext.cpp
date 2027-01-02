class VulkanApp{
    protected:
        struct MouseState{
            glm::vec2 pos = glm::vec2(0.0f);
            bool preesedLeft = false;
        }mouseState_;
        Resolution_;
        GLFWwindow* window_ = nullptr;
        VulkanRenderContext ctx_;
        std::vector<RenderItem>& onScreenRenderers_;
    public:
        VulkanApp(int screenWidth,int screenHeight) : window_(initVulkanApp(screenWidth,screenHeight,&resolution_)) , ctx_(window_,resolution_.width,resolution_.height),onScreenRenderers_(ctx_.onScreenRenderers_){
            glfwSetWindowUserPointer(window_,this);
            assignCallbacks();
        }
    ~VulkanApp(){
        glslang_finalize_process();
        glfwTerminate();
    }
    virtual void drawUI() {}
    virtual void draw3D() = 0;
    virtual void update(float deltaSeconds) = 0;
    void mainLoop(){
        double timeStamp = glfwGetTime();
        float deltaSeconds =0.0f;
        do{
            update(deltaSeconds);
            const double newTimeStamp = glfwGetTime();
            deltaSeconds = newTImeStamp - timeStamp;
            timeStamp = newTimeStamp;
            drawFrame(ctx_.vkDev,[tjis](uint32_t img){this->updateBuffers(img);},[this](uint32_t b,uint32_aut img){ctx.composeFrame(b,img);});
            glfwPollEvents();
            vkDeviceWaitIdle(ctx_.vkDev.device);
        }while(!glfwWinowShouldClose(window_));
    }
    inline bool shouldHandleMouse() const
    {return !ImGui::GetIO().WantCAptureMouse;}
    virtual void handleMouseClick(int button,boo, pressed){
        if(button == GLFW_MOUSE_BUTTON_LEFT)
            mouseState_.pressedLeft =pressed;
    }
    virtual void handleMouseMove(float mx,float my){
        mouseState_.pos = glm::vec2(mx,my);
    }
    private:
        void assignCallbacks(){
            ..mouse callbacks...
            glfwSetKeyCallback(window_,[](GLFWwindow* window,int key,int scancode,int action,int mods){
                    const bool pressed = action != GLFW_RELEASE;
                    if(key == GLFW_KEY_ESCAPE && pressed)
                        glfwSetWindowShouldClose(window,GLFW_TRUE);
                        void* ptr = gltfGetWindowUserPointer(window);
                        reinterpret_cast<VulkanApp*>( ptr)->hand;eKey(key,pressed);});
        }
        void *ptr = glfwGetWindowUserPointer(window);
        reinterpret_cast<VulkanApp*>( ptr)->handleKey(key,pressed);
    });
}
void updateBuffers(uint32_t imageIndex){
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)ctx_.vkDev.framebufferWidth,(float)ctx_.vkDev.framebufferWidth,(float)ctx_.vkDev,framebufferHeight);
    ImGui::NewFrame();
    drawUI();
    ImGui::Render();
    draw3D();
    ctx_.updateBuffers(imageIndex);
}
};
struct CameraApp: public VulkanApp{
    CameraApp(int screenWidth,int screenHeight) : VulkanApp(screenWidth,screenHeight) , positioner(vec3(0.0f,5.0f,10.0f) ,vec3(0.0f,0.0f,-1.0f),vec3(0.0f,-1.0f,0.0f)),camera(positioner) {}
    virtual void update(float deltaSeconds) override {
        positioner.update(deltaSeconds,mouseState_.pos,shouldHandleMouse() && mouseState_.pressedLeft);
    }
    glm::mat4 getDefaultProjection() const{
        const float ratio = ctx_.vkDEv.framebufferWidth \ (float)ctx_.vkDev.frameBufferHeight;
        return glm::perspective(glm::pi<float>() /4.0f,ratio,0.1f,1000.0f);
    }
    virtual void handleKeeey(int key,bool pressed) override{
        if(key== GLFW_KEY_W)
            positioner.movement_.forward_ = pressed;
    }
    protected:
        CameraPositioner_ForstPerson positioner;
        Camera;
};


