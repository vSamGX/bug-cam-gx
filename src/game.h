/* What the mod uses from the game. Names are the decomp's; tools/build.py finds their addresses. */
typedef unsigned char u8; typedef signed char s8; typedef unsigned short u16; typedef short s16; typedef unsigned int u32; typedef int s32; typedef float f32;
typedef struct { f32 x, y, z; } Vec;
typedef struct { u8 r, g, b, a; } Color;
typedef struct { u16 buttons, analog; } PadWord;
typedef struct { PadWord held, prev, pressed, released, repeat; } Pad;
typedef struct { s8 stickX, stickY, substickX, substickY; u8 triggerL, triggerR, a, b; } Axes;
typedef struct { Axes held, prev; } PortAxes;
typedef struct { u32 flags; Vec pos, at; f32 fov; s16 roll; s16 pad; } CamState;
typedef struct { f32 curve0, curve1, dist0; Vec dir0, pos0; f32 dist1; Vec dir1, pos1; f32 start, end, width; u32 flags; } Gate;
typedef struct { u32 count; Gate *gate; void *node; } GateRow;
typedef struct { u8 a[8]; Vec middle; f32 radius; } Model;
typedef struct { u32 a; const char *name; Model *model; f32 far; } Level;
typedef struct { u32 a, n; Level *level; } Look;
typedef struct { u32 flags, mode; Look *look; Vec p; u8 a[0x3C - 0x18]; f32 *place; } Thing; /* one object of the scenery */
typedef struct { Vec p; u8 a[0x20 - 12]; u32 flags; } Trigger;
typedef struct { u32 a, b; u32 count; GateRow *rows; u8 c[0x48 - 0x10]; u32 things, d, e; Thing *thing; u8 f[0x7D - 0x58], open_, f2[0xA4 - 0x7E]; /* open_: does not close into a lap */ s32 triggers; Trigger *trigger; } Course;
enum { LEFT = 1, RIGHT = 2, DOWN = 4, UP = 8, Z = 0x10, R = 0x20, L = 0x40, A = 0x100, B = 0x200, X = 0x400, Y = 0x800, START = 0x1000 };

