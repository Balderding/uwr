/* render_vk_clean.h: the traced light cleaned (2026-12-24, the Esc menu's Light cleaning row): shaders\clean.hlsl's three
 * passes at the render size, between the scene and what is drawn over it, whenever Ray Reconstruction does not do it.
 * render_vk.c includes it. scene.hlsl (-D RT) writes CL.plain, the picture with nothing in its light's way. */
#include "clean_gather_spv.h"
#include "clean_smooth_spv.h"
#include "clean_last_spv.h"
static struct {
    bool ok, fresh;        /* fresh: the history belongs to the last frame drawn */
    int now;               /* the history written this frame, hist[now]; last frame's is the other */
    Img plain, hist[2], half;
    VkDescriptorSetLayout dsl;
    VkPipelineLayout pl;
    VkDescriptorPool pool;
    VkDescriptorSet set[3];
    VkPipeline pipe[3];
} CL;
#define CLEAN_FMT VK_FORMAT_R32G32B32A32_SFLOAT

static bool clean_start(void)
{
    const VkImageUsageFlags use = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    int w = V.cfg.w, h = V.cfg.h;
    if (!make_img(&CL.plain, w, h, VK_FORMAT_R16G16B16A16_SFLOAT, use) || !make_img(&CL.hist[0], w, h, CLEAN_FMT, use) ||
        !make_img(&CL.hist[1], w, h, CLEAN_FMT, use) || !make_img(&CL.half, w, h, CLEAN_FMT, use)) return false;
    begin_cmd();
    Img *im[4] = {&CL.plain, &CL.hist[0], &CL.hist[1], &CL.half};
    for (int i = 0; i < 4; i++) barrier(im[i]->img, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    submit_wait(VK_NULL_HANDLE, VK_NULL_HANDLE);
    VkDescriptorSetLayoutBinding b[6] = {{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, NULL}};
    for (uint32_t i = 0; i < 5; i++) b[1 + i] = (VkDescriptorSetLayoutBinding){16 + i, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL};
    VkDescriptorSetLayoutCreateInfo li = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 6, .pBindings = b};
    if (vkCreateDescriptorSetLayout(V.dev, &li, NULL, &CL.dsl) != VK_SUCCESS) return false;
    VkPipelineLayoutCreateInfo pli = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &CL.dsl};
    if (vkCreatePipelineLayout(V.dev, &pli, NULL, &CL.pl) != VK_SUCCESS) return false;
    VkDescriptorPoolSize ps[2] = {{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 3}, {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 15}};
    VkDescriptorPoolCreateInfo dpi = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 3, .poolSizeCount = 2, .pPoolSizes = ps};
    if (vkCreateDescriptorPool(V.dev, &dpi, NULL, &CL.pool) != VK_SUCCESS) return false;
    VkDescriptorSetLayout l3[3] = {CL.dsl, CL.dsl, CL.dsl};
    VkDescriptorSetAllocateInfo dai = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = CL.pool, .descriptorSetCount = 3, .pSetLayouts = l3};
    if (vkAllocateDescriptorSets(V.dev, &dai, CL.set) != VK_SUCCESS) return false;
    CL.pipe[0] = pass_pipe(CLEAN_GATHER_SPV, sizeof CLEAN_GATHER_SPV, "ps_gather", CLEAN_FMT, CL.pl);
    CL.pipe[1] = pass_pipe(CLEAN_SMOOTH_SPV, sizeof CLEAN_SMOOTH_SPV, "ps_smooth", CLEAN_FMT, CL.pl);
    CL.pipe[2] = pass_pipe(CLEAN_LAST_SPV, sizeof CLEAN_LAST_SPV, "ps_last", VK_FORMAT_R16G16B16A16_SFLOAT, CL.pl);
    return CL.ok = CL.pipe[0] && CL.pipe[1] && CL.pipe[2];
}

/* V.scene cleaned in place. The scene, its motion, its depth and CL.plain readable; so they are left. restart: nothing of
   the last frame holds (another level, another size) */
static void clean_draw(int rw, int rh, bool restart)
{
    VkExtent2D e = {(uint32_t)rw, (uint32_t)rh};
    CL.now ^= 1;
    Img *old = &CL.hist[CL.now ^ 1], *now = &CL.hist[CL.now];
    if (restart || !CL.fresh) pass_draw(old, (VkExtent2D){(uint32_t)V.cfg.w, (uint32_t)V.cfg.h}, VK_NULL_HANDLE, CL.pl, VK_NULL_HANDLE);   /* (no frames in it) */
    CL.fresh = true;
    const Img *from[3] = {&V.scene, now, &CL.half};
    Img *to[3] = {now, &CL.half, &V.scene};
    for (int i = 0; i < 3; i++) {
        const VkImageLayout rd = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        VkDescriptorBufferInfo cb = {V.cbuf.buf, 0, sizeof(Constants)};
        /* (the later passes do not read the history or the motion; what they are given is none of what they write) */
        VkDescriptorImageInfo im[5] = {{VK_NULL_HANDLE, from[i]->view, rd}, {VK_NULL_HANDLE, CL.plain.view, rd}, {VK_NULL_HANDLE, V.motion.view, rd},
                                       {VK_NULL_HANDLE, V.depth.view, rd}, {VK_NULL_HANDLE, old->view, rd}};
        VkWriteDescriptorSet w[6] = {{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = CL.set[i], .dstBinding = 0, .descriptorCount = 1,
                                      .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .pBufferInfo = &cb}};
        for (uint32_t k = 0; k < 5; k++)
            w[1 + k] = (VkWriteDescriptorSet){VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = CL.set[i], .dstBinding = 16 + k, .descriptorCount = 1,
                                              .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, .pImageInfo = &im[k]};
        vkUpdateDescriptorSets(V.dev, 6, w, 0, NULL);
        pass_draw(to[i], e, CL.pipe[i], CL.pl, CL.set[i]);
    }
}

static void clean_stop(void)
{
    for (int i = 0; i < 3; i++) if (CL.pipe[i]) vkDestroyPipeline(V.dev, CL.pipe[i], NULL);
    if (CL.pool) vkDestroyDescriptorPool(V.dev, CL.pool, NULL);
    if (CL.pl) vkDestroyPipelineLayout(V.dev, CL.pl, NULL);
    if (CL.dsl) vkDestroyDescriptorSetLayout(V.dev, CL.dsl, NULL);
    free_img(&CL.plain), free_img(&CL.hist[0]), free_img(&CL.hist[1]), free_img(&CL.half);
    memset(&CL, 0, sizeof CL);
}
