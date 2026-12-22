/* ===== v5.16: what a kill counts for =====
 * PS4 does not count kills: no kill history, no kills and deaths, none of the about 40 statistics that lead to medals and
 * missions, and no medals for the way of the kill. The helper does all of that at the start of PS4's kill handler 0x7350c0
 * (kind 49; rdi = net game manager 0x17cb060, rsi = the kill).
 *
 * Where things are:
 *  score manager 0x17dd780: +0 members, +0xe0 number of kills in the history, +0xe4 the history (0x28 x 512), +0x50e4 members
 *    (0xa4 bytes, id first, team at +7), +0x574c teams, +0x60cc players (0x130)
 *  net game manager: net players +0x390 (0x9c0 bytes each), local players +0x370 / +0x378, first kill of the match +0x31d
 *  net player: ids +0x1e4 / +0x1e8 / +0x1ec, team +0x21c, active +0xe1 / +0x5e4, +0x39c time of the last death, +0x3a0 of the
 *    last start, +0x674 id of the partner, +0x770, last damage +0x9a0 (time) / +0x9a4 (by whom), character +0x10 / +0x18
 *  game clock *(0x17c3580)+0xc; statistics 0x5ae4e0 (first argument unused); missions 0x773b50 (0x17da200 + user * 0x1018)
 *  list of weapon statistics 0x13a6170 (0x13 entries), then the entries of 0x9e354807; second list 0x13a66d0 (1 to 0x1a)
 * Switches (state+0x3d79): bit 1 U3MP_KR=0 all of it off, bit 2 U3MP_KR_NOHIST no history, bit 3 U3MP_KR_NOKD no kills and
 * deaths, bit 4 U3MP_KR_NOSTAT no statistics, bit 5 U3MP_KR_NOMEDAL no medals. Counters: X.kr[16] (see ExtState). */
#define KR_OFF 0x200u
#define KR_NOHIST 0x400u
#define KR_NOKD 0x800u
#define KR_NOSTAT 0x1000u
#define KR_NOMEDAL 0x2000u
typedef struct {
 uint8_t type,pad1; uint16_t killer,victim; int8_t kteam,vteam; int32_t time; uint8_t widx,pad2;
 int16_t pos[6]; uint8_t pad3[2]; int32_t f1c; uint8_t f20,f21,f22,f23,f24,f25,pad4[2];
} KRec;
_Static_assert(sizeof(KRec)==0x28&&offsetof(KRec,time)==8&&offsetof(KRec,widx)==0xc&&offsetof(KRec,pos)==0xe&&
 offsetof(KRec,f1c)==0x1c&&offsetof(KRec,f25)==0x25,"KRec");
/* float helpers (helper is built with -mno-sse; values are IEEE bit patterns) */
static uint32_t f_i2f(int32_t v){uint32_t r;__asm__("cvtsi2ss %1,%%xmm0\n\tmovd %%xmm0,%0":"=r"(r):"r"(v):"xmm0");return r;}
static uint32_t f_add(uint32_t a,uint32_t b){uint32_t r;__asm__("movd %1,%%xmm0\n\tmovd %2,%%xmm1\n\taddss %%xmm1,%%xmm0\n\tmovd %%xmm0,%0":"=r"(r):"r"(a),"r"(b):"xmm0","xmm1");return r;}
static uint32_t f_sub(uint32_t a,uint32_t b){uint32_t r;__asm__("movd %1,%%xmm0\n\tmovd %2,%%xmm1\n\tsubss %%xmm1,%%xmm0\n\tmovd %%xmm0,%0":"=r"(r):"r"(a),"r"(b):"xmm0","xmm1");return r;}
static uint32_t f_mul(uint32_t a,uint32_t b){uint32_t r;__asm__("movd %1,%%xmm0\n\tmovd %2,%%xmm1\n\tmulss %%xmm1,%%xmm0\n\tmovd %%xmm0,%0":"=r"(r):"r"(a),"r"(b):"xmm0","xmm1");return r;}
static uint32_t f_div(uint32_t a,uint32_t b){uint32_t r;__asm__("movd %1,%%xmm0\n\tmovd %2,%%xmm1\n\tdivss %%xmm1,%%xmm0\n\tmovd %%xmm0,%0":"=r"(r):"r"(a),"r"(b):"xmm0","xmm1");return r;}
static uint32_t f_sqrt(uint32_t a){uint32_t r;__asm__("movd %1,%%xmm0\n\tsqrtss %%xmm0,%%xmm0\n\tmovd %%xmm0,%0":"=r"(r):"r"(a):"xmm0");return r;}
static int32_t f_trunc(uint32_t a){int32_t r;__asm__("movd %1,%%xmm0\n\tcvttss2si %%xmm0,%0":"=r"(r):"r"(a):"xmm0");return r;}
static int f_lt(uint32_t a,uint32_t b){int r;__asm__("movd %1,%%xmm0\n\tmovd %2,%%xmm1\n\txorl %0,%0\n\tucomiss %%xmm0,%%xmm1\n\tseta %b0":"=&r"(r):"r"(a),"r"(b):"xmm0","xmm1","cc");return r;}  /* a < b */
static int f_le(uint32_t a,uint32_t b){int r;__asm__("movd %1,%%xmm0\n\tmovd %2,%%xmm1\n\txorl %0,%0\n\tucomiss %%xmm0,%%xmm1\n\tsetae %b0":"=&r"(r):"r"(a),"r"(b):"xmm0","xmm1","cc");return r;} /* a <= b */
#define F_1_300 0x3b5a740eu
#define F_ONE 0x3f800000u
#define F_16 0x41800000u
#define F_1_16 0x3d800000u

