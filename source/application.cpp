#include "application.hpp"

#include <array>
#include <fstream>
#include <vector>
#include <iostream>
#include <cstring>
#include <cmath>

#include <imgui.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace application {

// ====================== Данные ======================
struct Vertex {
    glm::vec3 pos;
    glm::vec3 normal;
    glm::vec3 color;
};

// 24 вершины — правильные нормали по граням
static const std::array<Vertex, 24> vertices = {{
    // Задняя (-Z)
    {{-1.0f, -0.5f, -0.4f}, { 0.0f,  0.0f, -1.0f}, {0.9f, 0.2f, 0.2f}},
    {{ 1.0f, -0.5f, -0.4f}, { 0.0f,  0.0f, -1.0f}, {0.2f, 0.9f, 0.2f}},
    {{ 1.0f,  0.5f, -0.4f}, { 0.0f,  0.0f, -1.0f}, {0.2f, 0.2f, 0.9f}},
    {{-1.0f,  0.5f, -0.4f}, { 0.0f,  0.0f, -1.0f}, {0.9f, 0.9f, 0.2f}},

    // Передняя (+Z)
    {{-1.0f, -0.5f,  0.4f}, { 0.0f,  0.0f,  1.0f}, {0.9f, 0.2f, 0.9f}},
    {{ 1.0f, -0.5f,  0.4f}, { 0.0f,  0.0f,  1.0f}, {0.2f, 0.9f, 0.9f}},
    {{ 1.0f,  0.5f,  0.4f}, { 0.0f,  0.0f,  1.0f}, {1.0f, 1.0f, 1.0f}},
    {{-1.0f,  0.5f,  0.4f}, { 0.0f,  0.0f,  1.0f}, {0.6f, 0.6f, 0.6f}},

    // Левая (-X)
    {{-1.0f, -0.5f, -0.4f}, {-1.0f,  0.0f,  0.0f}, {0.9f, 0.2f, 0.2f}},
    {{-1.0f,  0.5f, -0.4f}, {-1.0f,  0.0f,  0.0f}, {0.9f, 0.9f, 0.2f}},
    {{-1.0f,  0.5f,  0.4f}, {-1.0f,  0.0f,  0.0f}, {0.6f, 0.6f, 0.6f}},
    {{-1.0f, -0.5f,  0.4f}, {-1.0f,  0.0f,  0.0f}, {0.9f, 0.2f, 0.9f}},

    // Правая (+X)
    {{ 1.0f, -0.5f, -0.4f}, { 1.0f,  0.0f,  0.0f}, {0.2f, 0.9f, 0.2f}},
    {{ 1.0f, -0.5f,  0.4f}, { 1.0f,  0.0f,  0.0f}, {0.2f, 0.9f, 0.9f}},
    {{ 1.0f,  0.5f,  0.4f}, { 1.0f,  0.0f,  0.0f}, {1.0f, 1.0f, 1.0f}},
    {{ 1.0f,  0.5f, -0.4f}, { 1.0f,  0.0f,  0.0f}, {0.2f, 0.2f, 0.9f}},

    // Нижняя (-Y)
    {{-1.0f, -0.5f, -0.4f}, { 0.0f, -1.0f,  0.0f}, {0.9f, 0.2f, 0.2f}},
    {{ 1.0f, -0.5f, -0.4f}, { 0.0f, -1.0f,  0.0f}, {0.2f, 0.9f, 0.2f}},
    {{ 1.0f, -0.5f,  0.4f}, { 0.0f, -1.0f,  0.0f}, {0.2f, 0.9f, 0.9f}},
    {{-1.0f, -0.5f,  0.4f}, { 0.0f, -1.0f,  0.0f}, {0.9f, 0.2f, 0.9f}},

    // Верхняя (+Y)
    {{-1.0f,  0.5f, -0.4f}, { 0.0f,  1.0f,  0.0f}, {0.9f, 0.9f, 0.2f}},
    {{-1.0f,  0.5f,  0.4f}, { 0.0f,  1.0f,  0.0f}, {0.6f, 0.6f, 0.6f}},
    {{ 1.0f,  0.5f,  0.4f}, { 0.0f,  1.0f,  0.0f}, {1.0f, 1.0f, 1.0f}},
    {{ 1.0f,  0.5f, -0.4f}, { 0.0f,  1.0f,  0.0f}, {0.2f, 0.2f, 0.9f}},
}};

