/* render_vk_glow.h: the glow round what is bright (2026-12-23, the Esc menu's Glow row), the Vulkan renderer's; render_vk.c
 * includes it. Two small passes (shaders\bloom.hlsl) at an eighth of the output's size: the shown picture's bright part,
 * then its blur, which present.hlsl lays over the picture (binding 21). render.c has the same passes for D3D12. */
#include "bloom_down_spv.h"
#include "bloom_blur_spv.h"
static struct {
    bool ok;
    Img img[2];            /* 0 the bright part, 1 its blur (the present pass reads this one) */
    VkDescriptorPool pool;
    VkDescriptorSet set[2];
    VkPipeline pipe[2];
} GW;

static bool glow_images(void)   /* before start_present: its set names img[1] */
{
    int w = (V.cfg.w + 7) / 8, h = (V.cfg.h + 7) / 8;
    for (int i = 0; i < 2; i++)
        if (!make_img(&GW.img[i], w, h, VK_FORMAT_R16G16B16A16_SFLOAT, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)) return false;
    return true;
}
/* the two pipelines and sets, on the present pass's layouts (each shader reads only b0 and t0) */
static void glow_start(void)
{
    VkDescriptorPoolSize ps[2] = {{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 2}, {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 12}};
    VkDescriptorPoolCreateInfo dpi = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 2, .poolSizeCount = 2, .pPoolSizes = ps};
    if (vkCreateDescriptorPool(V.dev, &dpi, NULL, &GW.pool) != VK_SUCCESS) return;
    VkDescriptorSetLayout two[2] = {V.dsl, V.dsl};
    VkDescriptorSetAllocateInfo dai = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = GW.pool, .descriptorSetCount = 2, .pSetLayouts = two};
    if (vkAllocateDescriptorSets(V.dev, &dai, GW.set) != VK_SUCCESS) return;
    VkDescriptorBufferInfo cb = {V.cbuf.buf, 0, sizeof(Constants)};
    VkDescriptorImageInfo im = {VK_NULL_HANDLE, GW.img[0].view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    for (int i = 0; i < 2; i++) {
        VkWriteDescriptorSet w[2] = {{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = GW.set[i], .dstBinding = 0, .descriptorCount = 1,
                                      .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .pBufferInfo = &cb},
                                     {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = GW.set[i], .dstBinding = 16, .descriptorCount = 1,
                                      .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, .pImageInfo = &im}};
        vkUpdateDescriptorSets(V.dev, i ? 2 : 1, w, 0, NULL);   /* (set 0's picture: each frame's, glow_draw) */
    }
    VkShaderModule vs = shader(PRESENT_VS_SPV, sizeof PRESENT_VS_SPV);
    VkShaderModule fs[2] = {shader(BLOOM_DOWN_SPV, sizeof BLOOM_DOWN_SPV), shader(BLOOM_BLUR_SPV, sizeof BLOOM_BLUR_SPV)};
    bool ok = vs && fs[0] && fs[1];
    for (int i = 0; i < 2 && ok; i++) {
        VkPipelineShaderStageCreateInfo st[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = vs, .pName = "vs"},
                                                 {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = fs[i], .pName = i ? "ps_blur" : "ps_down"}};
        VkPipelineVertexInputStateCreateInfo vi = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo ia = {VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
        VkPipelineViewportStateCreateInfo vp = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1};
        VkPipelineRasterizationStateCreateInfo rs = {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .polygonMode = VK_POLYGON_MODE_FILL,
                                                     .cullMode = VK_CULL_MODE_NONE, .frontFace = VK_FRONT_FACE_CLOCKWISE, .lineWidth = 1};
        VkPipelineMultisampleStateCreateInfo ms = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT};
        VkPipelineColorBlendAttachmentState ba = {.colorWriteMask = 0xF};
        VkPipelineColorBlendStateCreateInfo cbs = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &ba};
        VkDynamicState dyn[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo ds = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = 2, .pDynamicStates = dyn};
        VkFormat fmt = VK_FORMAT_R16G16B16A16_SFLOAT;
        VkPipelineRenderingCreateInfo ri = {VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO, .colorAttachmentCount = 1, .pColorAttachmentFormats = &fmt};
        VkGraphicsPipelineCreateInfo gi = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .pNext = &ri, .stageCount = 2, .pStages = st,
                                           .pVertexInputState = &vi, .pInputAssemblyState = &ia, .pViewportState = &vp, .pRasterizationState = &rs,
                                           .pMultisampleState = &ms, .pColorBlendState = &cbs, .pDynamicState = &ds, .layout = V.pl};
        ok = vkCreateGraphicsPipelines(V.dev, VK_NULL_HANDLE, 1, &gi, NULL, &GW.pipe[i]) == VK_SUCCESS;
    }
    if (vs) vkDestroyShaderModule(V.dev, vs, NULL);
    for (int i = 0; i < 2; i++) if (fs[i]) vkDestroyShaderModule(V.dev, fs[i], NULL);
    GW.ok = ok;
    if (!ok) logf_("render: the glow's passes failed (no glow)\n");
}
/* src: the picture the present pass will show */
static void glow_draw(const Img *src)
{
    VkDescriptorImageInfo im = {VK_NULL_HANDLE, src->view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet w = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = GW.set[0], .dstBinding = 16, .descriptorCount = 1,
                              .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, .pImageInfo = &im};
    vkUpdateDescriptorSets(V.dev, 1, &w, 0, NULL);
    VkExtent2D e = {(uint32_t)(V.cfg.w + 7) / 8, (uint32_t)(V.cfg.h + 7) / 8};
    for (int i = 0; i < 2; i++) {
        barrier(GW.img[i].img, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo ca = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = GW.img[i].view,
                                        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
                                        .storeOp = VK_ATTACHMENT_STORE_OP_STORE};
        VkRenderingInfo ri = {VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = {{0, 0}, e}, .layerCount = 1, .colorAttachmentCount = 1, .pColorAttachments = &ca};
        VkViewport vp = {0, 0, (float)e.width, (float)e.height, 0, 1};
        VkRect2D sc = {{0, 0}, e};
        vkCmdBeginRendering(V.cmd, &ri);
        vkCmdSetViewport(V.cmd, 0, 1, &vp);
        vkCmdSetScissor(V.cmd, 0, 1, &sc);
        vkCmdBindPipeline(V.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, GW.pipe[i]);
        vkCmdBindDescriptorSets(V.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, V.pl, 0, 1, &GW.set[i], 0, NULL);
        vkCmdDraw(V.cmd, 3, 1, 0, 0);
        vkCmdEndRendering(V.cmd);
        barrier(GW.img[i].img, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }
}
static void glow_stop(void)
{
    for (int i = 0; i < 2; i++) {
        if (GW.pipe[i]) vkDestroyPipeline(V.dev, GW.pipe[i], NULL);
        free_img(&GW.img[i]);
    }
    if (GW.pool) vkDestroyDescriptorPool(V.dev, GW.pool, NULL);
    memset(&GW, 0, sizeof GW);
}