/* v5.43 PS3 f_9f3654(tags, sid) as PS4 inlines it (0x9f8d1c): tag table built flag 0x1b3efd8, the sid's bucket list at
   0x1b3efd8+bucket (circular, the head itself is the end), node +0x10 sid, +0x14 bit; bit set in tags+0x20[bit>>6]. */
static int kr_tag(uintptr_t base,uint8_t *tags,uint32_t sid,uint32_t bucket){
 uint8_t *t=(uint8_t*)(base+0x1b3efd8);if(!tags||!*t)return 0;
 return u3x_has_tag(t+bucket,tags,sid);}   /* v7.131 C++ */
static uint8_t *kr_ng(uintptr_t base){return (uint8_t*)(base+0x17cb060u);}
/* f004: the score manager is at 0x17dd780, not at 0x17dd778. PS4 passes 0x17dd778 + 8 everywhere, for example to the choice of
 * a spawn place (0x730a00), which reads the kill history. With the address 8 too low it took a player's id for the number of
 * kills and ran off the table: the game crashed after a death in City of Brass (0x73227b). */
static uint8_t *kr_S(uintptr_t base){return (uint8_t*)(base+0x17dd780u);}
static KRec *kr_rec(uint8_t *S,uint32_t i){return (KRec*)(S+0xe4+(uint64_t)i*0x28);}
static uint32_t kr_n(uint8_t *S){return *(uint32_t*)(S+0xe0);}
/* PS3 f_30089c */
static uint8_t *kr_np_by_id(uintptr_t base,uint32_t id){return u3x_kr_np_by_id(base,id);}   /* r2 G44 */
/* PS3 f_359cc4(np,0) */
static int kr_active(uint8_t *np){return u3x_net_player_in_game(np);}   /* v7.131 C++ */
/* current mode entry (PS3 f_300a40 = PS4 0x721050) and its type (+0xc) */
static uint8_t *kr_mode(uintptr_t base){return ((uint8_t*(*)(void*))(base+0x721050u))(kr_ng(base));}
static int32_t kr_mode_type(uintptr_t base){uint8_t *m=kr_mode(base);return m?*(int32_t*)(m+0xc):-1;}
/* PS3 f_3081a4: same player, or same team (never in mode type 0xe) */
static int kr_friendly(uintptr_t base,uint8_t *a,uint8_t *b){return u3x_kr_friendly(base,a,b);}   /* r2 G44 */
/* PS3 f_30feec */
static int kr_30feec(uintptr_t base){return u3x_kr_30feec(base);}   /* r2 G44 */
/* member table index / record (PS3 loops over S+0x50e4 comparing f_358c3c; default record 0x125ed48) */
static uint8_t *kr_prec(uint8_t *S,uint8_t *np){return u3x_kr_prec(S,np);}   /* r2 G44 */
/* stat index <-> weapon sid (PS3 f_2fc84c / f_2fc74c, PS4 0x7ad280 GetWeaponIdByStatIndex) */
static uint32_t *kr_wlist(uintptr_t base){uint64_t *p=((uint64_t*(*)(uint32_t))(base+0x11f2bf0u))(0x9e354807u);return p?(uint32_t*)*p:0;}
static uint32_t kr_statidx(uintptr_t base,uint32_t sid){
 return u3x_weapon_stat_number((const uint32_t*)(base+0x13a6170u),kr_wlist(base),sid);}   /* v7.131 C++ */