static const std::array<uint16_t, 36> indices = {{
     0,  1,  2,   2,  3,  0,
     4,  5,  6,   6,  7,  4,
     8,  9, 10,  10, 11,  8,
    12, 13, 14,  14, 15, 12,
    16, 17, 18,  18, 19, 16,
    20, 21, 22,  22, 23, 20
}};

static const std::array<uint16_t, 24> edge_indices = {{
    0,1, 1,2, 2,3, 3,0,
    4,5, 5,6, 6,7, 7,4,
    0,4, 1,5, 2,6, 3,7
}};

// ====================== Состояние ======================
struct Camera {
    glm::vec3 position = {0.0f, 1.5f, 6.0f};
    float yaw   = -90.0f;
    float pitch = -10.0f;
    float fov   =  45.0f;
};

static Camera camera;

// Directional
static glm::vec3 lightDir       = {-0.4f, -1.0f, -0.3f};
static glm::vec3 lightColor     = {1.0f, 0.95f, 0.9f};
static float     lightIntensity = 0.8f;

// Ambient
static glm::vec3 ambientColor     = {0.10f, 0.10f, 0.14f};
static float     ambientIntensity = 0.12f;

// Material
static glm::vec3 albedo        = {0.85f, 0.40f, 0.25f};
static glm::vec3 specularColor = {1.0f, 1.0f, 1.0f};
static float     shininess     = 64.0f;

// Object transform
static float rotation_x = 20.0f;
static float rotation_y = 30.0f;
static float rotation_z = 0.0f;
static float scale      = 1.0f;
static float translate_x = 0.0f;
static float translate_y = 0.0f;
static float translate_z = 0.0f;

// ---------- Point lights (фиксированное количество) ----------
struct PointLightCPU {
    glm::vec3 position;
    float     intensity;
    glm::vec3 color;
    float     _pad = 0.0f;
};

static constexpr int MAX_POINT_LIGHTS = 2;
static PointLightCPU pointLights[MAX_POINT_LIGHTS] = {
    { {-2.0f, 1.5f,  1.5f}, 3.0f, {1.0f, 0.6f, 0.3f}, 0.0f },
    { { 2.0f, 1.0f, -1.0f}, 2.5f, {0.3f, 0.6f, 1.0f}, 0.0f }
};
static int pointCount = 2;

// ---------- Spot light (фиксированное количество) ----------
struct SpotLightCPU {
    glm::vec3 position;
    float     intensity;
    glm::vec3 color;
    float     innerCutoff;   // cos(inner)
    glm::vec3 direction;
    float     outerCutoff;   // cos(outer)
};

static constexpr int MAX_SPOT_LIGHTS = 1;
static SpotLightCPU spotLights[MAX_SPOT_LIGHTS] = {
    {
        {0.0f, 3.5f, 0.0f},          // position
        4.0f,                        // intensity
        {0.9f, 0.95f, 1.0f},         // color
        std::cos(glm::radians(12.0f)), // innerCutoff
        {0.0f, -1.0f, 0.0f},         // direction
        std::cos(glm::radians(25.0f))  // outerCutoff
    }
};
static int spotCount = 1;

// UI helpers for spot angles (в градусах)
static float spotInnerDeg = 12.0f;
static float spotOuterDeg = 25.0f;

// ====================== Vulkan ресурсы ======================
static VkBuffer       vertex_buffer = VK_NULL_HANDLE;
static VmaAllocation  vertex_alloc  = VK_NULL_HANDLE;
static VkBuffer       index_buffer  = VK_NULL_HANDLE;
static VmaAllocation  index_alloc   = VK_NULL_HANDLE;
static VkBuffer       edge_index_buffer = VK_NULL_HANDLE;
static VmaAllocation  edge_index_alloc  = VK_NULL_HANDLE;

