"""addr.py            writes reference/addresses.md: JP and US offsets in main.rel of everything this mod touches
addr.py <name>     look one name up (part of a name is fine)"""
import sys,re;sys.path.insert(0,__file__.rsplit('addr.py',1)[0] or '.');from rel import syms
R=__file__.rsplit('addr.py',1)[0]+'../reference/'
T={v:{n:(s,a) for s,l in syms(R+'fzero-gx-decomp/config/%s/main_rel/symbols.txt'%v).items() for a,n in l} for v in('GFZJ01','GFZE01')}
W='''Scenes: lbl_1_bss_960 current scene|lbl_1_bss_962 current sub-scene|lbl_1_bss_968 write a scene here to go there|lbl_1_bss_96A write a sub-scene here to go there
Camera manager: lbl_1_bss_F68 pointer to manager, bit 31 of its first word = free camera|game_camera_entries pointer, 4 x 0x1FC|live_camera pointer|camera_get_flags|camera_update|camera_update_state|camera_get_state_object|camera_enable_flags|camera_disable_flags|CameraExec|CameraDisp|GameCameraExec|LiveCameraExec|fn_1_58C4 number of views|fn_1_5948 view setup
Free camera and editor: camera_c_set_view_pers (pos,at,roll,fov), starts it|camera_c_set_view|camera_c_update_free_cam|camera_c_update_orbit_cam|camera_c_update_playback|camera_c_editor_input|camera_c_editor_draw|lbl_1_bss_1014 editor open|camera_state flags, pos, at, fov, roll|lbl_1_bss_103C distance|lbl_1_bss_104C playback|lbl_1_bss_10D8 keys A and B, 0x24 each
Race: fn_1_36B10 scene update (empty X+Y test)|fn_1_37AA8 scene main (the hook)|fn_1_3EFA8 paused?|lbl_1_bss_3C2A race state|lbl_1_bss_3C30 race setup, course at +6|lbl_1_bss_3BE0 pointer to the course (COLI) in memory
Machines: fn_1_86254 (index) gives the CarBody|lbl_1_bss_6D838 pointer to all CarBody|EnemyTotalControlMain|enemy_ctrl_init|enemy_ctrl_update_ai|enemy_ctrl_apply_ai_output|enemy_ctrl_setup_racers
Pads: lbl_1_bss_9F8 4 pads: held, pressed, repeat|lbl_1_bss_A48 axes|lbl_1_bss_BF0 axes as floats|lbl_1_bss_D58 any pad
Stages: fn_1_7ACDC (course) loads one|fn_1_7B054 gives the loaded course|StageCalc|StageDisp|BackGroundCalc|BackGroundDisp|stcoli_load
Tasks: fn_1_3F8C (name, func, arg, priority) adds one|fn_1_435C choose group|fn_1_407C run group
Drawing: debug_draw_begin|debug_draw_line 2D, screen pixels|debug_draw_rect_fill|debug_draw_points|debug_draw_end|debug_print_puts|fn_1_496FC text position|fn_1_49514 text colour|fn_1_4A0D8 draw text|fn_1_4AE0C draw text with format|set_perspective|get_aspect_ratio
DIP switches: lbl_1_bss_F58 the 32 bits|lbl_1_data_2ECC names|lbl_1_data_3210 descriptions'''
f=lambda v,n:'%s %X'%T[v][n] if n in T[v] else '-'
if len(sys.argv)>1:
    for n in sorted(set(T['GFZJ01'])|set(T['GFZE01'])):
        if sys.argv[1].lower() in n.lower():print('%-34s JP %-16s US %s'%(n,f('GFZJ01',n),f('GFZE01',n)))
else:
    o=['# Addresses in main.rel','','Made by `tools/addr.py`. Offsets are inside the section. In the running Japanese game .text starts at 801BCA5C and .bss at 80371C60 (seen in Dolphin; `tools/live.py` finds them again each time).','']
    miss=[]
    for l in W.split('\n'):
        h,r=l.split(': ',1);o+=['## '+h,'','| name | what | JP | US |','|---|---|---|---|']
        for x in re.split(r'\|',r):
            n,_,d=x.partition(' ');o.append('| `%s` | %s | %s | %s |'%(n,d,f('GFZJ01',n),f('GFZE01',n)));n in T['GFZJ01'] or miss.append(n)
        o.append('')
    open(R+'addresses.md','w',encoding='utf8').write('\n'.join(o));print('missing in JP:',miss)