static uint32_t kr_statw(uintptr_t base,uint32_t idx){return u3x_kr_statw(base,idx);}   /* r2 S09 C++ */
/* stat event (PS3 f_59c94(0x11f45b0,id,amount,np,0) = PS4 0x5ae4e0) */
static void kr_stat(uintptr_t base,ProfileState *s,uint32_t id,uint32_t amount,uint8_t *np){u3x_kr_stat(base,(void*)s,id,amount,np);}   /* r2 G44 */
/* PS3 f_709b14: sid continued with a string (crc32, msb first, table 0x13a6ff0) */
static uint32_t kr_sid_cat(uintptr_t base,uint32_t h,const char *str){return u3x_kr_sid_cat(base,h,str);}   /* r2 G44 */
/* PS3 f_37b428: profile counter data+8+n*4 (PS4 profile object *(0x17dd610)+user*0x7b00, data at +0x248) */
static void kr_prof_add(uintptr_t base,uint8_t *np,uint32_t n,uint32_t amt){u3x_kr_prof_add(base,np,n,amt);}   /* r2 G44 */
static uint32_t kr_now(uintptr_t base){uint8_t *c=*(uint8_t**)(base+0x17c3580u);return c?*(uint32_t*)(c+0xc):0;}

/* ---- medal sub-checks (PS3 0x379xxx..0x381xxx) ---- */
static const char kr_killed[]="-killed";
/* v7.204 C++: the medal sub-checks are u3x_kr_* in u3x_fixes.cpp */
static void kr_379c18(uintptr_t base,ProfileState *s,uint8_t *knp,uint8_t *info){u3x_kr_379c18(base,s,knp,info);}   /* from above / below */
static void kr_37952c(uintptr_t base,ProfileState *s,uint8_t *S,uint8_t *knp){u3x_kr_37952c(base,s,S,knp);}   /* deaths since the last kill */
static void kr_3817b8(uintptr_t base,ProfileState *s,uint8_t *S,uint8_t *knp,uint8_t *info,int team_mode){u3x_kr_3817b8(base,s,S,knp,info,team_mode);}   /* explosive multi-kill */
static void kr_37992c(uintptr_t base,ProfileState *s,uint8_t *S,uint8_t *knp,uint8_t *info){u3x_kr_37992c(base,s,S,knp,info);}   /* pistol kills */
static void kr_37ab00(uintptr_t base,ProfileState *s,uint8_t *S,uint8_t *knp,uint8_t *info){u3x_kr_37ab00(base,s,S,knp,info);}   /* chained kills */
static void kr_37a4bc(uintptr_t base,ProfileState *s,uint8_t *S,uint8_t *knp){u3x_kr_37a4bc(base,s,S,knp);}   /* long range */
static void kr_379ed8(uintptr_t base,ProfileState *s,uint8_t *S){u3x_kr_379ed8(base,s,S);}   /* objective chains */
static void kr_379ff0(uintptr_t base,ProfileState *s,uint8_t *S,uint8_t *knp){u3x_kr_379ff0(base,s,S,knp);}   /* fewest kills on an enemy */
static void kr_379430(uintptr_t base,ProfileState *s,uint8_t *S,uint8_t *knp){u3x_kr_379430(base,s,S,knp);}   /* betrayal chain */
static void kr_3791ec(uintptr_t base,ProfileState *s,uint8_t *S,uint8_t *knp,uint8_t *vnp,uint8_t *info){u3x_kr_3791ec(base,s,S,knp,vnp,info);}   /* trade kills */
static void kr_37a914(uintptr_t base,ProfileState *s,uint8_t *S,uint8_t *knp){u3x_kr_37a914(base,s,S,knp);}   /* killed every enemy alive */
static void kr_37a16c(uintptr_t base,ProfileState *s,uint8_t *S,uint8_t *knp){u3x_kr_37a16c(base,s,S,knp);}   /* ended a streak */
static void kr_37a32c(uintptr_t base,ProfileState *s,uint8_t *S,uint8_t *knp,uint8_t *info){u3x_kr_37a32c(base,s,S,knp,info);}   /* revenge */