static VkBuffer       uniform_buffer = VK_NULL_HANDLE;
static VmaAllocation  uniform_alloc  = VK_NULL_HANDLE;
static void*          uniform_mapped = nullptr;

static VkBuffer       point_ssbo = VK_NULL_HANDLE;
static VmaAllocation  point_ssbo_alloc = VK_NULL_HANDLE;
static void*          point_ssbo_mapped = nullptr;

static VkBuffer       spot_ssbo = VK_NULL_HANDLE;
static VmaAllocation  spot_ssbo_alloc = VK_NULL_HANDLE;
static void*          spot_ssbo_mapped = nullptr;

static VkDescriptorSetLayout descriptor_set_layout = VK_NULL_HANDLE;
static VkDescriptorPool      descriptor_pool       = VK_NULL_HANDLE;
static VkDescriptorSet       descriptor_set        = VK_NULL_HANDLE;

static VkShaderModule vert_module = VK_NULL_HANDLE;
static VkShaderModule frag_module = VK_NULL_HANDLE;
static VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
static VkPipeline       pipeline        = VK_NULL_HANDLE;
static VkPipeline       pipeline_wire   = VK_NULL_HANDLE;

// UBO structure (must match shader)
struct UniformBufferObject {
    glm::vec3 lightDir;
    float     lightIntensity;

    glm::vec3 lightColor;
    float     ambientIntensity;

    glm::vec3 ambientColor;
    float     shininess;

    glm::vec3 albedo;
    float     _pad0;

    glm::vec3 specularColor;
    float     _pad1;

    glm::vec3 viewPos;
    int       pointCount;

    int       spotCount;
    float     _pad2;
    float     _pad3;
    float     _pad4;
};

// ====================== Helpers ======================
static std::vector<char> readFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::ate | std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("failed to open file: " + filename);
    }
    size_t size = file.tellg();
    std::vector<char> buffer(size);
    file.seekg(0);
    file.read(buffer.data(), size);
    return buffer;
}

static VkShaderModule createShaderModule(const std::vector<char>& code) {
    VkShaderModuleCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    info.codeSize = code.size();
    info.pCode = reinterpret_cast<const uint32_t*>(code.data());

    VkShaderModule module;
    if (vkCreateShaderModule(graphics::internal::context.device, &info, nullptr, &module) != VK_SUCCESS) {
        throw std::runtime_error("failed to create shader module");
    }
    return module;
}

