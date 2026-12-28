/* render_vk_glow.h: the glow round what is bright (2026-12-23, the Esc menu's Glow row), the Vulkan renderer's; render_vk.c
 * includes it. Two small passes (shaders\bloom.hlsl) at an eighth of the output's size: the shown picture's bright part,
 * then its blur, which present.hlsl lays over the picture (binding 21). */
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
    GW.pipe[0] = pass_pipe(BLOOM_DOWN_SPV, sizeof BLOOM_DOWN_SPV, "ps_down", VK_FORMAT_R16G16B16A16_SFLOAT, V.pl);
    GW.pipe[1] = pass_pipe(BLOOM_BLUR_SPV, sizeof BLOOM_BLUR_SPV, "ps_blur", VK_FORMAT_R16G16B16A16_SFLOAT, V.pl);
    GW.ok = GW.pipe[0] && GW.pipe[1];
    if (!GW.ok) logf_("render: the glow's passes failed (no glow)\n");
}
/* src: the picture the present pass will show */
static void glow_draw(const Img *src)
{
    VkDescriptorImageInfo im = {VK_NULL_HANDLE, src->view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet w = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = GW.set[0], .dstBinding = 16, .descriptorCount = 1,
                              .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, .pImageInfo = &im};
    vkUpdateDescriptorSets(V.dev, 1, &w, 0, NULL);
    VkExtent2D e = {(uint32_t)(V.cfg.w + 7) / 8, (uint32_t)(V.cfg.h + 7) / 8};
    for (int i = 0; i < 2; i++) pass_draw(&GW.img[i], e, GW.pipe[i], V.pl, GW.set[i]);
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