/* ---- step 2: points, cash/XP awards ---- */
#define KR_NOPTS 0x4000u
/* "+points" popup (PS3 f_66c73c -> f_66b940 -> f_65b808), inline on PS4 (0x6820fc): HUD object 0x1805fa0 + user*0x270
   (PS3 0x1297bb0 + user*0x148), list *(obj+0x238)+0x2690 (PS3 *(obj+0x12c)+0x2420): 12 slots of 0x70 {BoundFrame 0x60,
   +0x60 points (-1 = free), +0x64 clock 0x17b4a90+0x114, +0x68 type, +0x69 double}. Position: the victim's frame
   (process +0xb0, PS3 +0x70; translation at +0x20) raised by 1.5 (PS3 0xd8a350); without a victim character (PS3 uses
   an identity frame there) the killer's frame moved to the kill position. Globals 0x1806480 / 0x1b24bd8 = obj. */
#define KR_NOPOPUP 0x8000u
static void kr_popup(uintptr_t base,ProfileState *s,uint8_t *np,uint8_t *at,uint8_t *info,int32_t pts,uint32_t type,uint32_t dbl){
 u3x_kill_popup(base,s,np,at,info,pts,type,dbl);}   /* v7.169 C++ */
/* PS3 f_38115c: score +2/+4 of the player's record, then UpdatePlaces */
static void kr_addscore(uintptr_t base,ProfileState *s,uint8_t *S,uint8_t *np,int32_t pts){
 u3x_add_score(base,s,S,np,pts);}   /* v7.169 C++ */
/* team record (S+0x574c, 0x130 each) +2/+4 */
static void kr_teamscore(uintptr_t base,ProfileState *s,uint8_t *S,uint32_t t,int32_t pts){
 u3x_team_score(base,s,S,t,pts);}   /* v7.169 C++ */
/* PS3 f_37ba38 -> PS4 0x7abb70 (= f_37b4ec: cash, XP, rank-up popup, missions 0x15b46981, profile counters) */
static void kr_award(uintptr_t base,ProfileState *s,uint8_t *S,uint8_t *np,int32_t pts,uint32_t type,uint32_t flag){
 u3x_award(base,s,S,np,pts,type,flag);}   /* v7.169 C++ */
/* PS3 f_34fc04: mode type 0xf with a mode entry */
static int kr_34fc04(uintptr_t base){return u3x_kr_34fc04(base);}   /* v7.169 C++ */
static int32_t kr_dc_int(uintptr_t base,uint32_t off){return u3x_kr_dc_int(base,off);}
static int32_t kr_37c984(uintptr_t base){return u3x_kr_37c984(base);}
static int32_t kr_37c914(uintptr_t base){return u3x_kr_37c914(base);}
static int32_t kr_37c9f4(uintptr_t base){return u3x_kr_37c9f4(base);}
/* kill point getters (PS3 f_5befc/f_5be80/f_5be04/f_5bd88/f_5bd0c/f_5bc90/f_5bc14/f_5bb98 = DC 0xc85e199d +8..+0x24 times
   the booster multiplier) = PS4 0x6621a0 + 0x80*k */
static int32_t kr_kpts(uintptr_t base,uint32_t fn,uint8_t *np){return u3x_kill_points(base,fn,np);}
#define KP_5BEFC 0x6621a0u
#define KP_5BE80 0x662220u
#define KP_5BE04 0x6622a0u
#define KP_5BD88 0x662320u
#define KP_5BD0C 0x6623a0u
#define KP_5BC14 0x6624a0u
#define KP_5BB98 0x662520u
/* PS3 f_365474(0x1248678) double-points event -> PS4 0x17dd620 (+4 active, +0x14 team) */
static int kr_dblpts(uintptr_t base,uint8_t *np){
 return u3x_double_points(base,np);}   /* v7.169 C++ */
/* PS3 f_30ffa8 */
static int kr_30ffa8(uintptr_t base,uint8_t *np,int b){return u3x_kr_30ffa8(base,np,b);}
/* PS3 f_5b62c: AI kill points: DC 0xa977dad3 {id,..,+8 points} (default 100) + DC 0x829f99c6 {weapon,+4 bonus}
   x f_30ffa8 x difficulty (mgr+0x5c28 -> +0x6a48: 3 = 1.5, 4 = 2.0) */
static int32_t kr_5b62c(uintptr_t base,uint32_t w,uint32_t id,uint8_t *knp,int b){
 return u3x_ai_kill_points(base,w,id,knp,b);}   /* v7.169 C++ */

