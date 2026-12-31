/* Hand-written: splat's generated script groups by section type, but this ELF
   places text/data/rodata/vutext/gcc_except_table/lit4/sdata/bss at fixed addresses. */
INCLUDE build/pal_externals.ld
SECTIONS
{
    . = 0x100000;
    .text : {
        build/asm/text.s.o(.text)
        build/src/game/main/sg_gs_stub.c.o(.text)
        build/src/chunks/chunk_000.c.o(.text)
        build/src/chunks/chunk_001.c.o(.text)
        build/src/game/chr/ch_tim.c.o(.text)
        build/src/chunks/chunk_002.c.o(.text)
        build/src/game/chr/ch_name.c.o(.text)
        build/src/chunks/chunk_003.c.o(.text)
        build/src/game/chr/ch_camera.c.o(.text)
        build/src/chunks/chunk_004.c.o(.text)
        build/src/chunks/chunk_005.c.o(.text)
        build/src/game/chr/ch_draw.c.o(.text)
        build/src/chunks/chunk_006.c.o(.text)
        build/src/game/chr/ch_draw_tex.c.o(.text)
        build/src/chunks/chunk_007.c.o(.text)
        build/src/game/chr/ch_packet.c.o(.text)
        build/src/chunks/chunk_008.c.o(.text)
        build/src/chunks/chunk_009.c.o(.text)
        build/src/game/main/sg_player.c.o(.text)
        build/src/chunks/chunk_010.c.o(.text)
        build/src/game/chr/ch_data.c.o(.text)
        build/src/chunks/chunk_011.c.o(.text)
        build/src/game/chr/ch_effect_packet.c.o(.text)
        build/src/game/chr/ch_texture.c.o(.text)
        build/src/chunks/chunk_012.c.o(.text)
        build/src/game/main/sg_filter.c.o(.text)
        build/src/chunks/chunk_013.c.o(.text)
        build/src/game/main/sg_symbols.c.o(.text)
        build/src/game/main/sg_rotation.c.o(.text)
        build/src/game/main/mem.c.o(.text)
        build/src/chunks/chunk_014.c.o(.text)
        build/src/game/main/mem2.c.o(.text)
        build/src/chunks/chunk_015.c.o(.text)
        build/src/game/main/sggs_packet.c.o(.text)
        build/src/chunks/chunk_016.c.o(.text)
        build/src/chunks/chunk_017.c.o(.text)
        build/src/game/main/sg_idmap.c.o(.text)
        build/src/chunks/chunk_018.c.o(.text)
        build/src/game/main/sg_vtex.c.o(.text)
        build/src/chunks/chunk_019.c.o(.text)
        build/src/chunks/chunk_020.c.o(.text)
        build/src/game/tk/tk_atel_math.c.o(.text)
        build/src/game/tk/tk_atel_vector.c.o(.text)
        build/src/chunks/chunk_021.c.o(.text)
        build/src/game/atel/atel_cmd_move.c.o(.text)
        build/src/chunks/chunk_022.c.o(.text)
        build/src/game/atel/atel_cmd_msg.c.o(.text)
        build/src/chunks/chunk_023.c.o(.text)
        build/src/game/atel/atel_cmd_angle.c.o(.text)
        build/src/game/atel/atel_cmd_pos.c.o(.text)
        build/src/game/atel/atel_cmd_area.c.o(.text)
        build/src/game/atel/atel_cmd_display.c.o(.text)
        build/src/chunks/chunk_024.c.o(.text)
        build/src/game/atel/atel_cmd_turn.c.o(.text)
        build/src/chunks/chunk_025.c.o(.text)
        build/src/game/atel/atel_cmd_voice.c.o(.text)
        build/src/chunks/chunk_026.c.o(.text)
        build/src/game/atel/atel_cmd_effect.c.o(.text)
        build/src/chunks/chunk_027.c.o(.text)
        build/src/game/atel/atel_cmd_music.c.o(.text)
        build/src/chunks/chunk_028.c.o(.text)
        build/src/game/atel/atel_cmd_choice.c.o(.text)
        build/src/chunks/chunk_029.c.o(.text)
        build/src/chunks/chunk_030.c.o(.text)
        build/src/chunks/chunk_031.c.o(.text)
        build/src/game/atel/atel_cmd_config.c.o(.text)
        build/src/chunks/chunk_032.c.o(.text)
        build/src/game/atel/atel_callback.c.o(.text)
        build/src/game/atel/atel_snd3d.c.o(.text)
        build/src/chunks/chunk_033.c.o(.text)
        build/src/game/atel/atel_debug.c.o(.text)
        build/src/chunks/chunk_034.c.o(.text)
        build/src/game/atel/atel_debug_items.c.o(.text)
        build/src/chunks/chunk_035.c.o(.text)
        build/src/chunks/chunk_036.c.o(.text)
        build/src/game/atel/atel_actor_work.c.o(.text)
        build/src/game/atel/atel_text.c.o(.text)
        build/src/game/atel/atel_actor.c.o(.text)
        build/src/game/atel/atel_script_entry.c.o(.text)
        build/src/chunks/chunk_037.c.o(.text)
        build/src/game/atel/atel_script.c.o(.text)
        build/src/game/atel/atel_signal.c.o(.text)
        build/src/game/atel/atel_break.c.o(.text)
        build/src/game/atel/atel_ctrl.c.o(.text)
        build/src/chunks/chunk_038.c.o(.text)
        build/src/game/atel/atel_battle.c.o(.text)
        build/src/chunks/chunk_039.c.o(.text)
        build/src/game/atel/atel_event_actor.c.o(.text)
        build/src/game/atel/atel_field.c.o(.text)
        build/src/chunks/chunk_040.c.o(.text)
        build/src/game/tk/tk_vibrate.c.o(.text)
        build/src/chunks/chunk_041.c.o(.text)
        build/src/game/atel/atel_map_page.c.o(.text)
        build/src/chunks/chunk_042.c.o(.text)
        build/src/game/atel/atel_event.c.o(.text)
        build/src/chunks/chunk_043.c.o(.text)
        build/src/game/yi/yiAtelFp.c.o(.text)
        build/src/game/yi/yiAtelPart.c.o(.text)
        build/src/game/yi/yiAtelScene.c.o(.text)
        build/src/game/yi/yiAtelFog.c.o(.text)
        build/src/game/yi/yiAtelColor.c.o(.text)
        build/src/game/yi/yiAtelPartPos.c.o(.text)
        build/src/game/yi/yiAtelEffect.c.o(.text)
        build/src/chunks/chunk_044.c.o(.text)
        build/src/game/atel/atel_cmd_screen.c.o(.text)
        build/src/chunks/chunk_045.c.o(.text)
        build/src/game/atel/atel_cmd_scene.c.o(.text)
        build/src/chunks/chunk_046.c.o(.text)
        build/src/chunks/chunk_047.c.o(.text)
        build/src/game/battle/ms_cam_bind.c.o(.text)
        build/src/game/battle/ms_cam_cmd.c.o(.text)
        build/src/game/battle/ms_cam_cmd_target.c.o(.text)
        build/src/game/battle/ms_cam_cmd_screen.c.o(.text)
        build/src/game/battle/ms_cam_cmd_spline.c.o(.text)
        build/src/chunks/chunk_048.c.o(.text)
        build/src/game/movie/moviefunc.c.o(.text)
        build/src/chunks/chunk_049.c.o(.text)
        build/src/game/movie/movie_upload.c.o(.text)
        build/src/game/movie/movie_str.c.o(.text)
        build/src/chunks/chunk_050.c.o(.text)
        build/src/game/chr/tex_anim.c.o(.text)
        build/src/chunks/chunk_051.c.o(.text)
        build/src/game/chr/tex_anim_channel.c.o(.text)
        build/src/chunks/chunk_052.c.o(.text)
        build/src/chunks/chunk_053.c.o(.text)
        build/src/game/sa/sa_menu_names_ext.c.o(.text)
        build/src/chunks/chunk_054.c.o(.text)
        build/src/game/sa/sa_menu_action.c.o(.text)
        build/src/chunks/chunk_055.c.o(.text)
        build/src/game/hddcopy.c.o(.text)
        build/src/chunks/chunk_056.c.o(.text)
        build/src/chunks/chunk_057.c.o(.text)
        build/src/chunks/chunk_058.c.o(.text)
        build/src/game/yi/yiMap.c.o(.text)
        build/src/chunks/chunk_059.c.o(.text)
        build/src/game/yi/yiDebugDump.c.o(.text)
        build/src/chunks/chunk_060.c.o(.text)
        build/src/chunks/chunk_061.c.o(.text)
        build/src/game/rc/rcBBox.c.o(.text)
        build/src/chunks/chunk_062.c.o(.text)
        build/src/game/rc/rcPacket.c.o(.text)
        build/src/game/rc/bg/rcbgAnime.c.o(.text)
        build/src/chunks/chunk_063.c.o(.text)
        build/src/game/rc/bg/rcbgDebug.c.o(.text)
        build/src/chunks/chunk_064.c.o(.text)
        build/src/game/rc/bg/rcbgLoad.c.o(.text)
        build/src/chunks/chunk_065.c.o(.text)
        build/src/game/rc/bg/rcbgMain.c.o(.text)
        build/src/chunks/chunk_066.c.o(.text)
        build/src/game/rc/bg/rcbgGuide.c.o(.text)
        build/src/chunks/chunk_067.c.o(.text)
        build/src/game/rc/bg/rcbgPSim.c.o(.text)
        build/src/chunks/chunk_068.c.o(.text)
        build/src/game/rc/rcbgPal.c.o(.text)
        build/src/game/rc/bg/rcbgPre.c.o(.text)
        build/src/chunks/chunk_069.c.o(.text)
        build/src/game/rc/bg/rcbgScene.c.o(.text)
        build/src/chunks/chunk_070.c.o(.text)
        build/src/game/rc/bg/rcbgTrxTex.c.o(.text)
        build/src/chunks/chunk_071.c.o(.text)
        build/src/game/rc/bg/rcbgFP.c.o(.text)
        build/src/chunks/chunk_072.c.o(.text)
        build/src/game/rc/ynBg.c.o(.text)
        build/src/chunks/chunk_073.c.o(.text)
        build/src/game/rc/ynFpTex.c.o(.text)
        build/src/chunks/chunk_074.c.o(.text)
        build/src/game/rc/ynSea.c.o(.text)
        build/src/chunks/chunk_075.c.o(.text)
        build/src/game/rc/dt/rcdtChunk.c.o(.text)
        build/src/chunks/chunk_076.c.o(.text)
        build/src/game/rc/dt/rcdtParse.c.o(.text)
        build/src/chunks/chunk_077.c.o(.text)
        build/src/game/rc/dt/rcdtRsd2.c.o(.text)
        build/src/chunks/chunk_078.c.o(.text)
        build/src/game/rc/rcefMain.c.o(.text)
        build/src/chunks/chunk_079.c.o(.text)
        build/src/game/rc/rcefBattle.c.o(.text)
        build/src/chunks/chunk_080.c.o(.text)
        build/src/game/rc/fx/rcfxParticle.c.o(.text)
        build/src/chunks/chunk_081.c.o(.text)
        build/src/game/battle/ms_camera.c.o(.text)
        build/src/chunks/chunk_082.c.o(.text)
        build/src/game/battle/ms_vector.c.o(.text)
        build/src/chunks/chunk_083.c.o(.text)
        build/src/game/battle/ms_atel.c.o(.text)
        build/src/game/battle/ms_formation.c.o(.text)
        build/src/chunks/chunk_084.c.o(.text)
        build/src/chunks/chunk_085.c.o(.text)
        build/src/game/battle/ms_chr_pos.c.o(.text)
        build/src/chunks/chunk_086.c.o(.text)
        build/src/game/battle/ms_chr_init.c.o(.text)
        build/src/chunks/chunk_087.c.o(.text)
        build/src/chunks/chunk_088.c.o(.text)
        build/src/chunks/chunk_089.c.o(.text)
        build/src/chunks/chunk_090.c.o(.text)
        build/src/chunks/chunk_091.c.o(.text)
        build/src/chunks/chunk_092.c.o(.text)
        build/src/game/battle/ms_number.c.o(.text)
        build/src/chunks/chunk_093.c.o(.text)
        build/src/chunks/chunk_094.c.o(.text)
        build/src/game/battle/ms_sep3d.c.o(.text)
        build/src/chunks/chunk_095.c.o(.text)
        build/src/game/battle/ms_effect_cam.c.o(.text)
        build/src/chunks/chunk_096.c.o(.text)
        build/src/chunks/chunk_097.c.o(.text)
        build/src/game/battle/ms_native_motion.c.o(.text)
        build/src/chunks/chunk_098.c.o(.text)
        build/src/chunks/chunk_099.c.o(.text)
        build/src/game/battle/ms_native_action_time.c.o(.text)
        build/src/chunks/chunk_100.c.o(.text)
        build/src/game/battle/ms_native_action_effect.c.o(.text)
        build/src/chunks/chunk_101.c.o(.text)
        build/src/chunks/chunk_102.c.o(.text)
        build/src/chunks/chunk_103.c.o(.text)
        build/src/chunks/chunk_104.c.o(.text)
        build/src/chunks/chunk_105.c.o(.text)
        build/src/chunks/chunk_106.c.o(.text)
        build/src/chunks/chunk_107.c.o(.text)
        build/src/game/menu/to/to_mes_font.c.o(.text)
        build/src/chunks/chunk_108.c.o(.text)
        build/src/chunks/chunk_109.c.o(.text)
        build/src/chunks/chunk_110.c.o(.text)
        build/src/chunks/chunk_111.c.o(.text)
        build/src/chunks/chunk_112.c.o(.text)
        build/src/chunks/chunk_113.c.o(.text)
        build/src/sdk/newlib/libc/stdlib/atof.c.o(.text)
        build/src/chunks/chunk_114.c.o(.text)
        build/src/chunks/chunk_115.c.o(.text)
        build/src/chunks/chunk_116.c.o(.text)
        build/src/chunks/chunk_117.c.o(.text)
        build/src/game/menu/tk/tk_dummy_pad.c.o(.text)
        build/src/chunks/chunk_118.c.o(.text)
        build/src/game/menu/tk/tk_result.c.o(.text)
        build/src/chunks/chunk_119.c.o(.text)
        build/src/chunks/chunk_120.c.o(.text)
        build/src/chunks/chunk_121.c.o(.text)
        build/src/chunks/chunk_122.c.o(.text)
        build/src/chunks/chunk_123.c.o(.text)
        build/src/chunks/chunk_124.c.o(.text)
        build/src/game/menu/tk/tk_name.c.o(.text)
        build/src/chunks/chunk_125.c.o(.text)
        build/src/chunks/chunk_126.c.o(.text)
        build/src/chunks/chunk_127.c.o(.text)
        build/src/game/sqs/decode.c.o(.text)
        build/src/chunks/chunk_128.c.o(.text)
        build/src/game/sqs/read_debug.c.o(.text)
        build/src/chunks/chunk_129.c.o(.text)
        build/src/game/abm/nkz_balance_stats.c.o(.text)
        build/src/game/particle/eiProg/pppMain.c.o(.text)
        build/src/chunks/chunk_130.c.o(.text)
        build/src/game/particle/eiProg/pppField.c.o(.text)
        build/src/chunks/chunk_131.c.o(.text)
        build/src/game/particle/eiProg/pppHeap.c.o(.text)
        build/src/chunks/chunk_132.c.o(.text)
        build/src/game/particle/pppKey.c.o(.text)
        build/src/chunks/chunk_133.c.o(.text)
        build/src/game/particle/pppPoint.c.o(.text)
        build/src/chunks/chunk_134.c.o(.text)
        build/src/game/particle/eiProg/pppMatrix.c.o(.text)
        build/src/chunks/chunk_135.c.o(.text)
        build/src/game/particle/pppDraw.c.o(.text)
        build/src/game/particle/pppRand.c.o(.text)
        build/src/chunks/chunk_136.c.o(.text)
        build/src/game/particle/pppSRandShort.c.o(.text)
        build/src/chunks/chunk_137.c.o(.text)
        build/src/game/particle/eiProg/pppYanagi.c.o(.text)
        build/src/chunks/chunk_138.c.o(.text)
        build/src/game/particle/pppFpLight.c.o(.text)
        build/src/chunks/chunk_139.c.o(.text)
        build/src/game/particle/pppLoop.c.o(.text)
        build/src/chunks/chunk_140.c.o(.text)
        build/src/game/particle/pppMirror.c.o(.text)
        build/src/chunks/chunk_141.c.o(.text)
        build/src/game/particle/pppFieldShape.c.o(.text)
        build/src/chunks/chunk_142.c.o(.text)
        build/src/game/particle/pppFilter.c.o(.text)
        build/src/game/particle/keLens.c.o(.text)
        build/src/game/particle/keTrail.c.o(.text)
        build/src/chunks/chunk_143.c.o(.text)
        build/src/game/particle/eiProg/pppMaterial.c.o(.text)
        build/src/chunks/chunk_144.c.o(.text)
        build/src/game/particle/eiProg/pppRibbon.c.o(.text)
        build/src/chunks/chunk_145.c.o(.text)
        build/src/game/particle/eiProg/pppLens.c.o(.text)
        build/src/chunks/chunk_146.c.o(.text)
        build/src/game/particle/pppDrawEx.c.o(.text)
        build/src/chunks/chunk_147.c.o(.text)
        build/src/chunks/chunk_148.c.o(.text)
        build/src/game/op/opus.c.o(.text)
        build/src/chunks/chunk_149.c.o(.text)
        build/src/chunks/chunk_150.c.o(.text)
        build/src/game/op/opu/opu_control.c.o(.text)
        build/src/chunks/chunk_151.c.o(.text)
        build/src/game/op/opu/opu_vector_chr.c.o(.text)
        build/src/chunks/chunk_152.c.o(.text)
        build/src/game/op/opu/opu_unit.c.o(.text)
        build/src/chunks/chunk_153.c.o(.text)
        build/src/game/op/opu_color.c.o(.text)
        build/src/game/op/opu/opu_model.c.o(.text)
        build/src/chunks/chunk_154.c.o(.text)
        build/src/game/op/opp_anim.c.o(.text)
        build/src/chunks/chunk_155.c.o(.text)
        build/src/game/op/opp_anim_cmd.c.o(.text)
        build/src/chunks/chunk_156.c.o(.text)
        build/src/game/op/opp_model.c.o(.text)
        build/src/chunks/chunk_157.c.o(.text)
        build/src/game/op/op_ot_flash.c.o(.text)
        build/src/game/op/op_scratch.c.o(.text)
        build/src/chunks/chunk_158.c.o(.text)
        build/src/game/op/op_oef2.c.o(.text)
        build/src/game/op/op_math.c.o(.text)
        build/src/chunks/chunk_159.c.o(.text)
        build/src/game/op/op_shape.c.o(.text)
        build/src/chunks/chunk_160.c.o(.text)
        build/src/game/op/op_md_light.c.o(.text)
        build/src/chunks/chunk_161.c.o(.text)
        build/src/chunks/chunk_162.c.o(.text)
        build/src/chunks/chunk_163.c.o(.text)
        build/src/chunks/chunk_164.c.o(.text)
        build/src/chunks/chunk_165.c.o(.text)
        build/src/chunks/chunk_166.c.o(.text)
        build/src/game/tk/tk_pad.c.o(.text)
        build/src/game/tk/tk_syncv.c.o(.text)
        build/src/chunks/chunk_167.c.o(.text)
        build/src/chunks/chunk_168.c.o(.text)
        build/src/game/snd/snd_foot.c.o(.text)
        build/src/chunks/chunk_169.c.o(.text)
        build/src/game/snd/snd_load.c.o(.text)
        build/src/chunks/chunk_170.c.o(.text)
        build/src/game/tk/tk_mc.c.o(.text)
        build/src/chunks/chunk_171.c.o(.text)
        build/src/game/platform/ffx_mode.c.o(.text)
        build/src/chunks/chunk_172.c.o(.text)
        build/src/sdk/libgraph/libgraph.c.o(.text)
        build/src/sdk/libdma/libdma.c.o(.text)
        build/src/game/platform/devvu0_busy.c.o(.text)
        build/src/game/platform/devvu0_reset.c.o(.text)
        build/src/game/platform/devvu0_pause.c.o(.text)
        build/src/game/platform/devvu0_stop.c.o(.text)
        build/src/game/platform/devvu0.c.o(.text)
        build/src/game/platform/devvu_mem.c.o(.text)
        build/src/chunks/chunk_173.c.o(.text)
        build/src/game/platform/devvu1.c.o(.text)
        build/src/game/platform/devvu1_state.c.o(.text)
        build/src/game/platform/vu0_math.c.o(.text)
        build/src/sdk/libpad/libpad.c.o(.text)
        build/src/sdk/libmc/libmc.c.o(.text)
        build/src/chunks/chunk_174.c.o(.text)
        build/src/sdk/libipu/ipu.c.o(.text)
        build/src/sdk/newlib/libm/math/e_acos.c.o(.text)
        build/src/sdk/newlib/libm/math/e_atan2.c.o(.text)
        build/src/sdk/newlib/libm/math/e_fmod.c.o(.text)
        build/src/sdk/newlib/libm/math/e_pow.c.o(.text)
        build/src/sdk/newlib/libm/math/e_rem_pio2.c.o(.text)
        build/src/sdk/newlib/libm/math/e_sqrt.c.o(.text)
        build/src/sdk/newlib/libm/math/ef_acos.c.o(.text)
        build/src/sdk/newlib/libm/math/ef_atan2.c.o(.text)
        build/src/sdk/newlib/libm/math/ef_fmod.c.o(.text)
        build/src/sdk/newlib/libm/math/ef_rem_pio2.c.o(.text)
        build/src/sdk/newlib/libm/math/ef_sqrt.c.o(.text)
        build/src/sdk/newlib/libm/math/k_cos.c.o(.text)
        build/src/sdk/newlib/libm/math/k_rem_pio2.c.o(.text)
        build/src/sdk/newlib/libm/math/k_sin.c.o(.text)
        build/src/sdk/newlib/libm/math/kf_cos.c.o(.text)
        build/src/sdk/newlib/libm/math/kf_rem_pio2.c.o(.text)
        build/src/sdk/newlib/libm/math/kf_sin.c.o(.text)
        build/src/sdk/newlib/libm/math/kf_tan.c.o(.text)
        build/src/sdk/newlib/libm/math/s_atan.c.o(.text)
        build/src/sdk/newlib/libm/common/s_copysign.c.o(.text)
        build/src/sdk/newlib/libm/math/s_cos.c.o(.text)
        build/src/sdk/newlib/libm/math/s_fabs.c.o(.text)
        build/src/sdk/newlib/libm/common/s_finite.c.o(.text)
        build/src/sdk/newlib/libm/math/s_floor.c.o(.text)
        build/src/sdk/newlib/libm/math/s_isnan.c.o(.text)
        build/src/sdk/newlib/libm/common/s_matherr.c.o(.text)
        build/src/sdk/newlib/libm/common/s_rint.c.o(.text)
        build/src/sdk/newlib/libm/common/s_scalbn.c.o(.text)
        build/src/sdk/newlib/libm/math/s_sin.c.o(.text)
        build/src/sdk/newlib/libm/math/sf_atan.c.o(.text)
        build/src/sdk/newlib/libm/common/sf_copysign.c.o(.text)
        build/src/sdk/newlib/libm/math/sf_cos.c.o(.text)
        build/src/sdk/newlib/libm/math/sf_fabs.c.o(.text)
        build/src/sdk/newlib/libm/math/sf_floor.c.o(.text)
        build/src/sdk/newlib/libm/math/sf_isnan.c.o(.text)
        build/src/sdk/newlib/libm/common/sf_scalbn.c.o(.text)
        build/src/sdk/newlib/libm/math/sf_sin.c.o(.text)
        build/src/sdk/newlib/libm/math/sf_tan.c.o(.text)
        build/src/sdk/newlib/libm/math/w_acos.c.o(.text)
        build/src/sdk/newlib/libm/math/w_atan2.c.o(.text)
        build/src/sdk/newlib/libm/math/w_fmod.c.o(.text)
        build/src/sdk/newlib/libm/math/w_pow.c.o(.text)
        build/src/sdk/newlib/libm/math/w_sqrt.c.o(.text)
        build/src/sdk/newlib/libm/math/wf_acos.c.o(.text)
        build/src/sdk/newlib/libm/math/wf_atan2.c.o(.text)
        build/src/sdk/newlib/libm/math/wf_fmod.c.o(.text)
        build/src/sdk/newlib/libm/math/wf_sqrt.c.o(.text)
        . = 0x32e920 - 0x100000;
        build/src/chunks/chunk_175.c.o(.text)
        build/src/chunks/chunk_176.c.o(.text)
        build/src/sdk/libgraph/texenv.c.o(.text)
        build/src/sdk/newlib/libm/common/s_modf.c.o(.text)
        build/src/chunks/chunk_177.c.o(.text)
        build/src/sdk/libgcc/libgcc2.c.o(.text)
        build/src/sdk/libgcc/fp_bit.c.o(.text)
        build/src/chunks/chunk_178.c.o(.text)
        build/src/sdk/newlib/libc/stdlib/atoi.c.o(.text)
        build/src/sdk/newlib/libc/stdlib/atol.c.o(.text)
        build/src/sdk/newlib/libc/string/bzero.c.o(.text)
        build/src/chunks/chunk_179.c.o(.text)
        build/src/sdk/newlib/libc/stdio/fclose.c.o(.text)
        build/src/sdk/newlib/libc/stdio/fflush.c.o(.text)
        build/src/sdk/newlib/libc/stdio/findfp.c.o(.text)
        build/src/sdk/newlib/libc/stdio/fprintf.c.o(.text)
        build/src/sdk/newlib/libc/stdio/fopen.c.o(.text)
        build/src/chunks/chunk_180.c.o(.text)
        build/src/sdk/newlib/libc/stdlib/freer.c.o(.text)
        build/src/sdk/newlib/libc/stdio/fseek.c.o(.text)
        build/src/sdk/newlib/libc/reent/fstatr.c.o(.text)
        build/src/sdk/newlib/libc/stdio/fwalk.c.o(.text)
        build/src/sdk/newlib/libc/stdlib/getenv.c.o(.text)
        build/src/sdk/newlib/libc/stdlib/getenv_r.c.o(.text)
        build/src/chunks/chunk_181.c.o(.text)
        build/src/sdk/newlib/libc/stdio/makebuf.c.o(.text)
        build/src/chunks/chunk_182.c.o(.text)
        build/src/sdk/newlib/libc/machine/r5900/memchr.S.o(.text)
        build/src/sdk/newlib/libc/machine/r5900/memcmp.S.o(.text)
        build/src/sdk/newlib/libc/machine/r5900/memcpy.S.o(.text)
        build/src/sdk/newlib/libc/machine/r5900/memmove.S.o(.text)
        build/src/sdk/newlib/libc/machine/r5900/memset.S.o(.text)
        build/src/chunks/chunk_183.c.o(.text)
        build/src/sdk/newlib/libc/reent/openr.c.o(.text)
        build/src/chunks/chunk_184.c.o(.text)
        build/src/sdk/newlib/libc/stdio/puts.c.o(.text)
        build/src/sdk/newlib/libc/stdlib/qsort.c.o(.text)
        build/src/sdk/newlib/libc/stdlib/rand.c.o(.text)
        build/src/sdk/newlib/libc/stdio/refill.c.o(.text)
        build/src/chunks/chunk_185.c.o(.text)
        build/src/sdk/newlib/libc/stdio/sscanf.c.o(.text)
        build/src/sdk/newlib/libc/stdio/stdio.c.o(.text)
        build/src/sdk/newlib/libc/string/strcasecmp.c.o(.text)
        build/src/sdk/newlib/libc/machine/r5900/strcat.S.o(.text)
        build/src/sdk/newlib/libc/machine/r5900/strchr.S.o(.text)
        build/src/sdk/newlib/libc/machine/r5900/strcmp.S.o(.text)
        build/src/sdk/newlib/libc/machine/r5900/strcpy.S.o(.text)
        build/src/sdk/newlib/libc/machine/r5900/strlen.S.o(.text)
        build/src/sdk/newlib/libc/string/strncasecmp.c.o(.text)
        build/src/sdk/newlib/libc/machine/r5900/strncmp.S.o(.text)
        build/src/sdk/newlib/libc/machine/r5900/strncpy.S.o(.text)
        build/src/sdk/newlib/libc/string/strrchr.c.o(.text)
        build/src/chunks/chunk_186.c.o(.text)
        build/src/sdk/newlib/libc/string/strtok.c.o(.text)
        build/src/sdk/newlib/libc/string/strtok_r.c.o(.text)
        build/src/sdk/newlib/libc/stdlib/strtol.c.o(.text)
        build/src/sdk/newlib/libc/stdlib/system.c.o(.text)
        build/src/sdk/newlib/libc/ctype/tolower.c.o(.text)
        build/src/chunks/chunk_187.c.o(.text)
        build/src/sdk/newlib/libc/stdio/wsetup.c.o(.text)
        build/src/sdk/newlib/libc/reent/closer.c.o(.text)
        build/src/chunks/chunk_188.c.o(.text)
        build/src/sdk/newlib/libc/stdio/flags.c.o(.text)
        build/src/sdk/newlib/libc/stdio/fread.c.o(.text)
        build/src/sdk/newlib/libc/stdio/fvwrite.c.o(.text)
        build/src/chunks/chunk_189.c.o(.text)
        build/src/sdk/newlib/libc/stdlib/mbtowc_r.c.o(.text)
        build/src/sdk/newlib/libc/stdlib/mprec.c.o(.text)
        build/src/chunks/chunk_190.c.o(.text)
        build/src/sdk/newlib/libm/math/s_isinf.c.o(.text)
        build/src/sdk/newlib/libc/stdlib/strtoul.c.o(.text)
        build/src/sdk/newlib/libc/stdio/ungetc.c.o(.text)
        build/src/sdk/newlib/libc/stdlib/callocr.c.o(.text)
        build/src/sdk/newlib/libc/stdlib/reallocr.c.o(.text)
        . = 0x34a500 - 0x100000;
        build/src/chunks/chunk_191.c.o(.text)
        build/src/chunks/chunk_192.c.o(.text)
        build/src/sdk/libkernl/tty.c.o(.text)
        build/src/chunks/chunk_193.c.o(.text)
        build/src/sdk/libkernl/ee_sifrpc.c.o(.text)
        build/src/chunks/chunk_194.c.o(.text)
        build/src/sdk/libkernl/ee_loadfile.c.o(.text)
        build/src/sdk/libkernl/iopreset.c.o(.text)
        func_0012FEF0 = func_0012FE68 + 0x88;
        func_0012FF94 = func_0012FE68 + 0x12c;
        func_00130284 = func_001301E8 + 0x9c;
        func_0013032C = func_001301E8 + 0x144;
        func_00175410 = func_001753D8 + 0x38;
        func_001755FC = func_001754A8 + 0x154;
        func_00175800 = func_00175730 + 0xd0;
        func_0018BD28 = func_0018BC08 + 0x120;
        func_0018CEB8 = func_0018CC10 + 0x2a8;
        func_001988C0 = func_001987B8 + 0x108;
        func_00198E70 = func_00198CF8 + 0x178;
        func_0019C218 = func_0019C0B8 + 0x160;
        func_0019E318 = func_0019E308 + 0x10;
        func_001A0188 = func_001A0170 + 0x18;
        func_001A03A0 = func_001A0198 + 0x208;
        func_001A0B60 = func_001A0B58 + 0x8;
        func_001A1290 = func_001A0CE0 + 0x5b0;
        func_001A1298 = func_001A0CE0 + 0x5b8;
        func_001A1BC0 = func_001A1B50 + 0x70;
        func_001A3618 = func_001A35A8 + 0x70;
        func_001A37C8 = func_001A36D0 + 0xf8;
        func_001A3868 = func_001A36D0 + 0x198;
        func_001A3898 = func_001A36D0 + 0x1c8;
        func_001A4CF0 = func_001A4C88 + 0x68;
        func_001A5090 = func_001A4FF8 + 0x98;
        func_001A56D0 = func_001A56A8 + 0x28;
        func_001A56D8 = func_001A56A8 + 0x30;
        func_001A6AF0 = func_001A6A98 + 0x58;
        func_001A6C18 = func_001A6C08 + 0x10;
        func_001A6C30 = func_001A6C08 + 0x28;
        func_001A6C68 = func_001A6C08 + 0x60;
        func_001A6CD8 = func_001A6C08 + 0xd0;
        func_001A6CF0 = func_001A6C08 + 0xe8;
        func_001A6D40 = func_001A6D28 + 0x18;
        func_001A6D70 = func_001A6D48 + 0x28;
        func_001A6D80 = func_001A6D48 + 0x38;
        func_001A6EA8 = func_001A6E58 + 0x50;
        func_001A77F8 = func_001A7728 + 0xd0;
        func_001A78C0 = func_001A78B8 + 0x8;
        func_001A7918 = func_001A7908 + 0x10;
        func_001A7B00 = func_001A7A10 + 0xf0;
        func_001A7FD0 = func_001A7FA8 + 0x28;
        func_001A7FF8 = func_001A7FA8 + 0x50;
        func_001A8020 = func_001A7FA8 + 0x78;
        func_001A8270 = func_001A8110 + 0x160;
        func_001A8478 = func_001A8390 + 0xe8;
        func_001A84E0 = func_001A8390 + 0x150;
        func_001A8578 = func_001A8390 + 0x1e8;
        func_001A85A8 = func_001A8390 + 0x218;
        func_001A8618 = func_001A8390 + 0x288;
        func_001A8678 = func_001A8390 + 0x2e8;
        func_001A9198 = func_001A9110 + 0x88;
        func_001A94B8 = func_001A94A0 + 0x18;
        func_001A9648 = func_001A9610 + 0x38;
        func_001A96A8 = func_001A9688 + 0x20;
        func_001AA8A8 = func_001AA7E0 + 0xc8;
        func_001AA910 = func_001AA7E0 + 0x130;
        func_001AAC68 = func_001AAC38 + 0x30;
        func_001ABDD0 = func_001ABD98 + 0x38;
        func_001AC830 = func_001AC7C8 + 0x68;
        func_001ADA28 = func_001AD970 + 0xb8;
        func_001ADF78 = func_001AD970 + 0x608;
        func_001AF2C8 = func_001AF298 + 0x30;
        func_001B0598 = func_001B0590 + 0x8;
        func_001B0898 = func_001B0890 + 0x8;
        func_001B0A68 = func_001B0900 + 0x168;
        func_001B0B10 = func_001B0900 + 0x210;
        func_001B0B28 = func_001B0B20 + 0x8;
        func_001B0B88 = func_001B0B20 + 0x68;
        func_001B0D08 = func_001B0BD0 + 0x138;
        func_001B0D60 = func_001B0D10 + 0x50;
        func_001B0EE0 = func_001B0EC8 + 0x18;
        func_001B1048 = func_001B0FF8 + 0x50;
        func_001B14A8 = func_001B11B8 + 0x2f0;
        func_001B1DE8 = func_001B1C18 + 0x1d0;
        func_001B1F78 = func_001B1F30 + 0x48;
        func_001B20F8 = func_001B2020 + 0xd8;
        func_001B3200 = func_001B2468 + 0xd98;
        func_001B3808 = func_001B36C8 + 0x140;
        func_001B3910 = func_001B3898 + 0x78;
        func_001B5E50 = func_001B5E18 + 0x38;
        func_001B6058 = func_001B5FD8 + 0x80;
        func_00266818 = func_00266808 + 0x10;
        func_00266990 = func_00266980 + 0x10;
        func_00266B10 = func_00266AF8 + 0x18;
        func_00266CE0 = func_00266CC8 + 0x18;
        func_00288F34 = func_00288988 + 0x5ac;
        func_00288FE4 = func_00288988 + 0x65c;
        func_00289094 = func_00288988 + 0x70c;
        func_00315768 = func_003156F8 + 0x70;
        func_00321EC0 = func_00321E90 + 0x30;
        func_00321F68 = func_00321F38 + 0x30;
        func_00322010 = func_00321FE0 + 0x30;
        func_0034B780 = func_0034B6A8 + 0xd8;
    }
    . = 0x352d00;
    .data : SUBALIGN(1) {
        . = 0x352d00 - 0x352d00;
        build/build/cut/data.data_00352D00.s.o(.data)
        . = 0x479880 - 0x352d00;
        build/src/game/tk/tk_pad.c.o(.data.tk_pad_bits)
        . = 0x479889 - 0x352d00;
        build/build/cut/data.data_00479889.s.o(.data)
        . = 0x479890 - 0x352d00;
        build/src/game/tk/tk_pad.c.o(.data.tk_pad_repeat)
        . = 0x479898 - 0x352d00;
        build/build/cut/data.data_00479898.s.o(.data)
        . = 0x47d898 - 0x352d00;
        build/src/game/snd/snd_load.c.o(.data.snd_common_waves)
        . = 0x47d8b8 - 0x352d00;
        build/build/cut/data.data_0047D8B8.s.o(.data)
        . = 0x47dccc - 0x352d00;
        build/src/sdk/libmc/libmc.c.o(.data.mc_sema)
        . = 0x47dcd0 - 0x352d00;
        build/build/cut/data.data_0047DCD0.s.o(.data)
        . = 0x47f790 - 0x352d00;
        build/src/sdk/libipu/ipu.c.o(.data.ipu_quant)
        . = 0x47f7e0 - 0x352d00;
        build/src/sdk/libipu/ipu.c.o(.data.ipu_vq)
        . = 0x47f800 - 0x352d00;
        build/build/cut/data.data_0047F800.s.o(.data)
    }
    . = 0x482680;
    .rodata : SUBALIGN(1) {   /* every piece/table is placed by an explicit `. = ADDR` */
        . = 0x482680 - 0x482680;
        build/asm/data/rodata/piece_00482680.s.o(.rodata)
        . = 0x482a70 - 0x482680;
        build/src/chunks/chunk_000.c.o(.rodata.jtbl_00482A70)
        . = 0x482c50 - 0x482680;
        build/src/chunks/chunk_000.c.o(.rodata.jtbl_00482C50)
        . = 0x482cb0 - 0x482680;
        build/src/chunks/chunk_000.c.o(.rodata.jtbl_00482CB0)
        . = 0x482cd0 - 0x482680;
        build/asm/data/rodata/piece_00482CD0.s.o(.rodata)
        . = 0x482fa0 - 0x482680;
        build/src/chunks/chunk_001.c.o(.rodata.jtbl_00482FA0)
        . = 0x482fe0 - 0x482680;
        build/asm/data/rodata/piece_00482FE0.s.o(.rodata)
        . = 0x4835c0 - 0x482680;
        build/src/chunks/chunk_003.c.o(.rodata.jtbl_004835C0)
        . = 0x4835e0 - 0x482680;
        build/src/chunks/chunk_003.c.o(.rodata.jtbl_004835E0)
        . = 0x483600 - 0x482680;
        build/src/chunks/chunk_003.c.o(.rodata.jtbl_00483600)
        . = 0x483620 - 0x482680;
        build/asm/data/rodata/piece_00483620.s.o(.rodata)
        . = 0x4837b0 - 0x482680;
        build/src/chunks/chunk_004.c.o(.rodata.jtbl_004837B0)
        . = 0x483828 - 0x482680;
        build/asm/data/rodata/piece_00483828.s.o(.rodata)
        . = 0x4839a0 - 0x482680;
        build/src/chunks/chunk_004.c.o(.rodata.jtbl_004839A0)
        . = 0x4839b8 - 0x482680;
        build/asm/data/rodata/piece_004839B8.s.o(.rodata)
        . = 0x483b10 - 0x482680;
        build/src/chunks/chunk_005.c.o(.rodata.jtbl_00483B10)
        . = 0x483b28 - 0x482680;
        build/asm/data/rodata/piece_00483B28.s.o(.rodata)
        . = 0x484410 - 0x482680;
        build/src/chunks/chunk_010.c.o(.rodata.jtbl_00484410)
        . = 0x484438 - 0x482680;
        build/asm/data/rodata/piece_00484438.s.o(.rodata)
        . = 0x484640 - 0x482680;
        build/src/game/main/sg_filter.c.o(.rodata.jtbl_00484640)
        . = 0x484670 - 0x482680;
        build/src/chunks/chunk_013.c.o(.rodata.jtbl_00484670)
        . = 0x484688 - 0x482680;
        build/asm/data/rodata/piece_00484688.s.o(.rodata)
        . = 0x484db0 - 0x482680;
        build/src/game/main/mem.c.o(.rodata.jtbl_00484DB0)
        . = 0x484df0 - 0x482680;
        build/src/game/main/mem.c.o(.rodata.jtbl_00484DF0)
        . = 0x484e08 - 0x482680;
        build/asm/data/rodata/piece_00484E08.s.o(.rodata)
        . = 0x485920 - 0x482680;
        build/src/chunks/chunk_021.c.o(.rodata.jtbl_00485920)
        . = 0x485940 - 0x482680;
        build/src/chunks/chunk_021.c.o(.rodata.jtbl_00485940)
        . = 0x485960 - 0x482680;
        build/src/game/atel/atel_cmd_effect.c.o(.rodata.jtbl_00485960)
        . = 0x485980 - 0x482680;
        build/src/chunks/chunk_030.c.o(.rodata.jtbl_00485980)
        . = 0x4859d0 - 0x482680;
        build/src/chunks/chunk_030.c.o(.rodata.jtbl_004859D0)
        . = 0x4859f0 - 0x482680;
        build/asm/data/rodata/piece_004859F0.s.o(.rodata)
        . = 0x485c30 - 0x482680;
        build/src/chunks/chunk_035.c.o(.rodata.jtbl_00485C30)
        . = 0x485c48 - 0x482680;
        build/asm/data/rodata/piece_00485C48.s.o(.rodata)
        . = 0x485e50 - 0x482680;
        build/src/game/atel/atel_actor.c.o(.rodata.cjt0)
        . = 0x485e70 - 0x482680;
        build/asm/data/rodata/piece_00485E70.s.o(.rodata)
        . = 0x485ef0 - 0x482680;
        build/src/game/atel/atel_script.c.o(.rodata.cjt0)
        . = 0x485f10 - 0x482680;
        build/src/game/atel/atel_script.c.o(.rodata.cjt1)
        . = 0x485f30 - 0x482680;
        build/src/game/atel/atel_script.c.o(.rodata.cjt2)
        . = 0x485f50 - 0x482680;
        build/src/game/atel/atel_script.c.o(.rodata.cjt3)
        . = 0x485f70 - 0x482680;
        build/src/game/atel/atel_script.c.o(.rodata.cjt4)
        . = 0x485f90 - 0x482680;
        build/src/game/atel/atel_script.c.o(.rodata.jtbl_00485F90)
        . = 0x485fc0 - 0x482680;
        build/src/game/atel/atel_script.c.o(.rodata.jtbl_00485FC0)
        . = 0x485fd8 - 0x482680;
        build/asm/data/rodata/piece_00485FD8.s.o(.rodata)
        . = 0x485fe0 - 0x482680;
        build/src/game/atel/atel_script.c.o(.rodata.cjt5)
        . = 0x486000 - 0x482680;
        build/src/game/atel/atel_script.c.o(.rodata.cjt6)
        . = 0x486030 - 0x482680;
        build/src/game/atel/atel_script.c.o(.rodata.cjt7)
        . = 0x486050 - 0x482680;
        build/src/game/atel/atel_script.c.o(.rodata.cjt8)
        . = 0x4860b0 - 0x482680;
        build/src/game/atel/atel_script.c.o(.rodata.cjt9)
        . = 0x486120 - 0x482680;
        build/src/game/atel/atel_script.c.o(.rodata.cjt10)
        . = 0x486170 - 0x482680;
        build/src/game/atel/atel_script.c.o(.rodata.jtbl_00486170)
        . = 0x486360 - 0x482680;
        build/src/game/atel/atel_ctrl.c.o(.rodata.jtbl_00486360)
        . = 0x486380 - 0x482680;
        build/src/game/atel/atel_ctrl.c.o(.rodata.jtbl_00486380)
        . = 0x486398 - 0x482680;
        build/asm/data/rodata/piece_00486398.s.o(.rodata)
        . = 0x486430 - 0x482680;
        build/src/game/atel/atel_battle.c.o(.rodata.jtbl_00486430)
        . = 0x486458 - 0x482680;
        build/asm/data/rodata/piece_00486458.s.o(.rodata)
        . = 0x486480 - 0x482680;
        build/src/game/atel/atel_battle.c.o(.rodata.cjt0)
        . = 0x4864a0 - 0x482680;
        build/asm/data/rodata/piece_004864A0.s.o(.rodata)
        . = 0x4864b0 - 0x482680;
        build/src/game/atel/atel_battle.c.o(.rodata.cjt1)
        . = 0x4864c8 - 0x482680;
        build/asm/data/rodata/piece_004864C8.s.o(.rodata)
        . = 0x4864d0 - 0x482680;
        build/src/game/atel/atel_battle.c.o(.rodata.jtbl_004864D0)
        . = 0x486520 - 0x482680;
        build/asm/data/rodata/piece_00486520.s.o(.rodata)
        . = 0x486560 - 0x482680;
        build/src/chunks/chunk_039.c.o(.rodata.jtbl_00486560)
        . = 0x486580 - 0x482680;
        build/src/game/atel/atel_field.c.o(.rodata.jtbl_00486580)
        . = 0x4865a0 - 0x482680;
        build/src/game/atel/atel_field.c.o(.rodata.jtbl_004865A0)
        . = 0x4865c0 - 0x482680;
        build/src/game/atel/atel_field.c.o(.rodata.jtbl_004865C0)
        . = 0x4865e0 - 0x482680;
        build/asm/data/rodata/piece_004865E0.s.o(.rodata)
        . = 0x486620 - 0x482680;
        build/src/chunks/chunk_040.c.o(.rodata.jtbl_00486620)
        . = 0x486640 - 0x482680;
        build/src/chunks/chunk_040.c.o(.rodata.jtbl_00486640)
        . = 0x486658 - 0x482680;
        build/asm/data/rodata/piece_00486658.s.o(.rodata)
        . = 0x486690 - 0x482680;
        build/src/chunks/chunk_040.c.o(.rodata.jtbl_00486690)
        . = 0x486770 - 0x482680;
        build/src/game/atel/atel_event.c.o(.rodata.jtbl_00486770)
        . = 0x486790 - 0x482680;
        build/asm/data/rodata/piece_00486790.s.o(.rodata)
        . = 0x486870 - 0x482680;
        build/src/game/atel/atel_event.c.o(.rodata.cjt0)
        . = 0x486890 - 0x482680;
        build/asm/data/rodata/piece_00486890.s.o(.rodata)
        . = 0x486b60 - 0x482680;
        build/src/game/atel/atel_event.c.o(.rodata.jtbl_00486B60)
        . = 0x486b80 - 0x482680;
        build/src/game/atel/atel_event.c.o(.rodata.jtbl_00486B80)
        . = 0x486ba0 - 0x482680;
        build/asm/data/rodata/piece_00486BA0.s.o(.rodata)
        . = 0x486c50 - 0x482680;
        build/src/game/atel/atel_event.c.o(.rodata.jtbl_00486C50)
        . = 0x486c70 - 0x482680;
        build/src/game/atel/atel_event.c.o(.rodata.jtbl_00486C70)
        . = 0x486c90 - 0x482680;
        build/asm/data/rodata/piece_00486C90.s.o(.rodata)
        . = 0x487860 - 0x482680;
        build/src/chunks/chunk_051.c.o(.rodata.jtbl_00487860)
        . = 0x487878 - 0x482680;
        build/asm/data/rodata/piece_00487878.s.o(.rodata)
        . = 0x487920 - 0x482680;
        build/src/chunks/chunk_051.c.o(.rodata.jtbl_00487920)
        . = 0x487938 - 0x482680;
        build/asm/data/rodata/piece_00487938.s.o(.rodata)
        . = 0x4879d0 - 0x482680;
        build/src/chunks/chunk_052.c.o(.rodata.jtbl_004879D0)
        . = 0x4879f0 - 0x482680;
        build/src/chunks/chunk_052.c.o(.rodata.jtbl_004879F0)
        . = 0x487a10 - 0x482680;
        build/src/chunks/chunk_052.c.o(.rodata.jtbl_00487A10)
        . = 0x487a40 - 0x482680;
        build/src/chunks/chunk_052.c.o(.rodata.jtbl_00487A40)
        . = 0x487a70 - 0x482680;
        build/src/chunks/chunk_052.c.o(.rodata.jtbl_00487A70)
        . = 0x487aa0 - 0x482680;
        build/src/chunks/chunk_052.c.o(.rodata.jtbl_00487AA0)
        . = 0x487ad0 - 0x482680;
        build/src/chunks/chunk_052.c.o(.rodata.jtbl_00487AD0)
        . = 0x487b00 - 0x482680;
        build/src/chunks/chunk_052.c.o(.rodata.jtbl_00487B00)
        . = 0x487b30 - 0x482680;
        build/src/chunks/chunk_052.c.o(.rodata.jtbl_00487B30)
        . = 0x487b60 - 0x482680;
        build/src/chunks/chunk_052.c.o(.rodata.jtbl_00487B60)
        . = 0x487b90 - 0x482680;
        build/src/chunks/chunk_052.c.o(.rodata.jtbl_00487B90)
        . = 0x487bb8 - 0x482680;
        build/asm/data/rodata/piece_00487BB8.s.o(.rodata)
        . = 0x488870 - 0x482680;
        build/src/game/hddcopy.c.o(.rodata.cjt0)
        . = 0x488890 - 0x482680;
        build/asm/data/rodata/piece_00488890.s.o(.rodata)
        . = 0x489120 - 0x482680;
        build/src/chunks/chunk_057.c.o(.rodata.jtbl_00489120)
        . = 0x489140 - 0x482680;
        build/src/chunks/chunk_057.c.o(.rodata.jtbl_00489140)
        . = 0x489158 - 0x482680;
        build/asm/data/rodata/piece_00489158.s.o(.rodata)
        . = 0x489380 - 0x482680;
        build/src/game/yi/yiMap.c.o(.rodata.jtbl_00489380)
        . = 0x4893d8 - 0x482680;
        build/asm/data/rodata/piece_004893D8.s.o(.rodata)
        . = 0x4895c0 - 0x482680;
        build/src/chunks/chunk_060.c.o(.rodata.jtbl_004895C0)
        . = 0x4895e8 - 0x482680;
        build/asm/data/rodata/piece_004895E8.s.o(.rodata)
        . = 0x489610 - 0x482680;
        build/src/chunks/chunk_060.c.o(.rodata.jtbl_00489610)
        . = 0x4896d0 - 0x482680;
        build/src/chunks/chunk_060.c.o(.rodata.jtbl_004896D0)
        . = 0x489790 - 0x482680;
        build/src/chunks/chunk_060.c.o(.rodata.jtbl_00489790)
        . = 0x489848 - 0x482680;
        build/asm/data/rodata/piece_00489848.s.o(.rodata)
        . = 0x4899e0 - 0x482680;
        build/src/chunks/chunk_060.c.o(.rodata.jtbl_004899E0)
        . = 0x489a00 - 0x482680;
        build/src/chunks/chunk_060.c.o(.rodata.jtbl_00489A00)
        . = 0x489a60 - 0x482680;
        build/src/chunks/chunk_060.c.o(.rodata.jtbl_00489A60)
        . = 0x489ac8 - 0x482680;
        build/asm/data/rodata/piece_00489AC8.s.o(.rodata)
        . = 0x489b20 - 0x482680;
        build/src/chunks/chunk_060.c.o(.rodata.jtbl_00489B20)
        . = 0x489b78 - 0x482680;
        build/asm/data/rodata/piece_00489B78.s.o(.rodata)
        . = 0x489b90 - 0x482680;
        build/src/chunks/chunk_060.c.o(.rodata.jtbl_00489B90)
        . = 0x489be8 - 0x482680;
        build/asm/data/rodata/piece_00489BE8.s.o(.rodata)
        . = 0x489ea0 - 0x482680;
        build/src/chunks/chunk_060.c.o(.rodata.jtbl_00489EA0)
        . = 0x48a024 - 0x482680;
        build/asm/data/rodata/piece_0048A024.s.o(.rodata)
        . = 0x48a270 - 0x482680;
        build/src/chunks/chunk_061.c.o(.rodata.jtbl_0048A270)
        . = 0x48a290 - 0x482680;
        build/asm/data/rodata/piece_0048A290.s.o(.rodata)
        . = 0x48a360 - 0x482680;
        build/src/chunks/chunk_061.c.o(.rodata.jtbl_0048A360)
        . = 0x48a3d0 - 0x482680;
        build/src/chunks/chunk_061.c.o(.rodata.jtbl_0048A3D0)
        . = 0x48a438 - 0x482680;
        build/asm/data/rodata/piece_0048A438.s.o(.rodata)
        . = 0x48a9c0 - 0x482680;
        build/src/game/rc/bg/rcbgMain.c.o(.rodata.jtbl_0048A9C0)
        . = 0x48a9f0 - 0x482680;
        build/asm/data/rodata/piece_0048A9F0.s.o(.rodata)
        . = 0x48ab90 - 0x482680;
        build/src/chunks/chunk_067.c.o(.rodata.jtbl_0048AB90)
        . = 0x48aba8 - 0x482680;
        build/asm/data/rodata/piece_0048ABA8.s.o(.rodata)
        . = 0x48aca0 - 0x482680;
        build/src/game/rc/bg/rcbgFP.c.o(.rodata.cjt0)
        . = 0x48acb8 - 0x482680;
        build/asm/data/rodata/piece_0048ACB8.s.o(.rodata)
        . = 0x48ada0 - 0x482680;
        build/src/game/rc/dt/rcdtRsd2.c.o(.rodata.jtbl_0048ADA0)
        . = 0x48adb8 - 0x482680;
        build/asm/data/rodata/piece_0048ADB8.s.o(.rodata)
        . = 0x48ae70 - 0x482680;
        build/src/chunks/chunk_078.c.o(.rodata.jtbl_0048AE70)
        . = 0x48aeb8 - 0x482680;
        build/asm/data/rodata/piece_0048AEB8.s.o(.rodata)
        . = 0x48afd0 - 0x482680;
        build/src/chunks/chunk_081.c.o(.rodata.jtbl_0048AFD0)
        . = 0x48b020 - 0x482680;
        build/src/game/battle/ms_camera.c.o(.rodata.cjt0)
        . = 0x48b038 - 0x482680;
        build/asm/data/rodata/piece_0048B038.s.o(.rodata)
        . = 0x48b060 - 0x482680;
        build/src/game/battle/ms_camera.c.o(.rodata.jtbl_0048B060)
        . = 0x48b080 - 0x482680;
        build/src/game/battle/ms_camera.c.o(.rodata.jtbl_0048B080)
        . = 0x48b0a8 - 0x482680;
        build/asm/data/rodata/piece_0048B0A8.s.o(.rodata)
        . = 0x48b170 - 0x482680;
        build/src/chunks/chunk_083.c.o(.rodata.jtbl_0048B170)
        . = 0x48b198 - 0x482680;
        build/asm/data/rodata/piece_0048B198.s.o(.rodata)
        . = 0x48b2d0 - 0x482680;
        build/src/chunks/chunk_083.c.o(.rodata.jtbl_0048B2D0)
        . = 0x48b2e8 - 0x482680;
        build/asm/data/rodata/piece_0048B2E8.s.o(.rodata)
        . = 0x48b360 - 0x482680;
        build/src/chunks/chunk_083.c.o(.rodata.jtbl_0048B360)
        . = 0x48b390 - 0x482680;
        build/src/chunks/chunk_083.c.o(.rodata.jtbl_0048B390)
        . = 0x48b3e8 - 0x482680;
        build/asm/data/rodata/piece_0048B3E8.s.o(.rodata)
        . = 0x48b420 - 0x482680;
        build/src/chunks/chunk_083.c.o(.rodata.jtbl_0048B420)
        . = 0x48b440 - 0x482680;
        build/src/chunks/chunk_083.c.o(.rodata.jtbl_0048B440)
        . = 0x48b460 - 0x482680;
        build/src/chunks/chunk_083.c.o(.rodata.jtbl_0048B460)
        . = 0x48b480 - 0x482680;
        build/src/chunks/chunk_083.c.o(.rodata.jtbl_0048B480)
        . = 0x48b4a0 - 0x482680;
        build/asm/data/rodata/piece_0048B4A0.s.o(.rodata)
        . = 0x48b4d0 - 0x482680;
        build/src/game/battle/ms_atel.c.o(.rodata.jtbl_0048B4D0)
        . = 0x48b510 - 0x482680;
        build/src/game/battle/ms_formation.c.o(.rodata.jtbl_0048B510)
        . = 0x48b540 - 0x482680;
        build/asm/data/rodata/piece_0048B540.s.o(.rodata)
        . = 0x48b550 - 0x482680;
        build/src/chunks/chunk_086.c.o(.rodata.jtbl_0048B550)
        . = 0x48b5a0 - 0x482680;
        build/src/chunks/chunk_086.c.o(.rodata.jtbl_0048B5A0)
        . = 0x48b620 - 0x482680;
        build/asm/data/rodata/piece_0048B620.s.o(.rodata)
        . = 0x48b630 - 0x482680;
        build/src/game/battle/ms_chr_init.c.o(.rodata.jtbl_0048B630)
        . = 0x48b660 - 0x482680;
        build/src/game/battle/ms_chr_init.c.o(.rodata.jtbl_0048B660)
        . = 0x48b690 - 0x482680;
        build/src/chunks/chunk_087.c.o(.rodata.jtbl_0048B690)
        . = 0x48b6c0 - 0x482680;
        build/src/chunks/chunk_087.c.o(.rodata.jtbl_0048B6C0)
        . = 0x48b6f0 - 0x482680;
        build/asm/data/rodata/piece_0048B6F0.s.o(.rodata)
        . = 0x48b710 - 0x482680;
        build/src/chunks/chunk_088.c.o(.rodata.jtbl_0048B710)
        . = 0x48b7c0 - 0x482680;
        build/src/chunks/chunk_088.c.o(.rodata.jtbl_0048B7C0)
        . = 0x48b7e0 - 0x482680;
        build/src/chunks/chunk_088.c.o(.rodata.jtbl_0048B7E0)
        . = 0x48b800 - 0x482680;
        build/src/chunks/chunk_089.c.o(.rodata.jtbl_0048B800)
        . = 0x48b828 - 0x482680;
        build/asm/data/rodata/piece_0048B828.s.o(.rodata)
        . = 0x48b830 - 0x482680;
        build/src/chunks/chunk_090.c.o(.rodata.jtbl_0048B830)
        . = 0x48b8d0 - 0x482680;
        build/src/chunks/chunk_090.c.o(.rodata.jtbl_0048B8D0)
        . = 0x48b8f0 - 0x482680;
        build/src/chunks/chunk_091.c.o(.rodata.jtbl_0048B8F0)
        . = 0x48b910 - 0x482680;
        build/asm/data/rodata/piece_0048B910.s.o(.rodata)
        . = 0x48b940 - 0x482680;
        build/src/chunks/chunk_091.c.o(.rodata.jtbl_0048B940)
        . = 0x48ba30 - 0x482680;
        build/src/chunks/chunk_091.c.o(.rodata.jtbl_0048BA30)
        . = 0x48bab0 - 0x482680;
        build/src/chunks/chunk_091.c.o(.rodata.jtbl_0048BAB0)
        . = 0x48bae0 - 0x482680;
        build/src/chunks/chunk_091.c.o(.rodata.jtbl_0048BAE0)
        . = 0x48bb00 - 0x482680;
        build/src/chunks/chunk_091.c.o(.rodata.jtbl_0048BB00)
        . = 0x48bb30 - 0x482680;
        build/src/chunks/chunk_092.c.o(.rodata.jtbl_0048BB30)
        . = 0x48c340 - 0x482680;
        build/src/chunks/chunk_092.c.o(.rodata.jtbl_0048C340)
        . = 0x48cb50 - 0x482680;
        build/src/chunks/chunk_092.c.o(.rodata.jtbl_0048CB50)
        . = 0x48cb80 - 0x482680;
        build/src/chunks/chunk_092.c.o(.rodata.jtbl_0048CB80)
        . = 0x48cbb0 - 0x482680;
        build/asm/data/rodata/piece_0048CBB0.s.o(.rodata)
        . = 0x48cbd0 - 0x482680;
        build/src/chunks/chunk_093.c.o(.rodata.jtbl_0048CBD0)
        . = 0x48cbf0 - 0x482680;
        build/asm/data/rodata/piece_0048CBF0.s.o(.rodata)
        . = 0x48cc40 - 0x482680;
        build/src/chunks/chunk_096.c.o(.rodata.jtbl_0048CC40)
        . = 0x48cc98 - 0x482680;
        build/asm/data/rodata/piece_0048CC98.s.o(.rodata)
        . = 0x48ccc0 - 0x482680;
        build/src/chunks/chunk_099.c.o(.rodata.jtbl_0048CCC0)
        . = 0x48cd30 - 0x482680;
        build/src/chunks/chunk_099.c.o(.rodata.jtbl_0048CD30)
        . = 0x48cda0 - 0x482680;
        build/src/chunks/chunk_102.c.o(.rodata.jtbl_0048CDA0)
        . = 0x48cdf0 - 0x482680;
        build/src/chunks/chunk_102.c.o(.rodata.jtbl_0048CDF0)
        . = 0x48ce30 - 0x482680;
        build/src/chunks/chunk_102.c.o(.rodata.jtbl_0048CE30)
        . = 0x48cf00 - 0x482680;
        build/src/chunks/chunk_102.c.o(.rodata.jtbl_0048CF00)
        . = 0x48cfd0 - 0x482680;
        build/src/chunks/chunk_103.c.o(.rodata.jtbl_0048CFD0)
        . = 0x48d090 - 0x482680;
        build/src/chunks/chunk_103.c.o(.rodata.jtbl_0048D090)
        . = 0x48d148 - 0x482680;
        build/asm/data/rodata/piece_0048D148.s.o(.rodata)
        . = 0x48d170 - 0x482680;
        build/src/chunks/chunk_103.c.o(.rodata.jtbl_0048D170)
        . = 0x48d1b0 - 0x482680;
        build/src/chunks/chunk_103.c.o(.rodata.jtbl_0048D1B0)
        . = 0x48d1d0 - 0x482680;
        build/src/chunks/chunk_103.c.o(.rodata.jtbl_0048D1D0)
        . = 0x48d200 - 0x482680;
        build/src/chunks/chunk_103.c.o(.rodata.jtbl_0048D200)
        . = 0x48d240 - 0x482680;
        build/src/chunks/chunk_103.c.o(.rodata.jtbl_0048D240)
        . = 0x48d280 - 0x482680;
        build/src/chunks/chunk_103.c.o(.rodata.jtbl_0048D280)
        . = 0x48d2c0 - 0x482680;
        build/src/chunks/chunk_103.c.o(.rodata.jtbl_0048D2C0)
        . = 0x48d300 - 0x482680;
        build/src/chunks/chunk_103.c.o(.rodata.jtbl_0048D300)
        . = 0x48d320 - 0x482680;
        build/src/chunks/chunk_103.c.o(.rodata.jtbl_0048D320)
        . = 0x48d340 - 0x482680;
        build/src/chunks/chunk_103.c.o(.rodata.jtbl_0048D340)
        . = 0x48d380 - 0x482680;
        build/src/chunks/chunk_104.c.o(.rodata.jtbl_0048D380)
        . = 0x48d3b0 - 0x482680;
        build/src/chunks/chunk_104.c.o(.rodata.jtbl_0048D3B0)
        . = 0x48d3f0 - 0x482680;
        build/src/chunks/chunk_104.c.o(.rodata.jtbl_0048D3F0)
        . = 0x48d430 - 0x482680;
        build/src/chunks/chunk_104.c.o(.rodata.jtbl_0048D430)
        . = 0x48d460 - 0x482680;
        build/src/chunks/chunk_104.c.o(.rodata.jtbl_0048D460)
        . = 0x48d4c8 - 0x482680;
        build/asm/data/rodata/piece_0048D4C8.s.o(.rodata)
        . = 0x48d4f0 - 0x482680;
        build/src/chunks/chunk_105.c.o(.rodata.jtbl_0048D4F0)
        . = 0x48d510 - 0x482680;
        build/src/chunks/chunk_105.c.o(.rodata.jtbl_0048D510)
        . = 0x48d548 - 0x482680;
        build/asm/data/rodata/piece_0048D548.s.o(.rodata)
        . = 0x48d5a0 - 0x482680;
        build/src/chunks/chunk_105.c.o(.rodata.jtbl_0048D5A0)
        . = 0x48d5d0 - 0x482680;
        build/src/chunks/chunk_106.c.o(.rodata.jtbl_0048D5D0)
        . = 0x48d660 - 0x482680;
        build/src/chunks/chunk_106.c.o(.rodata.jtbl_0048D660)
        . = 0x48d680 - 0x482680;
        build/src/chunks/chunk_106.c.o(.rodata.jtbl_0048D680)
        . = 0x48d6a0 - 0x482680;
        build/src/chunks/chunk_106.c.o(.rodata.jtbl_0048D6A0)
        . = 0x48d6c0 - 0x482680;
        build/asm/data/rodata/piece_0048D6C0.s.o(.rodata)
        . = 0x48d6e0 - 0x482680;
        build/src/chunks/chunk_106.c.o(.rodata.jtbl_0048D6E0)
        . = 0x48d700 - 0x482680;
        build/asm/data/rodata/piece_0048D700.s.o(.rodata)
        . = 0x48d720 - 0x482680;
        build/src/chunks/chunk_108.c.o(.rodata.jtbl_0048D720)
        . = 0x48d738 - 0x482680;
        build/asm/data/rodata/piece_0048D738.s.o(.rodata)
        . = 0x48d750 - 0x482680;
        build/src/chunks/chunk_109.c.o(.rodata.jtbl_0048D750)
        . = 0x48d770 - 0x482680;
        build/asm/data/rodata/piece_0048D770.s.o(.rodata)
        . = 0x48d780 - 0x482680;
        build/src/chunks/chunk_109.c.o(.rodata.jtbl_0048D780)
        . = 0x48d7f0 - 0x482680;
        build/src/chunks/chunk_109.c.o(.rodata.jtbl_0048D7F0)
        . = 0x48d828 - 0x482680;
        build/asm/data/rodata/piece_0048D828.s.o(.rodata)
        . = 0x48d840 - 0x482680;
        build/src/chunks/chunk_109.c.o(.rodata.jtbl_0048D840)
        . = 0x48d898 - 0x482680;
        build/asm/data/rodata/piece_0048D898.s.o(.rodata)
        . = 0x48d8f0 - 0x482680;
        build/src/chunks/chunk_110.c.o(.rodata.jtbl_0048D8F0)
        . = 0x48d908 - 0x482680;
        build/asm/data/rodata/piece_0048D908.s.o(.rodata)
        . = 0x48d920 - 0x482680;
        build/src/chunks/chunk_110.c.o(.rodata.jtbl_0048D920)
        . = 0x48d938 - 0x482680;
        build/asm/data/rodata/piece_0048D938.s.o(.rodata)
        . = 0x48d9d0 - 0x482680;
        build/src/chunks/chunk_110.c.o(.rodata.jtbl_0048D9D0)
        . = 0x48da00 - 0x482680;
        build/src/chunks/chunk_110.c.o(.rodata.jtbl_0048DA00)
        . = 0x48da30 - 0x482680;
        build/src/chunks/chunk_111.c.o(.rodata.jtbl_0048DA30)
        . = 0x48da50 - 0x482680;
        build/src/chunks/chunk_111.c.o(.rodata.jtbl_0048DA50)
        . = 0x48da70 - 0x482680;
        build/src/chunks/chunk_111.c.o(.rodata.jtbl_0048DA70)
        . = 0x48da90 - 0x482680;
        build/asm/data/rodata/piece_0048DA90.s.o(.rodata)
        . = 0x48db20 - 0x482680;
        build/src/chunks/chunk_111.c.o(.rodata.jtbl_0048DB20)
        . = 0x48db40 - 0x482680;
        build/src/chunks/chunk_111.c.o(.rodata.jtbl_0048DB40)
        . = 0x48dbf8 - 0x482680;
        build/asm/data/rodata/piece_0048DBF8.s.o(.rodata)
        . = 0x48dc70 - 0x482680;
        build/src/chunks/chunk_111.c.o(.rodata.jtbl_0048DC70)
        . = 0x48dc90 - 0x482680;
        build/src/chunks/chunk_111.c.o(.rodata.jtbl_0048DC90)
        . = 0x48dce0 - 0x482680;
        build/src/chunks/chunk_112.c.o(.rodata.jtbl_0048DCE0)
        . = 0x48dd00 - 0x482680;
        build/src/chunks/chunk_112.c.o(.rodata.jtbl_0048DD00)
        . = 0x48dd30 - 0x482680;
        build/src/chunks/chunk_112.c.o(.rodata.jtbl_0048DD30)
        . = 0x48dd50 - 0x482680;
        build/src/chunks/chunk_112.c.o(.rodata.jtbl_0048DD50)
        . = 0x48ddf0 - 0x482680;
        build/src/chunks/chunk_112.c.o(.rodata.jtbl_0048DDF0)
        . = 0x48deb0 - 0x482680;
        build/asm/data/rodata/piece_0048DEB0.s.o(.rodata)
        . = 0x48ded0 - 0x482680;
        build/src/chunks/chunk_112.c.o(.rodata.jtbl_0048DED0)
        . = 0x48df00 - 0x482680;
        build/src/chunks/chunk_113.c.o(.rodata.jtbl_0048DF00)
        . = 0x48df88 - 0x482680;
        build/asm/data/rodata/piece_0048DF88.s.o(.rodata)
        . = 0x48dfe0 - 0x482680;
        build/src/chunks/chunk_114.c.o(.rodata.jtbl_0048DFE0)
        . = 0x48e050 - 0x482680;
        build/src/chunks/chunk_114.c.o(.rodata.jtbl_0048E050)
        . = 0x48e070 - 0x482680;
        build/src/chunks/chunk_114.c.o(.rodata.jtbl_0048E070)
        . = 0x48e090 - 0x482680;
        build/src/chunks/chunk_114.c.o(.rodata.jtbl_0048E090)
        . = 0x48e0b0 - 0x482680;
        build/src/chunks/chunk_115.c.o(.rodata.jtbl_0048E0B0)
        . = 0x48e0c8 - 0x482680;
        build/asm/data/rodata/piece_0048E0C8.s.o(.rodata)
        . = 0x48e0d0 - 0x482680;
        build/src/chunks/chunk_115.c.o(.rodata.jtbl_0048E0D0)
        . = 0x48e140 - 0x482680;
        build/src/chunks/chunk_115.c.o(.rodata.jtbl_0048E140)
        . = 0x48e1b0 - 0x482680;
        build/src/chunks/chunk_115.c.o(.rodata.jtbl_0048E1B0)
        . = 0x48e1f0 - 0x482680;
        build/src/chunks/chunk_115.c.o(.rodata.jtbl_0048E1F0)
        . = 0x48e230 - 0x482680;
        build/src/chunks/chunk_115.c.o(.rodata.jtbl_0048E230)
        . = 0x48e270 - 0x482680;
        build/src/chunks/chunk_115.c.o(.rodata.jtbl_0048E270)
        . = 0x48e2c0 - 0x482680;
        build/src/chunks/chunk_115.c.o(.rodata.jtbl_0048E2C0)
        . = 0x48e300 - 0x482680;
        build/src/chunks/chunk_115.c.o(.rodata.jtbl_0048E300)
        . = 0x48e360 - 0x482680;
        build/src/chunks/chunk_115.c.o(.rodata.jtbl_0048E360)
        . = 0x48e3b0 - 0x482680;
        build/src/chunks/chunk_115.c.o(.rodata.jtbl_0048E3B0)
        . = 0x48e418 - 0x482680;
        build/asm/data/rodata/piece_0048E418.s.o(.rodata)
        . = 0x48e420 - 0x482680;
        build/src/chunks/chunk_115.c.o(.rodata.jtbl_0048E420)
        . = 0x48e440 - 0x482680;
        build/src/chunks/chunk_115.c.o(.rodata.jtbl_0048E440)
        . = 0x48e460 - 0x482680;
        build/asm/data/rodata/piece_0048E460.s.o(.rodata)
        . = 0x48e470 - 0x482680;
        build/src/chunks/chunk_116.c.o(.rodata.jtbl_0048E470)
        . = 0x48e490 - 0x482680;
        build/src/chunks/chunk_116.c.o(.rodata.jtbl_0048E490)
        . = 0x48e4b0 - 0x482680;
        build/asm/data/rodata/piece_0048E4B0.s.o(.rodata)
        . = 0x48e520 - 0x482680;
        build/src/chunks/chunk_116.c.o(.rodata.jtbl_0048E520)
        . = 0x48e548 - 0x482680;
        build/asm/data/rodata/piece_0048E548.s.o(.rodata)
        . = 0x48e550 - 0x482680;
        build/src/chunks/chunk_116.c.o(.rodata.jtbl_0048E550)
        . = 0x48e580 - 0x482680;
        build/asm/data/rodata/piece_0048E580.s.o(.rodata)
        . = 0x48e5f0 - 0x482680;
        build/src/chunks/chunk_116.c.o(.rodata.jtbl_0048E5F0)
        . = 0x48e608 - 0x482680;
        build/asm/data/rodata/piece_0048E608.s.o(.rodata)
        . = 0x48e650 - 0x482680;
        build/src/chunks/chunk_118.c.o(.rodata.jtbl_0048E650)
        . = 0x48e670 - 0x482680;
        build/src/chunks/chunk_118.c.o(.rodata.jtbl_0048E670)
        . = 0x48e6c0 - 0x482680;
        build/src/chunks/chunk_118.c.o(.rodata.jtbl_0048E6C0)
        . = 0x48e728 - 0x482680;
        build/asm/data/rodata/piece_0048E728.s.o(.rodata)
        . = 0x48e7a0 - 0x482680;
        build/src/chunks/chunk_119.c.o(.rodata.jtbl_0048E7A0)
        . = 0x48e7c0 - 0x482680;
        build/asm/data/rodata/piece_0048E7C0.s.o(.rodata)
        . = 0x48e900 - 0x482680;
        build/src/chunks/chunk_120.c.o(.rodata.jtbl_0048E900)
        . = 0x48e980 - 0x482680;
        build/asm/data/rodata/piece_0048E980.s.o(.rodata)
        . = 0x48ea10 - 0x482680;
        build/src/chunks/chunk_121.c.o(.rodata.jtbl_0048EA10)
        . = 0x48ea40 - 0x482680;
        build/src/chunks/chunk_121.c.o(.rodata.jtbl_0048EA40)
        . = 0x48eaa8 - 0x482680;
        build/asm/data/rodata/piece_0048EAA8.s.o(.rodata)
        . = 0x48eae0 - 0x482680;
        build/src/chunks/chunk_121.c.o(.rodata.jtbl_0048EAE0)
        . = 0x48eb00 - 0x482680;
        build/asm/data/rodata/piece_0048EB00.s.o(.rodata)
        . = 0x48eb20 - 0x482680;
        build/src/chunks/chunk_121.c.o(.rodata.jtbl_0048EB20)
        . = 0x48eb70 - 0x482680;
        build/src/chunks/chunk_121.c.o(.rodata.jtbl_0048EB70)
        . = 0x48ebb0 - 0x482680;
        build/asm/data/rodata/piece_0048EBB0.s.o(.rodata)
        . = 0x48ebe0 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048EBE0)
        . = 0x48ec20 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048EC20)
        . = 0x48ec38 - 0x482680;
        build/asm/data/rodata/piece_0048EC38.s.o(.rodata)
        . = 0x48ec60 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048EC60)
        . = 0x48ec80 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048EC80)
        . = 0x48eca0 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048ECA0)
        . = 0x48ecc0 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048ECC0)
        . = 0x48ed00 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048ED00)
        . = 0x48ed20 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048ED20)
        . = 0x48ed40 - 0x482680;
        build/asm/data/rodata/piece_0048ED40.s.o(.rodata)
        . = 0x48ed60 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048ED60)
        . = 0x48ef40 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048EF40)
        . = 0x48ef60 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048EF60)
        . = 0x48ef80 - 0x482680;
        build/asm/data/rodata/piece_0048EF80.s.o(.rodata)
        . = 0x48efd0 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048EFD0)
        . = 0x48eff0 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048EFF0)
        . = 0x48f040 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048F040)
        . = 0x48f060 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048F060)
        . = 0x48f090 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048F090)
        . = 0x48f0c0 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048F0C0)
        . = 0x48f0e0 - 0x482680;
        build/src/chunks/chunk_122.c.o(.rodata.jtbl_0048F0E0)
        . = 0x48f100 - 0x482680;
        build/asm/data/rodata/piece_0048F100.s.o(.rodata)
        . = 0x48f160 - 0x482680;
        build/src/chunks/chunk_123.c.o(.rodata.jtbl_0048F160)
        . = 0x48f1a0 - 0x482680;
        build/src/chunks/chunk_123.c.o(.rodata.jtbl_0048F1A0)
        . = 0x48f210 - 0x482680;
        build/src/chunks/chunk_123.c.o(.rodata.jtbl_0048F210)
        . = 0x48f2b0 - 0x482680;
        build/src/chunks/chunk_123.c.o(.rodata.jtbl_0048F2B0)
        . = 0x48f2e0 - 0x482680;
        build/src/chunks/chunk_123.c.o(.rodata.jtbl_0048F2E0)
        . = 0x48f330 - 0x482680;
        build/src/chunks/chunk_123.c.o(.rodata.jtbl_0048F330)
        . = 0x48f360 - 0x482680;
        build/src/chunks/chunk_123.c.o(.rodata.jtbl_0048F360)
        . = 0x48f390 - 0x482680;
        build/src/chunks/chunk_124.c.o(.rodata.jtbl_0048F390)
        . = 0x48f430 - 0x482680;
        build/src/chunks/chunk_124.c.o(.rodata.jtbl_0048F430)
        . = 0x48f480 - 0x482680;
        build/src/chunks/chunk_124.c.o(.rodata.jtbl_0048F480)
        . = 0x48f4f0 - 0x482680;
        build/src/chunks/chunk_124.c.o(.rodata.jtbl_0048F4F0)
        . = 0x48f540 - 0x482680;
        build/asm/data/rodata/piece_0048F540.s.o(.rodata)
        . = 0x48f550 - 0x482680;
        build/src/chunks/chunk_124.c.o(.rodata.jtbl_0048F550)
        . = 0x48f5d0 - 0x482680;
        build/src/chunks/chunk_124.c.o(.rodata.jtbl_0048F5D0)
        . = 0x48f5f0 - 0x482680;
        build/src/chunks/chunk_124.c.o(.rodata.jtbl_0048F5F0)
        . = 0x48f620 - 0x482680;
        build/src/chunks/chunk_125.c.o(.rodata.jtbl_0048F620)
        . = 0x48f650 - 0x482680;
        build/src/chunks/chunk_125.c.o(.rodata.jtbl_0048F650)
        . = 0x48f670 - 0x482680;
        build/asm/data/rodata/piece_0048F670.s.o(.rodata)
        . = 0x48f710 - 0x482680;
        build/src/chunks/chunk_125.c.o(.rodata.jtbl_0048F710)
        . = 0x48f740 - 0x482680;
        build/asm/data/rodata/piece_0048F740.s.o(.rodata)
        . = 0x48f760 - 0x482680;
        build/src/chunks/chunk_125.c.o(.rodata.jtbl_0048F760)
        . = 0x48f7a0 - 0x482680;
        build/src/chunks/chunk_125.c.o(.rodata.jtbl_0048F7A0)
        . = 0x48f7d0 - 0x482680;
        build/asm/data/rodata/piece_0048F7D0.s.o(.rodata)
        . = 0x48f7f0 - 0x482680;
        build/src/chunks/chunk_125.c.o(.rodata.jtbl_0048F7F0)
        . = 0x48f818 - 0x482680;
        build/asm/data/rodata/piece_0048F818.s.o(.rodata)
        . = 0x48f830 - 0x482680;
        build/src/chunks/chunk_125.c.o(.rodata.jtbl_0048F830)
        . = 0x48f858 - 0x482680;
        build/asm/data/rodata/piece_0048F858.s.o(.rodata)
        . = 0x48f8a0 - 0x482680;
        build/src/chunks/chunk_125.c.o(.rodata.jtbl_0048F8A0)
        . = 0x48f8e0 - 0x482680;
        build/src/chunks/chunk_125.c.o(.rodata.jtbl_0048F8E0)
        . = 0x48f928 - 0x482680;
        build/asm/data/rodata/piece_0048F928.s.o(.rodata)
        . = 0x48f940 - 0x482680;
        build/src/chunks/chunk_125.c.o(.rodata.jtbl_0048F940)
        . = 0x48f9c8 - 0x482680;
        build/asm/data/rodata/piece_0048F9C8.s.o(.rodata)
        . = 0x48fe40 - 0x482680;
        build/src/game/particle/eiProg/pppField.c.o(.rodata.cjt0)
        . = 0x48fe58 - 0x482680;
        build/asm/data/rodata/piece_0048FE58.s.o(.rodata)
        . = 0x490660 - 0x482680;
        build/src/game/particle/eiProg/pppYanagi.c.o(.rodata.cjt0)
        . = 0x4906a0 - 0x482680;
        build/src/game/particle/eiProg/pppYanagi.c.o(.rodata.cjt1)
        . = 0x4906b8 - 0x482680;
        build/asm/data/rodata/piece_004906B8.s.o(.rodata)
        . = 0x490780 - 0x482680;
        build/src/chunks/chunk_147.c.o(.rodata.jtbl_00490780)
        . = 0x4907b0 - 0x482680;
        build/src/chunks/chunk_147.c.o(.rodata.jtbl_004907B0)
        . = 0x4907d0 - 0x482680;
        build/src/chunks/chunk_147.c.o(.rodata.jtbl_004907D0)
        . = 0x4907f0 - 0x482680;
        build/src/chunks/chunk_147.c.o(.rodata.jtbl_004907F0)
        . = 0x490810 - 0x482680;
        build/src/chunks/chunk_147.c.o(.rodata.jtbl_00490810)
        . = 0x490840 - 0x482680;
        build/src/chunks/chunk_147.c.o(.rodata.jtbl_00490840)
        . = 0x490870 - 0x482680;
        build/src/chunks/chunk_147.c.o(.rodata.jtbl_00490870)
        . = 0x490890 - 0x482680;
        build/src/chunks/chunk_147.c.o(.rodata.jtbl_00490890)
        . = 0x4908b0 - 0x482680;
        build/src/chunks/chunk_147.c.o(.rodata.jtbl_004908B0)
        . = 0x4908d0 - 0x482680;
        build/src/chunks/chunk_147.c.o(.rodata.jtbl_004908D0)
        . = 0x490900 - 0x482680;
        build/src/chunks/chunk_147.c.o(.rodata.jtbl_00490900)
        . = 0x490928 - 0x482680;
        build/asm/data/rodata/piece_00490928.s.o(.rodata)
        . = 0x490e20 - 0x482680;
        build/src/game/op/opus.c.o(.rodata.jtbl_00490E20)
        . = 0x490e40 - 0x482680;
        build/src/game/op/opus.c.o(.rodata.jtbl_00490E40)
        . = 0x490e58 - 0x482680;
        build/asm/data/rodata/piece_00490E58.s.o(.rodata)
        . = 0x491500 - 0x482680;
        build/src/chunks/chunk_149.c.o(.rodata.jtbl_00491500)
        . = 0x491520 - 0x482680;
        build/src/chunks/chunk_149.c.o(.rodata.jtbl_00491520)
        . = 0x491560 - 0x482680;
        build/src/chunks/chunk_149.c.o(.rodata.jtbl_00491560)
        . = 0x491580 - 0x482680;
        build/src/chunks/chunk_149.c.o(.rodata.jtbl_00491580)
        . = 0x4915a0 - 0x482680;
        build/asm/data/rodata/piece_004915A0.s.o(.rodata)
        . = 0x4922a0 - 0x482680;
        build/src/game/op/opu/opu_control.c.o(.rodata.jtbl_004922A0)
        . = 0x4922e0 - 0x482680;
        build/src/game/op/opu/opu_control.c.o(.rodata.jtbl_004922E0)
        . = 0x4922f8 - 0x482680;
        build/asm/data/rodata/piece_004922F8.s.o(.rodata)
        . = 0x4923b0 - 0x482680;
        build/src/game/op/opu/opu_control.c.o(.rodata.jtbl_004923B0)
        . = 0x4923f0 - 0x482680;
        build/src/game/op/opu/opu_control.c.o(.rodata.jtbl_004923F0)
        . = 0x492430 - 0x482680;
        build/src/game/op/opu/opu_control.c.o(.rodata.jtbl_00492430)
        . = 0x492468 - 0x482680;
        build/asm/data/rodata/piece_00492468.s.o(.rodata)
        . = 0x4924c0 - 0x482680;
        build/src/game/op/opu/opu_control.c.o(.rodata.jtbl_004924C0)
        . = 0x4924e0 - 0x482680;
        build/src/game/op/opu/opu_control.c.o(.rodata.jtbl_004924E0)
        . = 0x492500 - 0x482680;
        build/src/game/op/opu/opu_control.c.o(.rodata.jtbl_00492500)
        . = 0x492530 - 0x482680;
        build/src/game/op/opu/opu_control.c.o(.rodata.jtbl_00492530)
        . = 0x492550 - 0x482680;
        build/src/chunks/chunk_151.c.o(.rodata.jtbl_00492550)
        . = 0x492570 - 0x482680;
        build/src/chunks/chunk_151.c.o(.rodata.jtbl_00492570)
        . = 0x492590 - 0x482680;
        build/src/chunks/chunk_151.c.o(.rodata.jtbl_00492590)
        . = 0x4925b0 - 0x482680;
        build/src/chunks/chunk_151.c.o(.rodata.jtbl_004925B0)
        . = 0x4925c8 - 0x482680;
        build/asm/data/rodata/piece_004925C8.s.o(.rodata)
        . = 0x492640 - 0x482680;
        build/src/game/op/opu/opu_unit.c.o(.rodata.jtbl_00492640)
        . = 0x492660 - 0x482680;
        build/src/game/op/opu/opu_unit.c.o(.rodata.jtbl_00492660)
        . = 0x492690 - 0x482680;
        build/src/game/op/opu/opu_unit.c.o(.rodata.jtbl_00492690)
        . = 0x4926c0 - 0x482680;
        build/src/game/op/opu/opu_unit.c.o(.rodata.jtbl_004926C0)
        . = 0x4926e0 - 0x482680;
        build/src/game/op/opu/opu_unit.c.o(.rodata.jtbl_004926E0)
        . = 0x492700 - 0x482680;
        build/src/game/op/opu/opu_unit.c.o(.rodata.jtbl_00492700)
        . = 0x492720 - 0x482680;
        build/src/game/op/opu/opu_unit.c.o(.rodata.jtbl_00492720)
        . = 0x492740 - 0x482680;
        build/asm/data/rodata/piece_00492740.s.o(.rodata)
        . = 0x492790 - 0x482680;
        build/src/game/op/opu_color.c.o(.rodata.jtbl_00492790)
        . = 0x4927b0 - 0x482680;
        build/src/game/op/opu/opu_model.c.o(.rodata.jtbl_004927B0)
        . = 0x4927f0 - 0x482680;
        build/src/game/op/opu/opu_model.c.o(.rodata.jtbl_004927F0)
        . = 0x492820 - 0x482680;
        build/src/game/op/opu/opu_model.c.o(.rodata.jtbl_00492820)
        . = 0x492850 - 0x482680;
        build/src/game/op/opu/opu_model.c.o(.rodata.jtbl_00492850)
        . = 0x492870 - 0x482680;
        build/src/game/op/opu/opu_model.c.o(.rodata.jtbl_00492870)
        . = 0x4928a0 - 0x482680;
        build/asm/data/rodata/piece_004928A0.s.o(.rodata)
        . = 0x4928d0 - 0x482680;
        build/src/game/op/opu/opu_model.c.o(.rodata.jtbl_004928D0)
        . = 0x492900 - 0x482680;
        build/asm/data/rodata/piece_00492900.s.o(.rodata)
        . = 0x492a40 - 0x482680;
        build/src/chunks/chunk_154.c.o(.rodata.jtbl_00492A40)
        . = 0x492a70 - 0x482680;
        build/src/chunks/chunk_154.c.o(.rodata.jtbl_00492A70)
        . = 0x492ab0 - 0x482680;
        build/src/chunks/chunk_154.c.o(.rodata.jtbl_00492AB0)
        . = 0x492b20 - 0x482680;
        build/asm/data/rodata/piece_00492B20.s.o(.rodata)
        . = 0x492b50 - 0x482680;
        build/src/chunks/chunk_154.c.o(.rodata.jtbl_00492B50)
        . = 0x492b70 - 0x482680;
        build/src/chunks/chunk_154.c.o(.rodata.jtbl_00492B70)
        . = 0x492bc0 - 0x482680;
        build/src/chunks/chunk_154.c.o(.rodata.jtbl_00492BC0)
        . = 0x492be0 - 0x482680;
        build/asm/data/rodata/piece_00492BE0.s.o(.rodata)
        . = 0x492d60 - 0x482680;
        build/src/chunks/chunk_154.c.o(.rodata.jtbl_00492D60)
        . = 0x492d90 - 0x482680;
        build/src/chunks/chunk_154.c.o(.rodata.jtbl_00492D90)
        . = 0x492dd0 - 0x482680;
        build/src/game/op/opp_anim.c.o(.rodata.jtbl_00492DD0)
        . = 0x492df0 - 0x482680;
        build/src/chunks/chunk_156.c.o(.rodata.jtbl_00492DF0)
        . = 0x492e08 - 0x482680;
        build/asm/data/rodata/piece_00492E08.s.o(.rodata)
        . = 0x4930c0 - 0x482680;
        build/src/game/op/op_math.c.o(.rodata.cjt0)
        . = 0x4930d8 - 0x482680;
        build/asm/data/rodata/piece_004930D8.s.o(.rodata)
        . = 0x493140 - 0x482680;
        build/src/chunks/chunk_159.c.o(.rodata.jtbl_00493140)
        . = 0x493160 - 0x482680;
        build/src/chunks/chunk_159.c.o(.rodata.jtbl_00493160)
        . = 0x4931f0 - 0x482680;
        build/src/chunks/chunk_159.c.o(.rodata.jtbl_004931F0)
        . = 0x493210 - 0x482680;
        build/asm/data/rodata/piece_00493210.s.o(.rodata)
        . = 0x493260 - 0x482680;
        build/src/chunks/chunk_159.c.o(.rodata.jtbl_00493260)
        . = 0x493280 - 0x482680;
        build/asm/data/rodata/piece_00493280.s.o(.rodata)
        . = 0x4932b0 - 0x482680;
        build/src/chunks/chunk_159.c.o(.rodata.jtbl_004932B0)
        . = 0x4932d0 - 0x482680;
        build/asm/data/rodata/piece_004932D0.s.o(.rodata)
        . = 0x493300 - 0x482680;
        build/src/chunks/chunk_159.c.o(.rodata.jtbl_00493300)
        . = 0x493320 - 0x482680;
        build/asm/data/rodata/piece_00493320.s.o(.rodata)
        . = 0x493350 - 0x482680;
        build/src/chunks/chunk_159.c.o(.rodata.jtbl_00493350)
        . = 0x493370 - 0x482680;
        build/asm/data/rodata/piece_00493370.s.o(.rodata)
        . = 0x4936b0 - 0x482680;
        build/src/chunks/chunk_162.c.o(.rodata.jtbl_004936B0)
        . = 0x4936c8 - 0x482680;
        build/asm/data/rodata/piece_004936C8.s.o(.rodata)
        . = 0x4939d0 - 0x482680;
        build/src/chunks/chunk_163.c.o(.rodata.jtbl_004939D0)
        . = 0x4939f0 - 0x482680;
        build/src/chunks/chunk_163.c.o(.rodata.jtbl_004939F0)
        . = 0x493a10 - 0x482680;
        build/src/chunks/chunk_163.c.o(.rodata.jtbl_00493A10)
        . = 0x493a30 - 0x482680;
        build/src/chunks/chunk_163.c.o(.rodata.jtbl_00493A30)
        . = 0x493a60 - 0x482680;
        build/src/chunks/chunk_163.c.o(.rodata.jtbl_00493A60)
        . = 0x493a80 - 0x482680;
        build/src/chunks/chunk_163.c.o(.rodata.jtbl_00493A80)
        . = 0x493ab0 - 0x482680;
        build/src/chunks/chunk_163.c.o(.rodata.jtbl_00493AB0)
        . = 0x493ae0 - 0x482680;
        build/src/chunks/chunk_163.c.o(.rodata.jtbl_00493AE0)
        . = 0x493b10 - 0x482680;
        build/src/chunks/chunk_163.c.o(.rodata.jtbl_00493B10)
        . = 0x493b40 - 0x482680;
        build/src/chunks/chunk_163.c.o(.rodata.jtbl_00493B40)
        . = 0x493b70 - 0x482680;
        build/src/chunks/chunk_163.c.o(.rodata.jtbl_00493B70)
        . = 0x493ba0 - 0x482680;
        build/src/chunks/chunk_163.c.o(.rodata.jtbl_00493BA0)
        . = 0x493bd0 - 0x482680;
        build/src/chunks/chunk_163.c.o(.rodata.jtbl_00493BD0)
        . = 0x493bf8 - 0x482680;
        build/asm/data/rodata/piece_00493BF8.s.o(.rodata)
        . = 0x493f50 - 0x482680;
        build/src/chunks/chunk_164.c.o(.rodata.jtbl_00493F50)
        . = 0x493f90 - 0x482680;
        build/asm/data/rodata/piece_00493F90.s.o(.rodata)
        . = 0x494190 - 0x482680;
        build/src/chunks/chunk_164.c.o(.rodata.jtbl_00494190)
        . = 0x4941c0 - 0x482680;
        build/src/chunks/chunk_164.c.o(.rodata.jtbl_004941C0)
        . = 0x494200 - 0x482680;
        build/src/chunks/chunk_164.c.o(.rodata.jtbl_00494200)
        . = 0x494240 - 0x482680;
        build/asm/data/rodata/piece_00494240.s.o(.rodata)
        . = 0x4943b0 - 0x482680;
        build/src/chunks/chunk_165.c.o(.rodata.jtbl_004943B0)
        . = 0x4943d0 - 0x482680;
        build/asm/data/rodata/piece_004943D0.s.o(.rodata)
        . = 0x494450 - 0x482680;
        build/src/chunks/chunk_165.c.o(.rodata.jtbl_00494450)
        . = 0x494478 - 0x482680;
        build/asm/data/rodata/piece_00494478.s.o(.rodata)
        . = 0x494ad0 - 0x482680;
        build/src/game/tk/tk_pad.c.o(.rodata.cjt0)
        . = 0x494af0 - 0x482680;
        build/asm/data/rodata/piece_00494AF0.s.o(.rodata)
        . = 0x494b20 - 0x482680;
        build/src/chunks/chunk_168.c.o(.rodata.jtbl_00494B20)
        . = 0x494bb0 - 0x482680;
        build/src/chunks/chunk_168.c.o(.rodata.jtbl_00494BB0)
        . = 0x494c20 - 0x482680;
        build/src/chunks/chunk_169.c.o(.rodata.jtbl_00494C20)
        . = 0x494c40 - 0x482680;
        build/src/chunks/chunk_169.c.o(.rodata.jtbl_00494C40)
        . = 0x494cd0 - 0x482680;
        build/src/chunks/chunk_169.c.o(.rodata.jtbl_00494CD0)
        . = 0x494d60 - 0x482680;
        build/asm/data/rodata/piece_00494D60.s.o(.rodata)
        . = 0x4952e0 - 0x482680;
        build/src/sdk/libgraph/libgraph.c.o(.rodata.cjt0)
        . = 0x4953d0 - 0x482680;
        build/asm/data/rodata/piece_004953D0.s.o(.rodata)
        . = 0x4954f0 - 0x482680;
        build/src/sdk/libgraph/libgraph.c.o(.rodata.jtbl_004954F0)
        . = 0x4955e0 - 0x482680;
        build/asm/data/rodata/piece_004955E0.s.o(.rodata)
        . = 0x495600 - 0x482680;
        build/src/game/platform/devvu0_pause.c.o(.rodata.cjt0)
        . = 0x495620 - 0x482680;
        build/src/chunks/chunk_173.c.o(.rodata.jtbl_00495620)
        . = 0x495638 - 0x482680;
        build/build/cut/piece_00495638_00495638.s.o(.rodata)
        . = 0x495b40 - 0x482680;
        build/src/sdk/newlib/libm/math/e_acos.c.o(.rodata)
        . = 0x495cd0 - 0x482680;
        build/src/sdk/newlib/libm/math/e_atan2.c.o(.rodata)
        . = 0x495d80 - 0x482680;
        build/src/sdk/newlib/libm/math/e_fmod.c.o(.rodata)
        . = 0x495d98 - 0x482680;
        build/src/sdk/newlib/libm/math/e_pow.c.o(.rodata)
        . = 0x495f68 - 0x482680;
        build/src/sdk/newlib/libm/math/e_rem_pio2.c.o(.rodata)
        . = 0x4961b8 - 0x482680;
        build/build/cut/piece_00495638_004961B8.s.o(.rodata)
        . = 0x496200 - 0x482680;
        build/src/sdk/newlib/libm/math/ef_atan2.c.o(.rodata)
        . = 0x496220 - 0x482680;
        build/src/sdk/newlib/libm/math/ef_fmod.c.o(.rodata)
        . = 0x496230 - 0x482680;
        build/src/sdk/newlib/libm/math/ef_rem_pio2.c.o(.rodata)
        . = 0x4965f0 - 0x482680;
        build/build/cut/piece_00495638_004965F0.s.o(.rodata)
        . = 0x4965f8 - 0x482680;
        build/src/sdk/newlib/libm/math/k_cos.c.o(.rodata)
        . = 0x496660 - 0x482680;
        build/src/sdk/newlib/libm/math/k_rem_pio2.c.o(.rodata)
        . = 0x4966d0 - 0x482680;
        build/src/sdk/newlib/libm/math/k_sin.c.o(.rodata)
        . = 0x496740 - 0x482680;
        build/build/cut/piece_00495638_00496740.s.o(.rodata)
        . = 0x496760 - 0x482680;
        build/src/sdk/newlib/libm/math/kf_rem_pio2.c.o(.rodata)
        . = 0x4967ac - 0x482680;
        build/build/cut/piece_00495638_004967AC.s.o(.rodata)
        . = 0x4967c8 - 0x482680;
        build/src/sdk/newlib/libm/math/kf_tan.c.o(.rodata)
        . = 0x496810 - 0x482680;
        build/src/sdk/newlib/libm/math/s_atan.c.o(.rodata)
        . = 0x4968c0 - 0x482680;
        build/src/sdk/newlib/libm/math/s_floor.c.o(.rodata)
        . = 0x4968d0 - 0x482680;
        build/build/cut/piece_00495638_004968D0.s.o(.rodata)
        . = 0x4968e0 - 0x482680;
        build/src/sdk/newlib/libm/common/s_rint.c.o(.rodata)
        . = 0x4968f0 - 0x482680;
        build/src/sdk/newlib/libm/common/s_scalbn.c.o(.rodata)
        . = 0x496920 - 0x482680;
        build/src/sdk/newlib/libm/math/sf_atan.c.o(.rodata)
        . = 0x496974 - 0x482680;
        build/build/cut/piece_00495638_00496974.s.o(.rodata)
        . = 0x496990 - 0x482680;
        build/src/sdk/newlib/libm/math/w_acos.c.o(.rodata)
        . = 0x496998 - 0x482680;
        build/src/sdk/newlib/libm/math/w_atan2.c.o(.rodata)
        . = 0x4969a0 - 0x482680;
        build/src/sdk/newlib/libm/math/w_fmod.c.o(.rodata)
        . = 0x4969b0 - 0x482680;
        build/src/sdk/newlib/libm/math/w_pow.c.o(.rodata)
        . = 0x4969d0 - 0x482680;
        build/src/sdk/newlib/libm/math/w_sqrt.c.o(.rodata)
        . = 0x4969e0 - 0x482680;
        build/src/sdk/newlib/libm/math/wf_acos.c.o(.rodata)
        . = 0x4969e8 - 0x482680;
        build/src/sdk/newlib/libm/math/wf_atan2.c.o(.rodata)
        . = 0x4969f0 - 0x482680;
        build/src/sdk/newlib/libm/math/wf_fmod.c.o(.rodata)
        . = 0x496a00 - 0x482680;
        build/src/sdk/newlib/libm/math/wf_sqrt.c.o(.rodata)
        . = 0x496a10 - 0x482680;
        build/build/cut/piece_00495638_00496A10.s.o(.rodata)
        . = 0x496d80 - 0x482680;
        build/src/chunks/chunk_176.c.o(.rodata.jtbl_00496D80)
        . = 0x496d98 - 0x482680;
        build/asm/data/rodata/piece_00496D98.s.o(.rodata)
        . = 0x4974a0 - 0x482680;
        build/src/chunks/chunk_178.c.o(.rodata.jtbl_004974A0)
        . = 0x497560 - 0x482680;
        build/build/cut/piece_00497560_00497560.s.o(.rodata)
        . = 0x4979c0 - 0x482680;
        build/src/sdk/newlib/libc/stdio/puts.c.o(.rodata)
        . = 0x4979c8 - 0x482680;
        build/build/cut/piece_00497560_004979C8.s.o(.rodata)
        . = 0x4979d0 - 0x482680;
        build/src/chunks/chunk_186.c.o(.rodata.jtbl_004979D0)
        . = 0x497a88 - 0x482680;
        build/asm/data/rodata/piece_00497A88.s.o(.rodata)
        . = 0x497b20 - 0x482680;
        build/src/chunks/chunk_187.c.o(.rodata.jtbl_00497B20)
        . = 0x497c90 - 0x482680;
        build/asm/data/rodata/piece_00497C90.s.o(.rodata)
        . = 0x497d30 - 0x482680;
        build/src/chunks/chunk_187.c.o(.rodata.jtbl_00497D30)
        . = 0x497ea0 - 0x482680;
        build/asm/data/rodata/piece_00497EA0.s.o(.rodata)
        . = 0x497ed0 - 0x482680;
        build/src/chunks/chunk_187.c.o(.rodata.jtbl_00497ED0)
        . = 0x4980c0 - 0x482680;
        build/src/chunks/chunk_187.c.o(.rodata.jtbl_004980C0)
        . = 0x4980e0 - 0x482680;
        build/src/chunks/chunk_187.c.o(.rodata.jtbl_004980E0)
        . = 0x498220 - 0x482680;
        build/src/chunks/chunk_187.c.o(.rodata.jtbl_00498220)
        . = 0x498310 - 0x482680;
        build/asm/data/rodata/piece_00498310.s.o(.rodata)
        . = 0x498350 - 0x482680;
        build/src/chunks/chunk_188.c.o(.rodata.jtbl_00498350)
        . = 0x498368 - 0x482680;
        build/build/cut/piece_00498368_00498368.s.o(.rodata)
        . = 0x4983b0 - 0x482680;
        build/src/sdk/newlib/libc/stdlib/mprec.c.o(.rodata)
        . = 0x4984d8 - 0x482680;
        build/build/cut/piece_00498368_004984D8.s.o(.rodata)
        . = 0x4985a0 - 0x482680;
        build/src/chunks/chunk_193.c.o(.rodata.jtbl_004985A0)
        . = 0x4986d0 - 0x482680;
        build/src/chunks/chunk_194.c.o(.rodata.jtbl_004986D0)
        . = 0x498738 - 0x482680;
        build/asm/data/rodata/piece_00498738.s.o(.rodata)
    }
    . = 0x498780;
    .vutext : {
        build/assets/vutext.bin.o(.data)
    }
    . = 0x49ef00;
    .gcc_except_table : {
        build/assets/gcc_except_table.bin.o(.data)
    }
    . = 0x49f000;
    _gp = . + 0x7ff0;
    .lit4 : SUBALIGN(4) {         build/asm/data/lit4.data.s.o(.data) }
    . = 0x49f580;
    .sdata : SUBALIGN(1) {
        build/asm/data/sdata.data.s.o(.data)
    }
    . = 0x49f680;
    .bss (NOLOAD) : {
        build/asm/data/3A264C.bss.s.o(.bss)
        . = 0x5cbfa8 - 0x49f680;
    }
    /DISCARD/ : { *(.data.*) *(.MIPS.abiflags) *(.reginfo) *(.gnu.attributes) *(.comment) *(.pdr) *(.mdebug*) }
}