/* scenes */
extern s16 lbl_1_bss_960, lbl_1_bss_962, lbl_1_bss_968, lbl_1_bss_96A;
extern void (*lbl_1_bss_7167C)(void), (*lbl_1_bss_71680)(void), (*lbl_1_bss_71684)(void), (*lbl_1_bss_71688)(void), (*lbl_1_bss_7168C)(void);
/* pads */
extern Pad lbl_1_bss_9F8[4]; extern PortAxes lbl_1_bss_A48[4];
/* memory and tasks */
extern s32 __OSCurrHeap;
void *fn_1_45D0(s32 heap, s32 size, const char *file, int line); void fn_1_46B4(s32 heap, void *p, const char *file, int line);
void fn_1_3CF0(void *group, u32 count); void fn_1_435C(void *group); void fn_1_407C(void); void fn_1_41A8(void);
s32 fn_1_3F8C(const char *name, void *f, void *arg, u32 priority);
void fn_1_4A00(s32 in, u8 frames, void *group);
void timer_set_flag_da6(void); void timer_clear_flag_da4(void);
void fn_8006CE1C(f32);
/* course */
extern Course *lbl_1_bss_3BE0;
void fn_1_7ACDC(u32 course); void fn_1_79100(void); void game_b_init_effect_archive(void); void game_b_free_effect_archive(void);
void StageCalc(void), BackGroundCalc(void), LightMain(void), FogMain(void), StageDisp(void), BackGroundDisp(void), DrawOrdSys(void), FogOff(void);
u32 light_calc_buf_size(u16, u16, u16); void light_init_buf(void *);
void light_load_spec(void *); void light_load_obj(void *, u32); u32 light_set_mask(s32);
void GXInitLightPos(void *, f32, f32, f32), GXInitLightDir(void *, f32, f32, f32), GXInitLightSpot(void *, f32, s32), GXInitLightColor(void *, Color), GXInitLightDistAttn(void *, f32, f32, s32);
void fn_80074CF4(f32, f32, f32);
/* camera */
extern CamState camera_state;
void camera_c_set_view_pers(Vec *pos, Vec *at, s16 roll, f32 fov); CamState *camera_get_state_object(void); void camera_update_state(CamState *);
extern u8 *lbl_801A6D00, *lbl_801A66CC;
void lbl_8006DD14(void *, void *); void lbl_8006DCA4(void); void lbl_8006E1D8(Vec *, f32, f32, f32); void fn_8006F4E0(s16 *);
f32 get_aspect_ratio(void); void set_perspective(f32 fov, f32 aspect, f32 near, f32 far);
void frustum_set_camera(Vec *pos, s16 *angles, f32 fov, f32 aspect, f32, f32);
/* text and flat drawing */
void fn_1_49410(void); void fn_1_494DC(s16 font); void fn_1_49514(const Color *); void fn_1_495C8(int align); void fn_1_495FC(void); void fn_1_4955C(f32, f32); void fn_1_496FC(f32 x, f32 y);
void fn_1_4954C(f32 z); void fn_1_4A0D8(const char *); f32 fn_1_4B040(const char *); int sprintf(char *, const char *, ...); int OSReport(const char *, ...);
void debug_draw_begin(void), debug_draw_end(void); void debug_draw_rect_fill(s16 x, s16 y, s16 w, s16 h, Color); void debug_draw_rect_grad(s16 x, s16 y, s16 w, s16 h, Color, Color, Color, Color);
/* where the game keeps the folder names it loads tracks from (Japanese version) */
extern char lbl_1_data_2ECC[]; extern char *lbl_1_data_2AF74[22]; extern u8 lbl_1_data_2B0D4[0x70]; extern void *lbl_1_data_2A8D8[21]; extern u8 lbl_1_data_1EA28[];
#define STAGE_DIR (lbl_1_data_2ECC + (0x1E438 - 0x2ECC))
#define COLI_DIR (lbl_1_data_2ECC + (0x519C - 0x2ECC))
void GameCalcLight(void *);
void fn_800728A8(s32 type, s32 source, s32 dest, s32 op); /* blending */
/* lines in the world */
void GXBegin(s32 kind, s32 format, u16 count); void GXLoadPosMtxImm(const f32 *m, u32 id); void GXSetLineWidth(u8 width, s32 offsets);
void fn_80074918(s32 test, s32 func, s32 write); /* depth */
extern u32 lbl_1_bss_6F5F0; s8 fn_1_A5DC4(void); void fn_1_A6840(u32 shape); /* picture shape: 0 is 4:3; is it wide? */
/* mines and rocks */
void game_b_load_extra_by_index(u32), game_b_free_extra(u32);
void fn_1_E3324(void), fn_1_E35F0(void), PhysObjCalc(void), PhysObjDisp(void), PhysObjPostDisp(void); void *fn_1_E54A8(s16 kind, s16 i); s16 fn_1_E5430(s16 kind); extern u8 lbl_1_bss_6D84A;
/* a machine */
typedef struct { u32 flags; s16 index, kind; u8 a[0x74]; Vec pos, b, speed; u8 c[0x17C - 0xA0]; f32 kmh; u8 d[0x1F4 - 0x180]; f32 gas, brake, steer, lean, slide; u8 e[0x224 - 0x208]; f32 flame; u8 g[0x620 - 0x228]; } Machine;
typedef struct { s16 index, kind; s32 type; u8 colour, a[3]; u32 flags; u32 rest[4]; } MachineEntry;
typedef struct { u8 a[0x38C]; u8 levels, c[3]; u32 flags; u8 b[0x3BA - 0x394]; s16 lod; } MachineLook;
typedef struct { u8 a[0x400]; f32 at[5][32]; } Frame; /* the track's own directions at one place, for every branch */
extern void *lbl_1_data_2A92C[21];
void fn_1_80058(s8 kind, void *entry), fn_1_584D4(void), fn_1_58854(void), fn_1_981C4(void), fn_1_982C4(void), fn_1_98230(void), BurnerDisp(void), CarCalcLight(void *), fn_1_81834(u8, s8, s8);
Machine *fn_1_83070(void *calc, void *draw, MachineEntry *, u32 n); void fn_1_82724(void *calc, void *draw, MachineEntry *, u32 n, u32 mode), fn_1_85878(void), fn_1_22F90(Machine *, s32);
MachineLook *fn_1_868C0(s32 index); s8 fn_1_84408(MachineLook *); s32 OSCheckHeap(s32); void *OSAllocFromHeap(s32, u32); void OSFreeToHeap(s32, void *);
Frame *fn_1_14F04(void); void fn_1_17920(s32 row, f32 part, void *); s32 fn_1_17A9C(const Vec *); s32 fn_1_20A5C(Vec *, f32 *part), fn_1_16BA0(Vec *, f32 *part, s32 from, s32 *branch, s32 strict); void lbl_8006DAEC(void), lbl_8006DB30(void); extern u8 *lbl_1_bss_6EA04; void fn_1_55FC4(f32), fn_1_14F38C(void *entry, u8 *record);
s32 fn_1_15578(Vec *to_hit, Vec *from, f32 *t, Vec *normal, u32 mask, s32 *rows, s32 n, s32, s32, void *);