/* ---- what boosters and kickbacks give for a kill ----
 *   Value of a booster: 0x689d20(0x17c3b78, id, net player, out), a float. Inventory: character +0x520; its vtable: +0xe8 add
 *   ammunition (inventory, {u32 weapon, i32 amount, u8 0}, out), +0xf0 give an item (inventory, item, 0, 0, out), +0x80 /
 *   +0x78 weapon in the hand, +0x70 weapon of a slot (inventory, 2). Weapon id: weapon +0x6ec. Weapon definition 0xd436b0
 *   (ammunition per item at +0x58, +4). The kickback meter is the first word at 0x17d79f0 + user * 0x20 and never goes below
 *   0. */
#define KR_NOBOOST 0x10000u
/* PS3 0x382bd0..0x383300: rewards for the killer's linked local player (np +0x674) */
static void kr_booster_kill(uintptr_t base,ProfileState *s,uint8_t *knp,uint32_t fl,uint32_t w){
 u3x_booster_kill(base,s,knp,fl,w);}   /* v7.158 C++ */
/* PS3 f_37d1cc: boosters for a local killer's weapon */
static void kr_37d1cc(uintptr_t base,ProfileState *s,uint8_t *S,uint8_t *knp){
 u3x_weapon_boosters(base,s,S,knp);}   /* v7.158 C++ */

/* ---- medals for the kind of weapon ----
 *   Weapon definitions: table 0x61d589d9 {u32 n, u32 keys at +8, pointers at +0x10}, category at +8 of a definition. A
 *   weapon's data for the net game: 0xd415e0 (tables 0x9e354807 and 0xb4ca46a6), its fields 8 bytes apart. The data behind
 *   them has PS3's offsets; for its type at +0x17c that is taken for granted, not checked. */
static uint8_t *kr_wdef(uintptr_t base,uint32_t w){
 return u3x_weapon_definition(base,w);}   /* v7.158 C++ */
static void kr_37ae3c(uintptr_t base,ProfileState *s,uint8_t *S,uint8_t *knp,uint8_t *info,int team_mode){
 u3x_category_medals(base,s,S,knp,info,team_mode);}   /* v7.158 C++ */
/* f_3814d8: three of each (explosive, category 0, category 1) */
static void kr_3814d8(uintptr_t base,ProfileState *s,uint8_t *S,uint8_t *knp){
 u3x_three_of_each(base,s,S,knp);}   /* v7.158 C++ */

/* ---- the port ---- */
EXT static void kr_port(uintptr_t base,uint8_t *info,ProfileState *s){u3x_kr_port(base,info,(void*)s);}   /* v7.212 C++ */

/* ---- v5.23: a mission is finished: message and cash ----
 *   When a mission's progress reaches its target (0x773b50), PS4 does nothing. The helper marks it as finished, shows
 *   the message (0xc423e4f5, 0x065ba916) and pays the cash.
 *   Mission tracker: user +0x1004. Mission: +0 id, +4 name, +0x1c level, +0x24 cash, +0x34 booster. Profile record
 *   *(0x17dd610) + user * 0x7b00 + 0x248: +0x161c current mission, +0x1620, +0xd04, +0xc84 finished missions (bits), +0x504
 *   cash (through 0x660fb0). Texts: 0xf32ae0 finds one, 0xf32bd0 fills it in, 0xf32080 writes cash ("$1,000"). Booster
 *   0x687d30(0x17c3b40, id): +8 name, +0x28 icon. The HUD shows up to 4 messages (menu 0x17bd080 / 0x17bfa10): text +0x26a8 +
 *   i * 0x80, values +0x28a8 + i * 0x30, clock of the first +0x26a4; icons from the tables *(0x1b24bc8) +0x28 and +0x20. */
static const char *ms_text(uintptr_t base,uint32_t id){
 return u3x_ms_text(base,id);}   /* v7.174 C++ */
static int ms_len(const char *a){return u3x_ms_len(a);}
static int ms_hud(uintptr_t base,int user,const char *txt,uint32_t type,int32_t level,const uint32_t ic[3]){
 return u3x_ms_hud(base,user,txt,type,level,ic);}
static void ms_34b91c(uintptr_t base,ProfileState *s,uint8_t *trk,int32_t *def){
 (void)s;u3x_mission_done(base,trk,def);}   /* v7.174 C++ */