static void createBuffers() {
    auto& ctx = graphics::internal::context;

    // Vertex
    {
        VkBufferCreateInfo bufInfo{};
        bufInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufInfo.size = sizeof(vertices);
        bufInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;

        VmaAllocationCreateInfo allocInfo{};
        allocInfo.usage = VMA_MEMORY_USAGE_CPU_TO_GPU;

        vmaCreateBuffer(ctx.allocator, &bufInfo, &allocInfo, &vertex_buffer, &vertex_alloc, nullptr);

        void* data;
        vmaMapMemory(ctx.allocator, vertex_alloc, &data);
        memcpy(data, vertices.data(), sizeof(vertices));
        vmaUnmapMemory(ctx.allocator, vertex_alloc);
    }

    // Index
    {
        VkBufferCreateInfo bufInfo{};
        bufInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufInfo.size = sizeof(indices);
        bufInfo.usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT;

        VmaAllocationCreateInfo allocInfo{};
        allocInfo.usage = VMA_MEMORY_USAGE_CPU_TO_GPU;

        vmaCreateBuffer(ctx.allocator, &bufInfo, &allocInfo, &index_buffer, &index_alloc, nullptr);

        void* data;
        vmaMapMemory(ctx.allocator, index_alloc, &data);
        memcpy(data, indices.data(), sizeof(indices));
        vmaUnmapMemory(ctx.allocator, index_alloc);
    }

    // Edge index
    {
        VkBufferCreateInfo bufInfo{};
        bufInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufInfo.size = sizeof(edge_indices);
        bufInfo.usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT;

        VmaAllocationCreateInfo allocInfo{};
        allocInfo.usage = VMA_MEMORY_USAGE_CPU_TO_GPU;

        vmaCreateBuffer(ctx.allocator, &bufInfo, &allocInfo, &edge_index_buffer, &edge_index_alloc, nullptr);

        void* data;
        vmaMapMemory(ctx.allocator, edge_index_alloc, &data);
        memcpy(data, edge_indices.data(), sizeof(edge_indices));
        vmaUnmapMemory(ctx.allocator, edge_index_alloc);
    }

    // Uniform buffer
    {
        VkBufferCreateInfo bufInfo{};
        bufInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufInfo.size = sizeof(UniformBufferObject);
        bufInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;

        VmaAllocationCreateInfo allocInfo{};
        allocInfo.usage = VMA_MEMORY_USAGE_CPU_TO_GPU;
        allocInfo.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT;

        VmaAllocationInfo out{};
        vmaCreateBuffer(ctx.allocator, &bufInfo, &allocInfo, &uniform_buffer, &uniform_alloc, &out);
        uniform_mapped = out.pMappedData;
    }

    // Point lights SSBO
    {
        VkBufferCreateInfo bufInfo{};
        bufInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufInfo.size = sizeof(PointLightCPU) * MAX_POINT_LIGHTS;
        bufInfo.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;

        VmaAllocationCreateInfo allocInfo{};
        allocInfo.usage = VMA_MEMORY_USAGE_CPU_TO_GPU;
        allocInfo.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT;

        VmaAllocationInfo out{};
        vmaCreateBuffer(ctx.allocator, &bufInfo, &allocInfo, &point_ssbo, &point_ssbo_alloc, &out);
        point_ssbo_mapped = out.pMappedData;
    }

    // Spot lights SSBO
    {
        VkBufferCreateInfo bufInfo{};
        bufInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufInfo.size = sizeof(SpotLightCPU) * MAX_SPOT_LIGHTS;
        bufInfo.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;

        VmaAllocationCreateInfo allocInfo{};
        allocInfo.usage = VMA_MEMORY_USAGE_CPU_TO_GPU;
        allocInfo.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT;

        VmaAllocationInfo out{};
        vmaCreateBuffer(ctx.allocator, &bufInfo, &allocInfo, &spot_ssbo, &spot_ssbo_alloc, &out);
        spot_ssbo_mapped = out.pMappedData;
    }
}

