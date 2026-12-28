@echo off
rem shaders.cmd DIR: src\shaders\*.hlsl as SPIR-V headers in DIR (which the renderer carries; DXC is only needed to
rem build), then the check that the shaders read every struct where the C side writes it (Vertex, GpuLight, Constants,
rem RParticle). Called by tools\buildview.cmd and build.cmd after uwr_env.cmd, from the repository's folder.
rem b0 at binding 0, tN at 16 + N, uN at 48 + N
if "%~1"=="" exit /b 1
if not exist %1 mkdir %1
set DXC=%UWR_TOOLS%\dxc\v1.9.2609\bin\x64\dxc.exe
set SH=src\shaders
rem -fvk-use-dx-layout: structured buffers' structs packed as the C structs are (a Vertex 76 bytes, not
rem std430's 96); checked below by tools\vklayout.py
set SPV=-spirv -fspv-target-env=vulkan1.3 -fvk-use-dx-layout -fvk-b-shift 0 0 -fvk-t-shift 16 0 -fvk-u-shift 48 0 -fvk-s-shift 64 0
%DXC% %SPV% -T vs_6_0 -E vs -Fh %1\present_vs_spv.h -Vn PRESENT_VS_SPV %SH%\present.hlsl || exit /b 1
%DXC% %SPV% -D VKPANEL -T ps_6_0 -E ps -Fh %1\present_ps_spv.h -Vn PRESENT_PS_SPV %SH%\present.hlsl || exit /b 1
%DXC% %SPV% -T ps_6_0 -E ps_down -Fh %1\bloom_down_spv.h -Vn BLOOM_DOWN_SPV %SH%\bloom.hlsl || exit /b 1
%DXC% %SPV% -T ps_6_0 -E ps_blur -Fh %1\bloom_blur_spv.h -Vn BLOOM_BLUR_SPV %SH%\bloom.hlsl || exit /b 1
%DXC% %SPV% -T ps_6_0 -E ps_gather -Fh %1\clean_gather_spv.h -Vn CLEAN_GATHER_SPV %SH%\clean.hlsl || exit /b 1
%DXC% %SPV% -T ps_6_0 -E ps_smooth -Fh %1\clean_smooth_spv.h -Vn CLEAN_SMOOTH_SPV %SH%\clean.hlsl || exit /b 1
%DXC% %SPV% -T ps_6_0 -E ps_last -Fh %1\clean_last_spv.h -Vn CLEAN_LAST_SPV %SH%\clean.hlsl || exit /b 1
rem the scene without ray tracing (M2). No -fvk-invert-y: render_vk.c draws it with a negative-height viewport
%DXC% %SPV% -T vs_6_0 -E vs -Fh %1\scene_vs_spv.h -Vn SCENE_VS_SPV %SH%\scene.hlsl || exit /b 1
%DXC% %SPV% -T ps_6_0 -E ps -Fh %1\scene_ps_spv.h -Vn SCENE_PS_SPV %SH%\scene.hlsl || exit /b 1
rem ray tracing (M4, src\render_vk_rt.h): the ray-traced scene and the probes (inline RayQuery: SPV_KHR_ray_query)
%DXC% %SPV% -T ps_6_5 -E ps -D RT -Fh %1\scene_ps_rt_spv.h -Vn SCENE_PS_RT_SPV %SH%\scene.hlsl || exit /b 1
%DXC% %SPV% -T cs_6_5 -E cs -Fh %1\probes_cs_spv.h -Vn PROBES_CS_SPV %SH%\probes.hlsl || exit /b 1
rem ray tracing High (M5: Ray Reconstruction's guides, src\render_vk_dlss.h)
%DXC% %SPV% -T ps_6_5 -E ps -D RT -D RTHIGH -Fh %1\scene_ps_rth_spv.h -Vn SCENE_PS_RTH_SPV %SH%\scene.hlsl || exit /b 1
rem the effects' passes (src\render_vk_fx.h)
%DXC% %SPV% -T cs_6_0 -E cs_spawn -D CS -Fh %1\particles_cs_spawn_spv.h -Vn PARTICLES_CS_SPAWN_SPV %SH%\particles.hlsl || exit /b 1
%DXC% %SPV% -T cs_6_0 -E cs_update -D CS -Fh %1\particles_cs_update_spv.h -Vn PARTICLES_CS_UPDATE_SPV %SH%\particles.hlsl || exit /b 1
%DXC% %SPV% -T vs_6_0 -E vs -Fh %1\particles_vs_spv.h -Vn PARTICLES_VS_SPV %SH%\particles.hlsl || exit /b 1
%DXC% %SPV% -T ps_6_0 -E ps -Fh %1\particles_ps_spv.h -Vn PARTICLES_PS_SPV %SH%\particles.hlsl || exit /b 1
%DXC% %SPV% -T vs_6_0 -E vs -Fh %1\decal_vs_spv.h -Vn DECAL_VS_SPV %SH%\decal.hlsl || exit /b 1
%DXC% %SPV% -T ps_6_0 -E ps -Fh %1\decal_ps_spv.h -Vn DECAL_PS_SPV %SH%\decal.hlsl || exit /b 1
rem the fog and smoke (src\render_vk_vol.h): volume.hlsl's passes; set 1 by its own vk::binding
%DXC% %SPV% -T cs_6_0 -E cs_advect -Fh %1\volume_cs_advect_spv.h -Vn VOLUME_CS_ADVECT_SPV %SH%\volume.hlsl || exit /b 1
%DXC% %SPV% -T cs_6_0 -E cs_curl -Fh %1\volume_cs_curl_spv.h -Vn VOLUME_CS_CURL_SPV %SH%\volume.hlsl || exit /b 1
%DXC% %SPV% -T cs_6_0 -E cs_mac -Fh %1\volume_cs_mac_spv.h -Vn VOLUME_CS_MAC_SPV %SH%\volume.hlsl || exit /b 1
%DXC% %SPV% -T cs_6_0 -E cs_div -Fh %1\volume_cs_div_spv.h -Vn VOLUME_CS_DIV_SPV %SH%\volume.hlsl || exit /b 1
%DXC% %SPV% -T cs_6_0 -E cs_jac_ab -Fh %1\volume_cs_jac_ab_spv.h -Vn VOLUME_CS_JAC_AB_SPV %SH%\volume.hlsl || exit /b 1
%DXC% %SPV% -T cs_6_0 -E cs_jac_ba -Fh %1\volume_cs_jac_ba_spv.h -Vn VOLUME_CS_JAC_BA_SPV %SH%\volume.hlsl || exit /b 1
%DXC% %SPV% -T cs_6_0 -E cs_project -Fh %1\volume_cs_project_spv.h -Vn VOLUME_CS_PROJECT_SPV %SH%\volume.hlsl || exit /b 1
%DXC% %SPV% -T cs_6_0 -E cs_march -Fh %1\volume_cs_march_spv.h -Vn VOLUME_CS_MARCH_SPV %SH%\volume.hlsl || exit /b 1
%DXC% %SPV% -T cs_6_0 -E cs_light -Fh %1\volume_cs_light_grid_spv.h -Vn VOLUME_CS_LIGHT_GRID_SPV %SH%\volume.hlsl || exit /b 1
%DXC% %SPV% -T cs_6_5 -E cs_light -D RT -Fh %1\volume_cs_light_rt_spv.h -Vn VOLUME_CS_LIGHT_RT_SPV %SH%\volume.hlsl || exit /b 1
%DXC% %SPV% -T vs_6_0 -E vs -Fh %1\volume_vs_spv.h -Vn VOLUME_VS_SPV %SH%\volume.hlsl || exit /b 1
%DXC% %SPV% -T ps_6_0 -E ps -Fh %1\volume_ps_spv.h -Vn VOLUME_PS_SPV %SH%\volume.hlsl || exit /b 1
"%UWR_PYTHON%" -I tools\vklayout.py || exit /b 1