static void createDescriptors() {
    auto& ctx = graphics::internal::context;

    // Layout: 0 = UBO, 1 = Point SSBO, 2 = Spot SSBO
    VkDescriptorSetLayoutBinding bindings[3]{};

    bindings[0].binding = 0;
    bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    bindings[0].descriptorCount = 1;
    bindings[0].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    bindings[1].binding = 1;
    bindings[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    bindings[1].descriptorCount = 1;
    bindings[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    bindings[2].binding = 2;
    bindings[2].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    bindings[2].descriptorCount = 1;
    bindings[2].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = 3;
    layoutInfo.pBindings = bindings;

    if (vkCreateDescriptorSetLayout(ctx.device, &layoutInfo, nullptr, &descriptor_set_layout) != VK_SUCCESS) {
        throw std::runtime_error("failed to create descriptor set layout");
    }

    // Pool
    VkDescriptorPoolSize poolSizes[2]{};
    poolSizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    poolSizes[0].descriptorCount = 1;
    poolSizes[1].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    poolSizes[1].descriptorCount = 2;

    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = 2;
    poolInfo.pPoolSizes = poolSizes;
    poolInfo.maxSets = 1;

    if (vkCreateDescriptorPool(ctx.device, &poolInfo, nullptr, &descriptor_pool) != VK_SUCCESS) {
        throw std::runtime_error("failed to create descriptor pool");
    }

    // Allocate set
    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = descriptor_pool;
    allocInfo.descriptorSetCount = 1;
    allocInfo.pSetLayouts = &descriptor_set_layout;

    if (vkAllocateDescriptorSets(ctx.device, &allocInfo, &descriptor_set) != VK_SUCCESS) {
        throw std::runtime_error("failed to allocate descriptor set");
    }

    // Write descriptors
    VkDescriptorBufferInfo uboInfo{};
    uboInfo.buffer = uniform_buffer;
    uboInfo.offset = 0;
    uboInfo.range = sizeof(UniformBufferObject);

    VkDescriptorBufferInfo pointInfo{};
    pointInfo.buffer = point_ssbo;
    pointInfo.offset = 0;
    pointInfo.range = sizeof(PointLightCPU) * MAX_POINT_LIGHTS;

    VkDescriptorBufferInfo spotInfo{};
    spotInfo.buffer = spot_ssbo;
    spotInfo.offset = 0;
    spotInfo.range = sizeof(SpotLightCPU) * MAX_SPOT_LIGHTS;

    VkWriteDescriptorSet writes[3]{};

    writes[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writes[0].dstSet = descriptor_set;
    writes[0].dstBinding = 0;
    writes[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    writes[0].descriptorCount = 1;
    writes[0].pBufferInfo = &uboInfo;

    writes[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writes[1].dstSet = descriptor_set;
    writes[1].dstBinding = 1;
    writes[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    writes[1].descriptorCount = 1;
    writes[1].pBufferInfo = &pointInfo;

    writes[2].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writes[2].dstSet = descriptor_set;
    writes[2].dstBinding = 2;
    writes[2].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    writes[2].descriptorCount = 1;
    writes[2].pBufferInfo = &spotInfo;

    vkUpdateDescriptorSets(ctx.device, 3, writes, 0, nullptr);
}

static void createPipeline() {
    auto& ctx = graphics::internal::context;

    auto vertCode = readFile("shaders/cube.vert.spv");
    auto fragCode = readFile("shaders/cube.frag.spv");
    vert_module = createShaderModule(vertCode);
    frag_module = createShaderModule(fragCode);

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert_module;
    stages[0].pName = "main";

    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag_module;
    stages[1].pName = "main";

    // Vertex input
    VkVertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = sizeof(Vertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    VkVertexInputAttributeDescription attrs[3]{};
    attrs[0].location = 0;
    attrs[0].binding = 0;
    attrs[0].format = VK_FORMAT_R32G32B32_SFLOAT;
    attrs[0].offset = offsetof(Vertex, pos);

    attrs[1].location = 1;
    attrs[1].binding = 0;
    attrs[1].format = VK_FORMAT_R32G32B32_SFLOAT;
    attrs[1].offset = offsetof(Vertex, normal);

    attrs[2].location = 2;
    attrs[2].binding = 0;
    attrs[2].format = VK_FORMAT_R32G32B32_SFLOAT;
    attrs[2].offset = offsetof(Vertex, color);

    VkPipelineVertexInputStateCreateInfo vertexInput{};
    vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInput.vertexBindingDescriptionCount = 1;
    vertexInput.pVertexBindingDescriptions = &binding;
    vertexInput.vertexAttributeDescriptionCount = 3;
    vertexInput.pVertexAttributeDescriptions = attrs;

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.cullMode = VK_CULL_MODE_NONE;
    rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo depthStencil{};
    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable = VK_TRUE;
    depthStencil.depthWriteEnable = VK_TRUE;
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                          VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;

    VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = 2;
    dynamicState.pDynamicStates = dynamicStates;

    // Push constants: model + viewProj = 128 bytes
    VkPushConstantRange pushRange{};
    pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    pushRange.offset = 0;
    pushRange.size = sizeof(glm::mat4) * 2;

    VkPipelineLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    layoutInfo.setLayoutCount = 1;
    layoutInfo.pSetLayouts = &descriptor_set_layout;
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges = &pushRange;

    if (vkCreatePipelineLayout(ctx.device, &layoutInfo, nullptr, &pipeline_layout) != VK_SUCCESS) {
        throw std::runtime_error("failed to create pipeline layout");
    }

    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = stages;
    pipelineInfo.pVertexInputState = &vertexInput;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pDepthStencilState = &depthStencil;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.pDynamicState = &dynamicState;
    pipelineInfo.layout = pipeline_layout;
    pipelineInfo.renderPass = ctx.render_pass;
    pipelineInfo.subpass = 0;

    if (vkCreateGraphicsPipelines(ctx.device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline) != VK_SUCCESS) {
        throw std::runtime_error("failed to create graphics pipeline");
    }

    // Wireframe
    rasterizer.polygonMode = VK_POLYGON_MODE_LINE;
    rasterizer.lineWidth = 1.5f;

    VkPipelineInputAssemblyStateCreateInfo inputAssemblyWire = inputAssembly;
    inputAssemblyWire.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST;

    pipelineInfo.pInputAssemblyState = &inputAssemblyWire;
    pipelineInfo.pRasterizationState = &rasterizer;

    if (vkCreateGraphicsPipelines(ctx.device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline_wire) != VK_SUCCESS) {
        throw std::runtime_error("failed to create wireframe pipeline");
    }
}

// ====================== Public API ======================
bool initialize() {
    try {
        createBuffers();
        createDescriptors();
        createPipeline();
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize application: " << e.what() << std::endl;
        return false;
    }
    return true;
}

void shutdown() {
    auto& ctx = graphics::internal::context;
    vkQueueWaitIdle(ctx.graphics_queue);

    if (pipeline) vkDestroyPipeline(ctx.device, pipeline, nullptr);
    if (pipeline_wire) vkDestroyPipeline(ctx.device, pipeline_wire, nullptr);
    if (pipeline_layout) vkDestroyPipelineLayout(ctx.device, pipeline_layout, nullptr);
    if (vert_module) vkDestroyShaderModule(ctx.device, vert_module, nullptr);
    if (frag_module) vkDestroyShaderModule(ctx.device, frag_module, nullptr);

    if (descriptor_pool) vkDestroyDescriptorPool(ctx.device, descriptor_pool, nullptr);
    if (descriptor_set_layout) vkDestroyDescriptorSetLayout(ctx.device, descriptor_set_layout, nullptr);

    if (uniform_buffer) vmaDestroyBuffer(ctx.allocator, uniform_buffer, uniform_alloc);
    if (point_ssbo) vmaDestroyBuffer(ctx.allocator, point_ssbo, point_ssbo_alloc);
    if (spot_ssbo) vmaDestroyBuffer(ctx.allocator, spot_ssbo, spot_ssbo_alloc);
    if (vertex_buffer) vmaDestroyBuffer(ctx.allocator, vertex_buffer, vertex_alloc);
    if (index_buffer)  vmaDestroyBuffer(ctx.allocator, index_buffer, index_alloc);
    if (edge_index_buffer) vmaDestroyBuffer(ctx.allocator, edge_index_buffer, edge_index_alloc);
}

void update([[maybe_unused]] double time) {
    ImGui::Begin("Lab 2 - Camera & Lighting (Blinn-Phong)");

    if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat3("Position##cam", &camera.position.x, -10.0f, 10.0f);
        ImGui::SliderFloat("Yaw##cam",   &camera.yaw,   -180.0f, 180.0f);
        ImGui::SliderFloat("Pitch##cam", &camera.pitch,  -89.0f,  89.0f);
        ImGui::SliderFloat("FOV##cam",   &camera.fov,    15.0f, 120.0f);
    }

    if (ImGui::CollapsingHeader("Object Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat("Rotation X", &rotation_x, -180.0f, 180.0f);
        ImGui::SliderFloat("Rotation Y", &rotation_y, -180.0f, 180.0f);
        ImGui::SliderFloat("Rotation Z", &rotation_z, -180.0f, 180.0f);
        ImGui::SliderFloat("Scale",      &scale,        0.1f,   3.0f);
        ImGui::SliderFloat("Translate X", &translate_x, -5.0f, 5.0f);
        ImGui::SliderFloat("Translate Y", &translate_y, -5.0f, 5.0f);
        ImGui::SliderFloat("Translate Z", &translate_z, -5.0f, 5.0f);
    }

    if (ImGui::CollapsingHeader("Directional Light", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat3("Direction##dir", &lightDir.x, -1.0f, 1.0f);
        ImGui::ColorEdit3("Color##dir", &lightColor.x);
        ImGui::SliderFloat("Intensity##dir", &lightIntensity, 0.0f, 5.0f);
    }

    if (ImGui::CollapsingHeader("Ambient", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::ColorEdit3("Color##amb", &ambientColor.x);
        ImGui::SliderFloat("Intensity##amb", &ambientIntensity, 0.0f, 1.0f);
    }

    if (ImGui::CollapsingHeader("Material", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::ColorEdit3("Albedo##mat", &albedo.x);
        ImGui::ColorEdit3("Specular##mat", &specularColor.x);
        ImGui::SliderFloat("Shininess##mat", &shininess, 1.0f, 256.0f);
    }

    // ----- Point lights -----
    if (ImGui::CollapsingHeader("Point Lights", ImGuiTreeNodeFlags_DefaultOpen)) {
        for (int i = 0; i < pointCount; ++i) {
            ImGui::PushID(i);
            ImGui::Text("Point Light %d", i);
            ImGui::SliderFloat3("Position", &pointLights[i].position.x, -5.0f, 5.0f);
            ImGui::ColorEdit3("Color", &pointLights[i].color.x);
            ImGui::SliderFloat("Intensity", &pointLights[i].intensity, 0.0f, 10.0f);
            ImGui::Separator();
            ImGui::PopID();
        }
    }

    // ----- Spot light -----
    if (ImGui::CollapsingHeader("Spot Light", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat3("Position##spot", &spotLights[0].position.x, -5.0f, 5.0f);
        ImGui::SliderFloat3("Direction##spot", &spotLights[0].direction.x, -1.0f, 1.0f);
        ImGui::ColorEdit3("Color##spot", &spotLights[0].color.x);
        ImGui::SliderFloat("Intensity##spot", &spotLights[0].intensity, 0.0f, 15.0f);

        if (ImGui::SliderFloat("Inner Angle (deg)", &spotInnerDeg, 1.0f, 45.0f)) {
            spotLights[0].innerCutoff = std::cos(glm::radians(spotInnerDeg));
        }
        if (ImGui::SliderFloat("Outer Angle (deg)", &spotOuterDeg, 5.0f, 60.0f)) {
            if (spotOuterDeg < spotInnerDeg) spotOuterDeg = spotInnerDeg + 1.0f;
            spotLights[0].outerCutoff = std::cos(glm::radians(spotOuterDeg));
        }
    }

    ImGui::End();
}

void render(const graphics::internal::FrameData& fd) {
    auto& ctx = graphics::internal::context;

    // ===== Update UBO =====
    UniformBufferObject ubo{};
    ubo.lightDir         = glm::normalize(lightDir);
    ubo.lightIntensity   = lightIntensity;
    ubo.lightColor       = lightColor;
    ubo.ambientIntensity = ambientIntensity;
    ubo.ambientColor     = ambientColor;
    ubo.shininess        = shininess;
    ubo.albedo           = albedo;
    ubo.specularColor    = specularColor;
    ubo.viewPos          = camera.position;
    ubo.pointCount       = pointCount;
    ubo.spotCount        = spotCount;

    memcpy(uniform_mapped, &ubo, sizeof(ubo));

    // ===== Update SSBOs =====
    memcpy(point_ssbo_mapped, pointLights, sizeof(PointLightCPU) * pointCount);
    memcpy(spot_ssbo_mapped,  spotLights,  sizeof(SpotLightCPU)  * spotCount);

    // ===== Command buffer =====
    const VkCommandBufferBeginInfo begin_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };
    vkBeginCommandBuffer(fd.command_buffer, &begin_info);

    VkClearValue clear_values[2];
    clear_values[0].color = {{0.06f, 0.06f, 0.09f, 1.0f}};
    clear_values[1].depthStencil = {1.0f, 0};

    const VkRenderPassBeginInfo rp_info = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
        .renderPass = ctx.render_pass,
        .framebuffer = fd.framebuffer,
        .renderArea = {{0, 0}, ctx.swapchain_extent},
        .clearValueCount = 2,
        .pClearValues = clear_values,
    };

    vkCmdBeginRenderPass(fd.command_buffer, &rp_info, VK_SUBPASS_CONTENTS_INLINE);

    // Viewport & Scissor
    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width  = static_cast<float>(ctx.swapchain_extent.width);
    viewport.height = static_cast<float>(ctx.swapchain_extent.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(fd.command_buffer, 0, 1, &viewport);

    VkRect2D scissor{};
    scissor.offset = {0, 0};
    scissor.extent = ctx.swapchain_extent;
    vkCmdSetScissor(fd.command_buffer, 0, 1, &scissor);

    // Buffers
    VkBuffer vertexBuffers[] = {vertex_buffer};
    VkDeviceSize offsets[] = {0};
    vkCmdBindVertexBuffers(fd.command_buffer, 0, 1, vertexBuffers, offsets);
    vkCmdBindIndexBuffer(fd.command_buffer, index_buffer, 0, VK_INDEX_TYPE_UINT16);

    // Matrices
    float aspect = static_cast<float>(ctx.swapchain_extent.width) /
                   static_cast<float>(ctx.swapchain_extent.height);

    glm::vec3 front;
    front.x = cos(glm::radians(camera.yaw)) * cos(glm::radians(camera.pitch));
    front.y = sin(glm::radians(camera.pitch));
    front.z = sin(glm::radians(camera.yaw)) * cos(glm::radians(camera.pitch));
    front = glm::normalize(front);

    glm::mat4 view = glm::lookAt(camera.position, camera.position + front, glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 proj = glm::perspective(glm::radians(camera.fov), aspect, 0.1f, 100.0f);
    proj[1][1] *= -1.0f;

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(translate_x, translate_y, translate_z));
    model = glm::rotate(model, glm::radians(rotation_x), glm::vec3(1, 0, 0));
    model = glm::rotate(model, glm::radians(rotation_y), glm::vec3(0, 1, 0));
    model = glm::rotate(model, glm::radians(rotation_z), glm::vec3(0, 0, 1));
    model = glm::scale(model, glm::vec3(scale));

    struct PushData {
        glm::mat4 model;
        glm::mat4 viewProj;
    } push;

    push.model = model;
    push.viewProj = proj * view;

    vkCmdPushConstants(fd.command_buffer, pipeline_layout,
                       VK_SHADER_STAGE_VERTEX_BIT,
                       0, sizeof(PushData), &push);

    vkCmdBindDescriptorSets(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            pipeline_layout, 0, 1, &descriptor_set, 0, nullptr);

    // Main object
    vkCmdBindPipeline(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    vkCmdDrawIndexed(fd.command_buffer, static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);

    // Edges
    if (pipeline_wire != VK_NULL_HANDLE) {
        glm::mat4 edgeModel = glm::scale(model, glm::vec3(1.005f));
        PushData pushEdge;
        pushEdge.model = edgeModel;
        pushEdge.viewProj = proj * view;

        vkCmdPushConstants(fd.command_buffer, pipeline_layout,
                           VK_SHADER_STAGE_VERTEX_BIT,
                           0, sizeof(PushData), &pushEdge);

        vkCmdBindPipeline(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_wire);
        vkCmdBindIndexBuffer(fd.command_buffer, edge_index_buffer, 0, VK_INDEX_TYPE_UINT16);
        vkCmdDrawIndexed(fd.command_buffer, static_cast<uint32_t>(edge_indices.size()), 1, 0, 0, 0);
    }

    vkCmdEndRenderPass(fd.command_buffer);
    vkEndCommandBuffer(fd.command_buffer);
}

} // namespace application