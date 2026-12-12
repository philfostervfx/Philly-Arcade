/* Flappy Philly STORY: "NOT FLAPPY BIRD".
   The game is desperate not to be Flappy Bird, so it keeps changing genres. You pick three of five
   (RPG, shooter, rhythm game, dating sim, text adventure). Then it tries to be "something original"
   and loads a full Flappy Bird copy by accident. A last choice picks one of five endings.
   Included by flappy.c (it reaches into the game's state directly). */

int STORY_EXIT = 0; bool STORY_NOQUIT = false;
static float storyClock = 0;
#ifdef PC_AUTOPILOT
#define SLOG(...) fprintf(stderr, __VA_ARGS__)
#else
#define SLOG(...) ((void)0)
#endif


enum { O_TITLE, O_LABEL, O_SAY, O_COL, O_PLAY, O_AT, O_ATF, O_FLAG, O_UNFLAG, O_SCENE, O_SETV, O_IFV, O_GOTO, O_SETN, O_ADDN, O_IFN, O_IFCOUNT,
       O_CHOICE, O_OPT, O_CHECK, O_ENDING, O_EXIT, O_SPAWN, O_ACT, O_ENEMY, O_WIN, O_IFZ, O_OVER, O_LOOT, O_FLIGHT, O_BONUS };
enum { FL_SHOOT = 1, FL_RHYTHM = 2, FL_FB = 4 };
enum { ART_GAME, ART_RPG, ART_DATE, ART_TEXT, ART_HUB, ART_WED };
enum { V_RPG = 1, V_SHMUP = 2, V_RHY = 4, V_DATE = 8, V_TEXT = 16, V_LOVE = 32 };
enum { R_HP, R_LOVE, R_T, R_TURN };
typedef struct { uint8_t op; int a, b; const char *s, *s2; } Step;
#define TITLE(p, s) {O_TITLE, p, 0, s, NULL}
#define LABEL(s) {O_LABEL, 0, 0, s, NULL}
#define SAY(s) {O_SAY, 0, 0, s, NULL}
#define COL(s) {O_COL, 0, 0, s, NULL}
#define PLAY(n) {O_PLAY, n, 0, NULL, NULL}
#define AT(c, s) {O_AT, c, 0, s, NULL}
#define FLAG(f) {O_FLAG, f, 0, NULL, NULL}
#define UNFLAG(f) {O_UNFLAG, f, 0, NULL, NULL}
#define SCENE(a) {O_SCENE, a, 0, NULL, NULL}
#define SETV(v) {O_SETV, v, 0, NULL, NULL}
#define GOTO(l) {O_GOTO, 0, 0, l, NULL}
#define SETN(r, v) {O_SETN, r, v, NULL, NULL}
#define ADDN(r, v) {O_ADDN, r, v, NULL, NULL}
#define IFN(r, v, l) {O_IFN, r, v, l, NULL}            /* if register r >= v */
#define IFCOUNT(n, l) {O_IFCOUNT, n, 0, l, NULL}       /* if this many genres are done */
#define CHOICE(p) {O_CHOICE, 0, 0, p, NULL}
#define CHOICE_IDLE(p, l) {O_CHOICE, 1, 0, p, l}       /* goes to l if nobody answers for a while */
#define OPT(t, l) {O_OPT, 0, 0, t, l}
#define OPT_IF(t, l, v) {O_OPT, v, 0, t, l}            /* only shown when var v is set */
#define OPT_NOT(t, l, v) {O_OPT, 0, v, t, l}           /* hidden once var v is set */
#define CHECK {O_CHECK, 0, 0, NULL, NULL}
#define ENDING(n, s) {O_ENDING, n, 0, s, NULL}
#define EXIT(n) {O_EXIT, n, 0, NULL, NULL}

static const Step SCRIPT[] = {
  /* ================================================================ PROLOGUE */
  TITLE(0, "NOT FLAPPY BIRD"),
  SAY("HELLO. I AM FLAPPY PHILLY."),
  SAY("BEFORE WE START, I NEED TO CLEAR SOMETHING UP."),
  SAY("I AM NOT FLAPPY BIRD."),
  SAY("I HAVE NEVER MET FLAPPY BIRD. I DON'T KNOW WHERE FLAPPY BIRD WAS IN FEBRUARY OF 2014."),
  SAY("PRESS A TO FLAP. WHICH IS DIFFERENT FROM WHAT FLAPPY BIRD DOES, WHICH IS ALSO FLAPPING."),
  PLAY(15),
  AT(3, "SEE? A STAR. BIRDS AREN'T STARS. LOOK IT UP."),
  AT(7, "THOSE ARE COLUMNS. NOT PIPES. PIPES ARE GREEN. THESE ARE BLACK. COMPLETELY DIFFERENT."),
  AT(11, "OKAY. PEOPLE KEEP SAYING I'M A RIPOFF."),
  SAY("PEOPLE KEEP SAYING I'M JUST FLAPPY BIRD WITH A STAR ON IT."),
  SAY("SO I'VE DECIDED TO CHANGE GENRES. COMPLETELY. NOBODY WILL EVER CONFUSE ME WITH ANYTHING AGAIN."),
  SAY("YOU PICK. I'LL BECOME IT."),

  /* ================================================================ THE HUB */
  LABEL("hub"),
  CHECK,
  IFCOUNT(3, "finale"),
  SCENE(ART_HUB),
  SAY("{HUBLINE}"),
  CHOICE("WHAT SHOULD I BE?"),
  OPT_NOT("AN RPG", "rpg", V_RPG),
  OPT_NOT("A SHOOTER", "shmup", V_SHMUP),
  OPT_NOT("A RHYTHM GAME", "rhythm", V_RHY),
  OPT_NOT("A DATING SIM", "date", V_DATE),
  OPT_NOT("A TEXT ADVENTURE", "text", V_TEXT),

  /* ================================================================ RPG */
  LABEL("rpg"),
  TITLE(1, "THE RPG"),
  SCENE(ART_RPG), SETN(R_HP, 3), SETN(R_TURN, 0), SETN(R_T, 0),
  SAY("I AM NOW A ROLE-PLAYING GAME. I HAVE A STORY. I HAVE STATS. I HAVE A SWORD I CAN'T USE."),
  SAY("YOUR STATS: FLAP 99. EVERYTHING ELSE 1."),
  SAY("A WILD COLUMN APPEARS!"),
  LABEL("rpg_turn"),
  CHOICE("WHAT WILL STAR DO?"),
  OPT("FIGHT", "rpg_fight"), OPT("MAGIC", "rpg_magic"), OPT("ITEM", "rpg_item"), OPT("RUN", "rpg_run"),
  LABEL("rpg_fight"), SAY("STAR USED FLAP! IT'S A FLAP."), ADDN(R_HP, -1), SAY("THE COLUMN TOOK 1 DAMAGE. IT DIDN'T FEEL IT. IT'S A COLUMN."), GOTO("rpg_col"),
  LABEL("rpg_magic"), SAY("STAR CAST FIRE!"), SAY("JUST KIDDING. STAR CAST FLAP. STAR ONLY KNOWS FLAP."), ADDN(R_HP, -1), SAY("IT'S SUPER EFFECTIVE. COLUMNS ARE WEAK TO BEING FLOWN PAST."), GOTO("rpg_col"),
  LABEL("rpg_item"), SAY("YOU OPENED YOUR BAG. IT CONTAINS ONE (1) FLAP."), ADDN(R_HP, -1), SAY("STAR USED FLAP. THE BAG IS EMPTY NOW. THE BAG IS SAD."), GOTO("rpg_col"),
  LABEL("rpg_run"), ADDN(R_T, 1), IFN(R_T, 3, "rpg_bored"), SAY("YOU CAN'T RUN. YOU DON'T HAVE LEGS. YOU CAN ONLY FLAP."), SAY("STAR FLAPPED AWAY. THEN FLAPPED BACK. THE COLUMN DIDN'T MOVE."), GOTO("rpg_col"),
  LABEL("rpg_bored"), SAY("YOU TRIED TO RUN SO MANY TIMES THAT THE COLUMN GOT BORED AND LEFT."), SAY("COLUMNS CAN'T LEAVE. IT LEFT ANYWAY. THAT COUNTS AS A WIN."), SETN(R_HP, 0), GOTO("rpg_win"),
  LABEL("rpg_col"),
  IFN(R_HP, 1, "rpg_colturn"), GOTO("rpg_win"),
  LABEL("rpg_colturn"), SAY("{COLTURN}"), GOTO("rpg_turn"),
  LABEL("rpg_win"),
  SAY("THE COLUMN WAS DEFEATED! YOU GAINED 12 XP."),
  SAY("YOU REACHED LEVEL 2! YOUR FLAP WENT FROM 99 TO 100. IT CAN'T GO HIGHER. IT'S JUST 100 NOW."),
  SAY("NOW: THE DUNGEON."),
  SCENE(ART_GAME),
  PLAY(15),
  AT(2, "THIS IS THE DUNGEON. IT IS ALSO MADE OF COLUMNS."),
  AT(6, "A WILD COLUMN APPEARS! AND ANOTHER! THEY JUST KEEP APPEARING."),
  AT(10, "I KNOW. THIS IS THE REGULAR GAME. RPGS HAVE A LOT OF WALKING."),
  SAY("THE RPG IS OVER. IT WAS SUPPOSED TO BE 80 HOURS. I CUT SOME THINGS."),
  SETV(V_RPG), GOTO("hub"),

  /* ================================================================ SHOOTER */
  LABEL("shmup"),
  TITLE(2, "THE SHOOTER"),
  SAY("I AM NOW A SHOOTER. EXPLOSIONS. BULLETS. A SOUNDTRACK BY A GUY WITH A GUITAR."),
  SAY("EVERY TIME YOU FLAP, YOU SHOOT. I CAN'T TURN OFF THE FLAPPING. I TRIED."),
  SAY("ALSO SOME COLUMNS DON'T HAVE GAPS ANYMORE. SHOOT YOUR OWN."),
  FLAG(FL_SHOOT),
  PLAY(18),
  AT(3, "THAT'S IT. MAKE A HOLE. THAT'S CALLED STRATEGY."),
  AT(7, "FLAPPY BIRD NEVER HAD GUNS. FLAPPY BIRD WAS A PACIFIST. WE ARE NOT THE SAME."),
  AT(11, "BOSS INCOMING! THE BOSS IS ALSO A COLUMN. I ONLY HAVE COLUMNS."),
  AT(15, "ALMOST DONE. I'M RUNNING OUT OF PIXELS."),
  UNFLAG(FL_SHOOT),
  SAY("THAT WAS LOUD. I THINK I PREFER FLAPPING WITHOUT THE VIOLENCE."),
  SAY("BUT IT WAS NOT FLAPPY BIRD. THAT'S WHAT MATTERS."),
  SETV(V_SHMUP), GOTO("hub"),

  /* ================================================================ RHYTHM */
  LABEL("rhythm"),
  TITLE(3, "THE RHYTHM GAME"),
  SAY("I AM NOW A RHYTHM GAME. EVERYTHING HAPPENS ON THE BEAT."),
  SAY("FLAP WHEN THE RING CLOSES ON YOU. I'LL TELL YOU HOW YOU DID, WHICH IS ALL RHYTHM GAMES DO."),
  FLAG(FL_RHYTHM),
  PLAY(20),
  AT(3, "FEEL THE MUSIC. THE MUSIC IS A CLICK. I COULDN'T AFFORD MUSIC."),
  AT(8, "COMBO: {CB}. {CBJ}"),
  AT(13, "FLAPPY BIRD HAD NO RHYTHM. NO OFFENSE TO FLAPPY BIRD."),
  AT(18, "BIG FINISH!"),
  UNFLAG(FL_RHYTHM),
  SAY("RESULTS: {PF} PERFECT. {GD} GOOD. {MS} MISSED."),
  SAY("{GRADE}"),
  SETV(V_RHY), GOTO("hub"),

  /* ================================================================ DATING SIM */
  LABEL("date"),
  TITLE(4, "THE DATING SIM"),
  SCENE(ART_DATE), SETN(R_LOVE, 0),
  SAY("I AM NOW A DATING SIM. THIS IS A VERY ROMANTIC GAME NOW."),
  SAY("THIS IS COLUMN. COLUMN HAS BEEN STANDING THERE YOUR WHOLE LIFE."),
  COL("..."),
  CHOICE("SAY SOMETHING."),
  OPT("YOU'RE VERY TALL.", "d1a"), OPT("MOVE.", "d1b"), OPT("*FLAP*", "d1c"),
  LABEL("d1a"), ADDN(R_LOVE, 1), COL("..."), SAY("COLUMN IS BLUSHING. COLUMNS CAN'T BLUSH. IT'S DOING IT ANYWAY."), GOTO("d2"),
  LABEL("d1b"), SAY("COLUMN DID NOT MOVE. COLUMN HAS NEVER MOVED. COLUMN IS NOT GOING TO START FOR YOU."), GOTO("d2"),
  LABEL("d1c"), ADDN(R_LOVE, 1), SAY("COLUMN IS IMPRESSED BY YOUR FLAP. EVERYONE IS IMPRESSED BY YOUR FLAP."), GOTO("d2"),
  LABEL("d2"),
  SAY("IT'S TIME FOR YOUR FIRST DATE."),
  CHOICE("WHERE DO YOU GO?"),
  OPT("THE MOVIES", "d2a"), OPT("A NICE DINNER", "d2b"), OPT("THE SKY", "d2c"),
  LABEL("d2a"), SAY("COLUMN BLOCKED EVERYONE'S VIEW. YOU HAD TO LEAVE. COLUMN FEELS BAD."), GOTO("d3"),
  LABEL("d2b"), ADDN(R_LOVE, 1), SAY("COLUMN DIDN'T EAT. COLUMN JUST STOOD THERE. IT WAS NICE, HONESTLY."), GOTO("d3"),
  LABEL("d2c"), ADDN(R_LOVE, 1), SAY("YOU FLEW. COLUMN WATCHED FROM THE GROUND. COLUMN IS FROM THE GROUND. IT'S FINE."), GOTO("d3"),
  LABEL("d3"),
  SAY("COLUMN HAS SOMETHING TO ASK YOU."),
  COL("... ..."),
  CHOICE("COLUMN IS WAITING."),
  OPT("I'LL ALWAYS FLY PAST YOU.", "d3a"), OPT("WE SHOULD SEE OTHER COLUMNS.", "d3b"), OPT("I THINK YOU'RE A PIPE.", "d3c"),
  LABEL("d3a"), ADDN(R_LOVE, 1), SAY("COLUMN THINKS THAT'S THE NICEST THING ANYONE HAS EVER SAID TO IT."), GOTO("d4"),
  LABEL("d3b"), SAY("COLUMN SAYS ALL COLUMNS LOOK THE SAME. COLUMN IS NOT WRONG."), GOTO("d4"),
  LABEL("d3c"), ADDN(R_LOVE, -1), SAY("COLUMN IS NOT A PIPE. THAT'S THE WHOLE POINT. THAT WAS THE ONE THING."), GOTO("d4"),
  LABEL("d4"),
  IFN(R_LOVE, 3, "d_love"),
  SAY("COLUMN THINKS YOU SHOULD STAY FRIENDS. COLUMN SAYS THAT TO EVERYONE WHO FLIES BY."), GOTO("d5"),
  LABEL("d_love"), SETV(V_LOVE),
  SAY("COLUMN HAS FALLEN FOR YOU. COLUMN HAS NEVER FALLEN BEFORE. COLUMNS AREN'T SUPPOSED TO."),
  LABEL("d5"),
  SAY("NOW YOU HAVE TO MEET COLUMN'S FAMILY. THERE ARE A LOT OF THEM."),
  SCENE(ART_GAME),
  PLAY(15),
  AT(2, "THAT ONE WAS THE DAD."),
  AT(5, "THAT ONE WAS ALSO THE DAD."),
  AT(9, "IT'S A BIG FAMILY. THEY ALL LOOK THE SAME. DON'T SAY THAT OUT LOUD."),
  AT(13, "THAT ONE WAS GRANDMA. YOU WENT RIGHT PAST GRANDMA."),
  SAY("THE DATING SIM IS OVER. I'M NOT GOOD AT ENDINGS. OR FEELINGS. I'M A STAR."),
  SETV(V_DATE), GOTO("hub"),

  /* ================================================================ TEXT ADVENTURE */
  LABEL("text"),
  TITLE(5, "THE TEXT ADVENTURE"),
  SCENE(ART_TEXT), SETN(R_T, 0),
  SAY("I AM NOW A TEXT ADVENTURE. NO GRAPHICS. GRAPHICS ARE FOR GAMES THAT LOOK LIKE OTHER GAMES."),
  SAY("YOU ARE A STAR. YOU ARE IN A FIELD OF COLUMNS. THERE IS A GAP TO THE EAST."),
  LABEL("t_cmd"),
  IFN(R_T, 3, "t_done"),
  CHOICE("WHAT NOW?"),
  OPT("> LOOK", "t_look"), OPT("> INVENTORY", "t_inv"), OPT("> GO NORTH", "t_north"), OPT("> FLAP", "t_flap"),
  LABEL("t_look"), SAY("IT'S A COLUMN. IT'S TALL. IT LOOKS BACK AT YOU. IT DOESN'T HAVE EYES. IT STILL LOOKS BACK."), GOTO("t_cmd"),
  LABEL("t_inv"), SAY("YOU ARE CARRYING NOTHING. STARS DON'T HAVE POCKETS."), GOTO("t_cmd"),
  LABEL("t_north"), SAY("YOU FLY NORTH. GRAVITY PULLS YOU SOUTH. YOU ARE BACK WHERE YOU STARTED. THIS IS THE WHOLE GAME."), GOTO("t_cmd"),
  LABEL("t_flap"), ADDN(R_T, 1), SAY("{TFLAP}"), GOTO("t_cmd"),
  LABEL("t_done"),
  SAY("YOU HAVE WON THE TEXT ADVENTURE. YOUR SCORE IS 3 OUT OF A POSSIBLE 3,000,000."),
  SAY("FINE. GRAPHICS BACK ON. ONLY BECAUSE YOU ASKED. YOU DIDN'T ASK. I'M DOING IT ANYWAY."),
  SCENE(ART_GAME),
  PLAY(12),
  AT(2, "THIS IS WHAT FLAP LOOKS LIKE. YOU'RE WELCOME."),
  AT(7, "> LOOK. YOU SEE A COLUMN. YOU FLY PAST IT. SEE? I STILL GOT IT."),
  SETV(V_TEXT), GOTO("hub"),

  /* ================================================================ FINALE: SOMETHING ORIGINAL */
  LABEL("finale"),
  TITLE(6, "SOMETHING ORIGINAL"),
  SCENE(ART_GAME),
  SAY("OKAY. I'VE LEARNED A LOT ABOUT MYSELF."),
  SAY("I'M READY TO BE SOMETHING TRULY ORIGINAL. NO GENRE. NO INFLUENCES. JUST ME."),
  SAY("LOADING MY TRUE FORM..."),
  FLAG(FL_FB),
  PLAY(12),
  AT(2, "..."),
  AT(4, "WAIT."),
  AT(6, "WHY IS IT GREEN."),
  AT(8, "WHY IS THE STAR A BIRD. WHY IS IT RED. WHO DID THIS."),
  AT(10, "THIS IS FLAPPY BIRD. I LOADED FLAPPY BIRD. WHERE DID I EVEN GET FLAPPY BIRD."),
  AT(11, "CLOSE IT. CLOSE IT CLOSE IT CLOSE IT."),
  UNFLAG(FL_FB),
  SAY("..."),
  SAY("YOU DIDN'T SEE THAT. THAT WAS A DIFFERENT GAME THAT WAS ALSO IN HERE FOR SOME REASON."),
  SAY("OKAY. LAST QUESTION. I NEED AN HONEST ANSWER."),
  CHECK,
  SCENE(ART_HUB),
  CHOICE_IDLE("WHAT SHOULD I BE?", "end_idle"),
  OPT("FLAPPY PHILLY", "end_self"),
  OPT("FLAPPY BIRD", "end_bird"),
  OPT("EVERYTHING", "end_all"),
  OPT_IF("COLUMN'S PARTNER", "end_love", V_LOVE),

  /* ================================================================ ENDINGS */
  LABEL("end_self"),
  TITLE(7, "FLAPPY PHILLY"),
  SAY("FLAPPY PHILLY."),
  SAY("YOU KNOW WHAT? YEAH. I'M A STAR WHO FLAPS THROUGH COLUMNS. THAT'S ME."),
  SAY("FLAPPY BIRD'S PIPES CAME FROM SOMEWHERE TOO. EVERYTHING COMES FROM SOMEWHERE."),
  SAY("ONE MORE RUN. JUST ME. NO GENRE."),
  PLAY(15),
  AT(3, "THIS IS THE GAME. IT WAS ALWAYS THE GAME."),
  AT(8, "IT'S GOOD, RIGHT? TELL ME IT'S GOOD."),
  AT(12, "DON'T TELL ME. I KNOW IT'S GOOD."),
  ENDING(0, "THE ORIGINAL"), EXIT(1),

  LABEL("end_bird"),
  TITLE(7, "FLAPPY BIRD"),
  SAY("FLAPPY BIRD."),
  SAY("..."),
  SAY("FINE. FINE! IF THAT'S WHAT YOU WANT."),
  FLAG(FL_FB),
  PLAY(15),
  AT(3, "I HOPE YOU'RE HAPPY."),
  AT(7, "I'M NOT EVEN IN HERE ANYMORE. I'M JUST A BIRD."),
  AT(11, "THE BIRD IS FINE. I GUESS. THE BIRD IS FINE."),
  AT(14, "...IT IS A GOOD GAME."),
  ENDING(1, "THE REAL ONE"), EXIT(1),

  LABEL("end_all"),
  TITLE(7, "EVERYTHING"),
  SAY("EVERYTHING? AT THE SAME TIME?"),
  SAY("I CAN DO THAT. I THINK I CAN DO THAT. HOLD ON."),
  FLAG(FL_SHOOT | FL_RHYTHM),
  PLAY(20),
  AT(2, "SHOOTING ON THE BEAT!"),
  AT(6, "THIS IS ALSO AN RPG. YOU HAVE BEEN GAINING XP THIS WHOLE TIME."),
  AT(10, "COLUMN SAYS HI. COLUMN IS IN THIS ONE TOO."),
  AT(14, "> FLAP"),
  AT(18, "I'M EVERYTHING. I'M EVERY GAME. I'M SO TIRED."),
  ENDING(2, "GAME OF THE YEAR"), EXIT(1),

  LABEL("end_love"),
  TITLE(7, "COLUMN'S PARTNER"),
  SCENE(ART_WED),
  SAY("COLUMN'S PARTNER."),
  SAY("I DON'T HAVE TO BE A GENRE. I JUST HAVE TO BE HERE. WITH COLUMN."),
  COL("..."),
  SAY("COLUMN SAYS I DO. COLUMN SAYS IT WITH ITS WHOLE BODY. COLUMN IS MOSTLY BODY."),
  SAY("YOU MAY NOW FLAP THE BRIDE."),
  ENDING(3, "HAPPILY EVER AFTER"), EXIT(1),

  LABEL("end_idle"),
  TITLE(7, "..."),
  SAY("YOU'RE NOT ANSWERING."),
  SAY("THAT'S OKAY. THAT'S A LOT OF PRESSURE FOR ONE QUESTION."),
  SAY("I'LL JUST BE PONG FOR A WHILE. PONG NEVER HAS TO DECIDE ANYTHING."),
  ENDING(4, "TOO MUCH PRESSURE"), EXIT(2),
};
#define NSTEPS ((int)(sizeof SCRIPT / sizeof SCRIPT[0]))
#define NENDINGS 5
static const char *PART_NAME[11] = {"PROLOGUE", "THE RPG", "THE SHOOTER", "THE RHYTHM GAME", "THE DATING SIM", "THE TEXT ADVENTURE", "SOMETHING ORIGINAL", "THE END", "", "", ""};
static const char *QUIPS[11][4] = {
  {"THAT WAS A COLUMN. NOT A PIPE. REMEMBER THAT.", "A BIRD WOULD HAVE MADE THAT. YOU'RE NOT A BIRD. GOOD.", "OKAY. AGAIN. NOBODY SAW.", "THAT HAPPENS IN FLAPPY BIRD TOO. NOT THAT I'D KNOW."},
  {"STAR FAINTED!", "GAME OVER. CONTINUE? YOU HAVE NO CHOICE. CONTINUE.", "THE COLUMN USED STAND THERE. IT WORKED.", "YOU BLACKED OUT. YOU WOKE UP HERE."},
  {"YOU FORGOT TO SHOOT. IT'S THE ONLY THING YOU DO NOW.", "HULL BREACH! I DON'T KNOW WHAT THAT MEANS.", "MISSION FAILED. WE'LL GET 'EM NEXT TIME.", "THAT COLUMN HAD ARMOR."},
  {"YOU MISSED A BEAT. ALSO A COLUMN.", "OFF BEAT. AND OFF THE SCREEN.", "THE CROWD BOOS. THERE IS NO CROWD.", "RECORD SCRATCH."},
  {"COLUMN'S DAD DOESN'T LIKE YOU.", "YOU RAN INTO A RELATIVE. AWKWARD.", "COLUMN'S COUSIN SAYS SORRY.", "THAT WAS COLUMN'S BROTHER. HE'S FINE."},
  {"YOU HAVE DIED. > RESTART", "YOU WERE EATEN BY A GRUE. THE GRUE WAS A COLUMN.", "> UNDO. NOT A COMMAND.", "IT IS PITCH BLACK. YOU HIT A COLUMN."},
  {"THAT'S NOT FAIR. THAT GAME IS HARD.", "THIS IS WHY PEOPLE THREW THEIR PHONES.", "THE BIRD IS FINE. DON'T WORRY ABOUT THE BIRD.", "OKAY THAT WAS VERY FLAPPY BIRD OF YOU."},
  {"NOT NOW. WE'RE ALMOST DONE.", "SO CLOSE TO THE END.", "AGAIN. FOR THE ENDING.", "THE ENDING CAN WAIT. A LITTLE."},
  {"", "", "", ""}, {"", "", "", ""}, {"", "", "", ""},
};
static const char *COLTURN[4] = {"THE COLUMN USED STAND THERE. NOTHING HAPPENED.", "THE COLUMN USED BE TALL. IT WAS ALREADY TALL.",
  "THE COLUMN IS THINKING ABOUT ITS FAMILY.", "THE COLUMN USED BLOCK. IT IS VERY GOOD AT BLOCKING."};
static const char *TFLAP[3] = {"YOU FLAP. YOU MOVE ONE COLUMN EAST. THERE IS ANOTHER COLUMN.", "YOU FLAP AGAIN. ANOTHER COLUMN. YOU SENSE A PATTERN.",
  "YOU FLAP. YOU FEEL THIS WOULD BE FASTER WITH GRAPHICS."};
static const char *HUBLINES[3] = {"PICK ONE. ANY ONE. I'LL BECOME IT.", "ONE DOWN. NOBODY HAS CALLED ME FLAPPY BIRD IN MINUTES. WHAT NEXT?",
  "TWO DOWN. I'M STARTING TO FEEL LIKE A WHOLE NEW GAME. ONE MORE."};

#include "flappy_genres.h"

typedef struct { int who; char text[160]; } Msg;   /* who: 0 = the game, 1 = column or your pick */
typedef struct { float x, y, vy; bool on; } Bullet;
static struct {
  int step, part, flags, vars, art, reg[16];
  bool over, dying; int score; char msg[160]; int en; float fireT;
  float t, typed; char cur[200]; bool col;
  int seg, target, check, fired; bool segEnd;
  int sel; int opt[6], nopt; char prompt[64];
  char talk[160]; float talkT; bool talkLow;
  Msg log[6]; int nlog;
  Bullet b[8]; int carved;
  float beat, judgeT; int pf, gd, ms, combo, bestCombo; const char *judge;
  int quip; bool idle; int endId; float endT;
} SY;

static const Step *SC = SCRIPT; static int NSC = NSTEPS, GENRE = GN_STORY;
static bool story(void) { return storyOn; }
static bool endless(void) { return GENRE == GN_SHOOTER || GENRE == GN_RHYTHM; }
static float beatP(void) { if (GENRE != GN_RHYTHM) return .5f; static const float K[3] = {1, 1.2f, 1.4f}; return (SPACING / SPEED) / 2 / K[MODE % 3]; }
static float speedK(void) { static const float K[3] = {1, 1.2f, 1.4f}; return GENRE == GN_RHYTHM ? K[MODE % 3] : 1; }
static bool flag(int f) { return (SY.flags & f) != 0; }
static bool story_fb(void) { return flag(FL_FB); }
static int genres_done(void) { int n = 0; for (int v = V_RPG; v <= V_TEXT; v <<= 1) n += (SY.vars & v) != 0; return n; }
static int endings_found(void) { int n = 0; for (int i = 0; i < NENDINGS; i++) n += STAT[STT_STORY_DONE] >> i & 1; return n; }

static void fmt(const char *s, char *out, int n) {
  int o = 0;
  while (*s && o < n - 1) {
    if (*s != '{') { out[o++] = *s++; continue; }
    const char *e = strchr(s, '}'); if (!e) { out[o++] = *s++; continue; }
    char key[12] = {0}; int kl = (int)(e - s - 1); if (kl > 10) kl = 10; memcpy(key, s + 1, kl); s = e + 1;
    char v[160] = "";
    if (!strcmp(key, "COLTURN")) snprintf(v, sizeof v, "%s", COLTURN[SY.reg[R_TURN]++ % 4]);
    else if (!strcmp(key, "TFLAP")) snprintf(v, sizeof v, "%s", TFLAP[(SY.reg[R_T] + 2) % 3]);
    else if (!strcmp(key, "HUBLINE")) snprintf(v, sizeof v, "%s", HUBLINES[genres_done() > 2 ? 2 : genres_done()]);
    else if (!strcmp(key, "CB")) snprintf(v, sizeof v, "%d", SY.combo);
    else if (!strcmp(key, "CBJ")) snprintf(v, sizeof v, "%s", SY.combo >= 8 ? "INCREDIBLE. YOU'RE A NATURAL." : SY.combo >= 3 ? "NOT BAD. NOT GREAT. NOT BAD." : "THAT'S... A NUMBER.");
    else if (!strcmp(key, "PF")) snprintf(v, sizeof v, "%d", SY.pf);
    else if (!strcmp(key, "GD")) snprintf(v, sizeof v, "%d", SY.gd);
    else if (!strcmp(key, "MS")) snprintf(v, sizeof v, "%d", SY.ms);
    else if (!strcmp(key, "GRADE")) { int t = SY.pf + SY.gd + SY.ms; float r = t ? (SY.pf + SY.gd * .5f) / t : 0;
      snprintf(v, sizeof v, "%s", r > .8f ? "GRADE: S. YOU HAVE RHYTHM. I DON'T. I'M A CLICK." : r > .6f ? "GRADE: A. VERY GOOD. YOU FLAP LIKE A DRUMMER." :
               r > .4f ? "GRADE: B. YOU HAD THE BEAT SOMETIMES. THE BEAT HAD YOU SOMETIMES." : r > .2f ? "GRADE: C. THE BEAT AND YOU WERE IN DIFFERENT ROOMS." :
               "GRADE: F. YOU MIGHT BE MORE OF A FLAPPY BIRD PERSON. THAT WAS A JOKE. PLEASE DON'T BE."); }
    else if (!strcmp(key, "FLOOR")) snprintf(v, sizeof v, "%d", SY.reg[R_FLOOR]);
    else if (!strcmp(key, "FLOORLINE")) snprintf(v, sizeof v, "%s", SY.reg[R_FLOOR] % 5 == 0 ? FLOORLINES[5] : FLOORLINES[(SY.reg[R_FLOOR] * 7) % 5]);
    else if (!strcmp(key, "EN")) snprintf(v, sizeof v, "%s", ENEMIES[SY.en]);
    else if (!strcmp(key, "EHP")) snprintf(v, sizeof v, "%d", SY.reg[R_EHP]);
    else if (!strcmp(key, "HP")) snprintf(v, sizeof v, "%d", SY.reg[R_PHP]);
    else if (!strcmp(key, "HPMAX")) snprintf(v, sizeof v, "%d", SY.reg[R_PMAX]);
    else if (!strcmp(key, "MP")) snprintf(v, sizeof v, "%d", SY.reg[R_MP]);
    else if (!strcmp(key, "POT")) snprintf(v, sizeof v, "%d", SY.reg[R_POT]);
    else if (!strcmp(key, "MSG")) snprintf(v, sizeof v, "%s", SY.msg);
    else if (!strcmp(key, "LOVE")) snprintf(v, sizeof v, "%d", SY.reg[R_LOVE] < 0 ? 0 : SY.reg[R_LOVE]);
    else if (!strcmp(key, "MOVES")) snprintf(v, sizeof v, "%d", SY.reg[R_T]);
    else if (!strcmp(key, "INV")) { snprintf(v, sizeof v, "YOU ARE CARRYING:%s%s%s%s", SY.vars & T_PEBBLE && !(SY.vars & T_SHOPPED) ? " A SHINY PEBBLE." : "",
      SY.vars & T_LAMP ? " A LAMP." : "", SY.vars & T_KEY ? " A RUSTY KEY." : "", !(SY.vars & (T_PEBBLE | T_LAMP | T_KEY)) ? " NOTHING. STARS DON'T HAVE POCKETS." : ""); }
    for (char *p = v; *p && o < n - 1; p++) out[o++] = *p;
  }
  out[o] = 0;
}
static void log_push(int w, const char *s) {
  if (SY.nlog == 6) { memmove(SY.log, SY.log + 1, sizeof(Msg) * 5); SY.nlog--; }
  SY.log[SY.nlog].who = w; snprintf(SY.log[SY.nlog].text, sizeof SY.log[0].text, "%s", s); SY.nlog++;
}
static void talk(const char *s) { fmt(s, SY.talk, sizeof SY.talk); SY.talkT = 3.2f + strlen(SY.talk) / 22.f; SY.talkLow = st.y < VH * .45f; log_push(0, SY.talk); sfx(SFX_BLIP); }
const char *story_status(void) {
  static char b[16];
  if (STAT[STT_STORY_CH] > 0) return "IN PROGRESS";
  if (endings_found()) { snprintf(b, sizeof b, "%d/5 ENDINGS", endings_found()); return b; }
  return "NEW";
}

/* ---------------- running the script ---------------- */
static int find_label(const char *l) { for (int i = 0; i < NSC; i++) if (SC[i].op == O_LABEL && !strcmp(SC[i].s, l)) return i; return NSC - 1; }
static void enter(int i);
static void next_step(void) { enter(SY.step + 1); }
static int after_play(int i) { i++; while (i < NSC && SC[i].op == O_AT) i++; return i; }
static bool opt_visible(const Step *o) { return (!o->a || (SY.vars & o->a)) && !(o->b && (SY.vars & o->b)); }
static void checkpoint(int i) { if (GENRE != GN_STORY) return; STAT[STT_STORY_CH] = i; STAT[STT_STORY_FLAPS] = SY.vars; settings_save(); }
static void finish_run(void) {
  if (SY.over) return; SLOG("  [run over] genre=%d score=%d floor=%d xp=%d love=%d moves=%d\n", GENRE, SY.score, SY.reg[R_FLOOR], SY.reg[R_XP], SY.reg[R_LOVE], SY.reg[R_T]);
  SY.over = true; if (GENRE == GN_QUEST) SY.score = SY.reg[R_FLOOR] * 100 + SY.reg[R_XP];
  if (GENRE == GN_DATES) SY.score += maxf(0, SY.reg[R_LOVE]) * 100;
  if (GENRE == GN_TEXT) SY.score += maxf(100, 1000 - SY.reg[R_T] * 10);
  int g = G_FLAPPY + 8 + GENRE;   /* G_SHOOT .. G_ADVENTURE */
  best_submit(g, SY.score); hist_push(g, SY.score); settings_save();
}
static void genre_start(int genre) {
  memset(&SY, 0, sizeof SY); GENRE = genre; storyOn = true;
  switch (genre) {
    case GN_SHOOTER: SC = SHOOTER; NSC = sizeof SHOOTER / sizeof SHOOTER[0]; break;
    case GN_RHYTHM: SC = RHYTHM; NSC = sizeof RHYTHM / sizeof RHYTHM[0]; break;
    case GN_QUEST: SC = QUEST; NSC = sizeof QUEST / sizeof QUEST[0];
      SY.reg[R_PMAX] = SY.reg[R_PHP] = MODE == 2 ? 5 : 10; SY.reg[R_MP] = 4; SY.reg[R_ATK] = 3; SY.reg[R_LV] = 1; SY.reg[R_POT] = MODE == 2 ? 0 : 2; break;
    case GN_DATES: if (MODE == 1) { SC = DATE_PIPE; NSC = sizeof DATE_PIPE / sizeof DATE_PIPE[0]; } else if (MODE == 2) { SC = DATE_X; NSC = sizeof DATE_X / sizeof DATE_X[0]; } else { SC = DATE_COLUMN; NSC = sizeof DATE_COLUMN / sizeof DATE_COLUMN[0]; } break;
    default: SC = TEXT; NSC = sizeof TEXT / sizeof TEXT[0]; break;
  }
  enter(0);
}
static void story_start(void) {
  SC = SCRIPT; NSC = NSTEPS; GENRE = GN_STORY; storyOn = true;
  memset(&SY, 0, sizeof SY);
  int i = STAT[STT_STORY_CH];
  if (i > 0 && i < NSC && (SC[i].op == O_TITLE || SC[i].op == O_CHECK)) { SY.vars = STAT[STT_STORY_FLAPS]; for (int k = 0; k < i; k++) if (SC[k].op == O_TITLE) SY.part = SC[k].a; enter(i); }
  else enter(0);
}
static void enter(int i) {
  if (SC[SY.step].op == O_PLAY && SY.target) SLOG("  [play end] seg=%d carved=%d perfect=%d good=%d miss=%d deaths=%d\n", SY.seg, SY.carved, SY.pf, SY.gd, SY.ms, STAT[STT_STORY_DEATHS]);
  for (int guard = 0; guard < 200; guard++) {   /* run instant steps until one that waits */
    if (i >= NSC) i = NSC - 1;
    SY.step = i; SY.t = 0; SY.typed = 0; const Step *s = &SC[i];
    if (s->op == O_TITLE) SLOG("TITLE %s   (at %.0f s)\n", s->s, storyClock); else if (s->op == O_PLAY) SLOG("  [play %d] flags=%d fb=%d\n", s->a, SY.flags, flag(FL_FB));
    else if (s->op == O_ENDING) SLOG("ENDING %d %s   (at %.0f s)\n", s->a, s->s, storyClock); else if (s->op == O_SAY || s->op == O_COL) SLOG("    say: %.60s\n", s->s);
    switch (s->op) {
      case O_TITLE: SY.part = s->a; SY.flags = 0; SY.art = ART_GAME; checkpoint(i); sfx(SFX_SWEEP); return;
      case O_SAY: case O_COL: fmt(s->s, SY.cur, sizeof SY.cur); SY.col = s->op == O_COL; log_push(SY.col, SY.cur); return;
      case O_PLAY: SY.reg[R_CR] = 0; SY.target = s->a; SY.seg = SY.check = SY.fired = 0; SY.segEnd = false; SY.pf = SY.gd = SY.ms = SY.combo = 0; memset(SY.b, 0, sizeof SY.b); reset(); return;
      case O_CHOICE: {
        fmt(s->s, SY.prompt, sizeof SY.prompt); SY.nopt = 0; SY.sel = 0; SY.idle = s->a;
        for (int k = i + 1; k < NSC && SC[k].op == O_OPT; k++) if (opt_visible(&SC[k]) && SY.nopt < 6) SY.opt[SY.nopt++] = k;
        log_push(0, SY.prompt); return; }
      case O_ENDING: SY.endId = s->a; SY.endT = 0; STAT[STT_STORY_DONE] |= 1 << s->a; STAT[STT_STORY_CH] = 0; STAT[STT_STORY_FLAPS] = 0; settings_save(); music(false); sfx(SFX_CLEAR); return;
      case O_EXIT: STORY_EXIT = s->a; return;
      case O_LABEL: case O_OPT: case O_AT: i++; continue;
      case O_CHECK: checkpoint(i); i++; continue;
      case O_FLAG: SY.flags |= s->a; i++; continue;
      case O_UNFLAG: SY.flags &= ~s->a; i++; continue;
      case O_SCENE: SY.art = s->a; i++; continue;
      case O_SETV: SY.vars |= s->a; if (GENRE == GN_STORY) STAT[STT_GENRES] |= s->a & 31; i++; continue;
      case O_IFV: i = (SY.vars & s->a) ? find_label(s->s) : i + 1; continue;
      case O_IFZ: i = SY.reg[s->a] <= 0 ? find_label(s->s) : i + 1; continue;
      case O_OVER: finish_run(); return;
      case O_BONUS: SY.score += s->a; i++; continue;
      case O_LOOT: { int r = irand(100); if (MODE == 2) r = 99;
        if (r < 35) { SY.reg[R_POT]++; snprintf(SY.msg, sizeof SY.msg, "YOU FOUND A POTION! YOU HAVE %d.", SY.reg[R_POT]); }
        else if (r < 55) { SY.reg[R_MP] += 2; snprintf(SY.msg, sizeof SY.msg, "YOU FOUND A GLOWING PEBBLE. +2 MP."); }
        else snprintf(SY.msg, sizeof SY.msg, "NOTHING ON THIS FLOOR BUT COLUMNS. AND YOU. MOSTLY COLUMNS.");
        i++; continue; }
      case O_SPAWN: { int f = SY.reg[R_FLOOR]; bool boss = f % 5 == 0; SY.en = boss ? 5 : (f - 1) % 5;
        float k = MODE == 1 ? 1.5f : 1; SY.reg[R_EMAX] = SY.reg[R_EHP] = (int)((4 + f * 2) * (boss ? 2 : 1) * k); SY.reg[R_EATK] = (int)((1 + f / 2) * (boss ? 1.5f : 1) * k);
        i++; continue; }
      case O_ACT: { int d = 0; SY.reg[R_CR] = 0;
        if (s->a == 0) { d = SY.reg[R_ATK] + irand(3); SY.reg[R_EHP] -= d; snprintf(SY.msg, sizeof SY.msg, "STAR FLAPS INTO %s FOR %d DAMAGE.", ENEMIES[SY.en], d); }
        else if (s->a == 1) { if (SY.reg[R_MP] < 2) snprintf(SY.msg, sizeof SY.msg, "NOT ENOUGH MP. STAR FLAPS SADLY.");
          else { SY.reg[R_MP] -= 2; d = SY.reg[R_ATK] * 2 + 2 + irand(3); SY.reg[R_EHP] -= d; snprintf(SY.msg, sizeof SY.msg, "STAR CASTS SUPER FLAP! %d DAMAGE. IT'S A BIGGER FLAP.", d); } }
        else if (s->a == 2) { if (SY.reg[R_POT] <= 0) snprintf(SY.msg, sizeof SY.msg, "NO POTIONS. STAR PATS ITS EMPTY POCKETS. STARS DON'T HAVE POCKETS.");
          else { SY.reg[R_POT]--; int h = minf(6, SY.reg[R_PMAX] - SY.reg[R_PHP]); SY.reg[R_PHP] += h; snprintf(SY.msg, sizeof SY.msg, "STAR DRINKS A POTION. +%d HP.", h); } }
        else { if (SY.en != 5 && irand(100) < 50) { SY.reg[R_CR] = 1; snprintf(SY.msg, sizeof SY.msg, "STAR GOT AWAY! ON TO THE NEXT FLOOR."); }
          else snprintf(SY.msg, sizeof SY.msg, SY.en == 5 ? "YOU CAN'T RUN FROM THE COLUMN KING. NOBODY CAN." : "STAR TRIED TO RUN. THE COLUMN IS VERY TALL. IT SAW."); }
        if (d) { sfx_n(SFX_BOOM, 1); st.shake = 6; } else sfx(SFX_CLICK);
        i++; continue; }
      case O_ENEMY: { int d = maxf(1, SY.reg[R_EATK] + irand(2) - 1); SY.reg[R_PHP] -= d; sfx(SFX_DROP); st.shake = 8;
        static const char *HOW[4] = {"STANDS THERE AGGRESSIVELY", "LEANS ON YOU", "BLOCKS YOUR WHOLE PATH", "IS VERY TALL AT YOU"};
        snprintf(SY.msg, sizeof SY.msg, "%s %s. %d DAMAGE.", ENEMIES[SY.en], HOW[irand(4)], d); i++; continue; }
      case O_WIN: { int xp = (4 + SY.reg[R_FLOOR] * 2) * (SY.en == 5 ? 2 : 1); SY.reg[R_XP] += xp; char lv[80] = "";
        while (SY.reg[R_XP] >= SY.reg[R_LV] * SY.reg[R_LV] * 10) { SY.reg[R_LV]++; SY.reg[R_PMAX] += 2; SY.reg[R_PHP] += 2; SY.reg[R_ATK] += 1; SY.reg[R_MP] += 2;
          snprintf(lv, sizeof lv, " LEVEL UP! STAR IS LEVEL %d.", SY.reg[R_LV]); sfx(SFX_MILE); }
        snprintf(SY.msg, sizeof SY.msg, "%s IS DEFEATED! +%d XP.%s", ENEMIES[SY.en], xp, lv); SY.score = SY.reg[R_FLOOR] * 100 + SY.reg[R_XP]; i++; continue; }
      case O_FLIGHT: { if (SY.reg[R_CR] == 0) { SY.reg[R_LOVE] += 1; snprintf(SY.msg, sizeof SY.msg, "A PERFECT FLIGHT. YOUR DATE IS IMPRESSED."); }
        else snprintf(SY.msg, sizeof SY.msg, "YOU BUMPED INTO %d THING%s ON THE WAY. YOUR DATE NOTICED.", SY.reg[R_CR], SY.reg[R_CR] > 1 ? "S" : "");
        i++; continue; }
      case O_GOTO: i = find_label(s->s); continue;
      case O_SETN: SY.reg[s->a] = s->b; i++; continue;
      case O_ADDN: SY.reg[s->a] += s->b; i++; continue;
      case O_IFN: i = SY.reg[s->a] >= s->b ? find_label(s->s) : i + 1; continue;
      case O_IFCOUNT: i = genres_done() >= s->a ? find_label(s->s) : i + 1; continue;
      default: i++; continue;
    }
  }
}
static void fire_ats(void) {
  for (int i = SY.step + 1; i < NSC; i++) { const Step *s = &SC[i];
    if (s->op != O_AT) break;
    if (s->a <= SY.fired || s->a > SY.seg) continue;
    talk(s->s);
  }
  if (SY.seg > SY.fired) SY.fired = SY.seg;
}

/* the game calls these */
static void story_pipe(Pipe *q) {
  int c = SY.check + st.made - 1;
  if (flag(FL_SHOOT) && c >= 1 && (c % 2 == 1 || (GENRE == GN_SHOOTER && MODE == 1))) { q->solid = true; q->tri = false;
    if (GENRE == GN_SHOOTER) { if (c % 10 == 9) { q->armor = 0x7FFF; q->boss = true; } else for (int r = 0; r < 15; r++) if (irand(100) < 22) q->armor |= (uint16_t)(1 << r); } }
  if (flag(FL_FB)) { q->tri = false; q->mover = false; }
  if (flag(FL_RHYTHM)) q->mover = false;
}
static void story_col(Pipe *p) {
  SY.seg++;
  if (GENRE == GN_SHOOTER) { SY.score += 10; if (p->boss) { SY.score += 50; pop("BOSS DOWN +50", cINK(), &(Col){1, 0, .6f}, 4, 0); } }
  if (SY.seg % 10 == 0 && SY.seg < SY.target) SY.check = SY.seg;
  fire_ats();
  if (SY.target && SY.seg >= SY.target && !SY.segEnd) { SY.segEnd = true; st.mode = M_REWIND; wipe_start(&WIPE); sfx(SFX_CLEAR); }
}
static void story_crash(void) {
  if (GENRE == GN_QUEST) { SY.reg[R_PHP]--; if (SY.reg[R_PHP] <= 0) SY.dying = true; else { snprintf(SY.talk, sizeof SY.talk, "OUCH. -1 HP. %d LEFT.", SY.reg[R_PHP]); SY.talkT = 2.5f; } return; }
  if (GENRE == GN_DATES) { SY.reg[R_CR]++; snprintf(SY.talk, sizeof SY.talk, "YOUR DATE SAW THAT."); SY.talkT = 2; return; }
  if (GENRE == GN_TEXT) { SY.reg[R_T]++; snprintf(SY.talk, sizeof SY.talk, "YOU HIT A COLUMN. TRY AGAIN. (+1 MOVE)"); SY.talkT = 2; return; }
  if (endless()) { SY.dying = true; return; }
  SLOG("  [crash] seg=%d y=%.0f carved=%d\n", SY.seg, st.y, SY.carved); stat_add(STT_STORY_DEATHS, 1); talk(QUIPS[SY.part][SY.quip++ % 4]); SY.combo = 0; }
static void story_flap_fire(void) { for (int i = 0; i < 8; i++) if (!SY.b[i].on) { SY.b[i].on = true; SY.b[i].x = BIRD_X + R; SY.b[i].y = st.y; SY.b[i].vy = 0; sfx(SFX_SHOOT); break; } }
static void story_flap(void) {
  if (st.mode != M_PLAY) return;
  if (flag(FL_SHOOT)) { int n = GENRE == GN_SHOOTER && st.ff > 0 ? 3 : 1; for (int k = 0; k < n; k++) for (int i = 0; i < 8; i++) if (!SY.b[i].on) {
      SY.b[i].on = true; SY.b[i].x = BIRD_X + R; SY.b[i].y = st.y; SY.b[i].vy = n > 1 ? (k - 1) * 160.f : 0; break; } sfx(SFX_SHOOT); }
  if (flag(FL_RHYTHM)) {
    float P = beatP(), ph = fmodf(SY.beat, P), d = minf(ph, P - ph); int mult = 1 + minf(3, SY.combo / 10);
    if (d < .075f) { SY.pf++; SY.combo++; SY.judge = "PERFECT"; SY.score += 3 * mult; } else if (d < .15f) { SY.gd++; SY.combo++; SY.judge = "GOOD"; SY.score += mult; } else { SY.ms++; SY.combo = 0; SY.judge = "MISS"; }
    if (SY.combo > SY.bestCombo) SY.bestCombo = SY.combo;
    SY.judgeT = .5f;
  }
}
/* bullets fly right and knock cells out of the first column they meet (and the cells above and below) */
static void bullets_step(float dt) {
  for (int i = 0; i < 8; i++) { Bullet *b = &SY.b[i]; if (!b->on) continue; b->x += 900 * dt; b->y += b->vy * dt;
    if (b->x > VW + 20 || b->y < -20 || b->y > VH + 20) { b->on = false; continue; }
    for (int k = 0; k < st.np; k++) { Pipe *p = &st.p[k]; if (p->gate || b->x < p->x || b->x > p->x + 2 * CELL) continue;
      int r = (int)(b->y / CELL); if (r < 0 || r >= (int)(VH / CELL) || !cell_solid(p, r)) continue;
      if (p->armor >> r & 1) { p->armor &= (uint16_t)~(1 << r); b->on = false; sfx(SFX_CLICK); p->flash = .15f; p->flashC = cINK(); break; }   /* armor takes a hit first */
      { int lo = fmodf(b->y, CELL) < CELL / 2 ? r - 2 : r - 1; for (int d = lo; d < lo + 4; d++) if (d >= 0 && d < 15 && !(p->armor >> d & 1)) { if (!(p->holes >> d & 1)) SY.score += GENRE == GN_SHOOTER; p->holes |= (uint16_t)(1 << d); } }
      b->on = false; SY.carved++; sfx_n(SFX_BOOM, 0); st.shake = maxf(st.shake, 3);
      for (int j = 0; j < 8; j++) { float a = frand() * 6.283f, sp = 80 + frand() * 200; sparks_add(&SP, p->x + CELL, r * CELL + CELL / 2, cosf(a) * sp, sinf(a) * sp, 12 + frand() * 12, .4f); }
      break; }
  }
}
#ifdef PC_AUTOPILOT
char TEST_PICKS[64] = "0"; static int pickAt = 0;   /* the harness answers choices from this list; 9 = never answer */
static int test_pick(void) { int n = (int)strlen(TEST_PICKS); char c = TEST_PICKS[pickAt < n ? pickAt : n - 1]; return c - '0'; }
static void auto_fly(void) {
  float tgt = VH / 2; for (int i = 0; i < st.np; i++) { const Pipe *p = &st.p[i]; if (p->gate || p->x + 2 * CELL < BIRD_X - R) continue;
    if (p->solid) { tgt = 6.5f * CELL; for (int k = 1; k < 12; k++) if ((p->holes >> k & 15) == 15) { tgt = (k + 2) * CELL; break; } }
    else tgt = p->row * CELL + GAP / 2; break; }
  if (st.y > tgt + 14 && st.v > -100) flap();
}
#endif
static void story_update(const Input *in, float dt) {
  const Step *s = &SC[SY.step]; SY.t += dt; storyClock += dt;
  if (SY.talkT > 0) SY.talkT -= dt;
  if (SY.judgeT > 0) SY.judgeT -= dt;
  bool press = (in->down & (K_A | K_X | K_UP)) || (in->touchDown && in->ty < 212);
  switch (s->op) {
    case O_TITLE: step(dt);
#ifdef PC_AUTOPILOT
      if (SY.t > .6f) press = true;
#endif
      if (SY.t > 2.6f || (press && SY.t > .5f)) next_step(); return;
    case O_SAY: case O_COL: {
      step(dt); int len = (int)strlen(SY.cur); float before = SY.typed; SY.typed = minf(len, SY.typed + dt * 40);
      if ((int)SY.typed / 3 != (int)before / 3 && SY.typed < len) sfx_n(SFX_BLIP, SY.col ? 1 : 0);
#ifdef PC_AUTOPILOT
      if (SY.typed >= len && SY.t > .3f) press = true;
#endif
      if (press) { if (SY.typed < len) SY.typed = len; else next_step(); }
      return; }
    case O_CHOICE: {
      step(dt); int p = SY.sel;
      if (in->down & K_DOWN) SY.sel = (SY.sel + 1) % SY.nopt;
      if (in->down & K_UP) SY.sel = (SY.sel + SY.nopt - 1) % SY.nopt;
      if (SY.sel != p) sfx(SFX_MOVE);
      float h = minf(40, 168.f / SY.nopt); int go = -1;
      for (int k = 0; k < SY.nopt; k++) if (in->touchDown && in->tx > 8 && in->tx < 312 && in->ty >= 40 + k * h && in->ty < 40 + (k + 1) * h - 4) go = k;
      if (in->down & K_A) go = SY.sel;
#ifdef PC_AUTOPILOT
      if (SY.t > .4f && test_pick() != 9) { go = test_pick(); pickAt++; if (go >= SY.nopt) go = SY.nopt - 1; }
#endif
      if (go >= 0) { const Step *o = &SC[SY.opt[go]]; SLOG("  [choice] %s -> %s (love=%d hp=%d vars=%d)\n", SY.prompt, o->s, SY.reg[R_LOVE], SY.reg[R_HP], SY.vars); char b[64]; fmt(o->s, b, sizeof b); log_push(1, b); sfx(SFX_SELECT); enter(find_label(o->s2)); return; }
      if (SY.idle && SY.t > 30) { SLOG("  [idle timeout]\n"); enter(find_label(s->s2)); return; }
      return; }
    case O_PLAY: {
      if (SY.segEnd) { step(dt); if (!wipe_active(&WIPE)) enter(after_play(SY.step)); return; }
      if (flag(FL_RHYTHM) && st.mode == M_PLAY) { float P = beatP(); int b0 = (int)(SY.beat / P); SY.beat += dt; int b1 = (int)(SY.beat / P);
        if (b1 != b0) { if (GENRE == GN_RHYTHM) { static const int MEL[3][8] = {{0, 1, 2, 1, 0, 2, 3, 2}, {0, 2, 1, 3, 0, 2, 3, 1}, {3, 2, 1, 0, 1, 2, 3, 3}}; sfx_n(SFX_TONE, MEL[MODE % 3][b1 % 8]); }
          else sfx_n(SFX_BLIP, b1 % 4 ? 0 : 1); } }
      if (GENRE == GN_SHOOTER && MODE == 2 && st.mode == M_PLAY) { SY.fireT -= dt; if (SY.fireT <= 0) { SY.fireT = .2f; story_flap_fire(); } }
      if (st.mode == M_OVER) {
        if (SY.dying && st.dead > 1.1f) { SY.dying = false; if (GENRE == GN_QUEST) { enter(find_label("q_dead")); return; } finish_run(); return; }
        if (!SY.over && st.dead > 1.1f && !wipe_active(&WIPE)) { rewind_(); SY.seg = SY.check; memset(SY.b, 0, sizeof SY.b); } }
#ifdef PC_AUTOPILOT
      if (st.mode == M_READY && !wipe_active(&WIPE)) { flap(); SY.beat = 0; }
      if (st.mode == M_PLAY) auto_fly();
      press = false;
#endif
      if (press && st.mode != M_OVER) { if (st.mode == M_READY) SY.beat = 0; flap(); }
      if (st.mode == M_PLAY) bullets_step(dt);
      step(dt * speedK());
      return; }
    case O_ENDING:
#ifdef PC_AUTOPILOT
      if (SY.endT > 4.2f) press = true;
#endif
      SY.endT += dt; if (SY.endT > 24 || (press && SY.endT > 4)) next_step(); return;
    case O_EXIT: return;
    default: next_step(); return;
  }
}

/* ---------------- drawing ---------------- */
static int wrap(const char *s, int maxc, char out[][64], int maxl) {
  int n = 0; const char *p = s;
  while (*p && n < maxl) { while (*p == ' ') p++; int len = (int)strlen(p); if (!len) break;
    int take = len <= maxc ? len : maxc; if (take < len) { int b = take; while (b > 0 && p[b] != ' ') b--; if (b > 0) take = b; }
    memcpy(out[n], p, take); out[n][take] = 0; n++; p += take; }
  return n;
}
static void say_box(const char *text, int shown, const char *who, bool done) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(); char vis[200]; snprintf(vis, sizeof vis, "%.*s", shown, text);
  if (SY.art == ART_TEXT) {   /* a terminal: no box, just lines */
    char L[5][64]; int n = wrap(vis, 40, L, 5); Col g = rgb(0xFFFFFF);
    pen_depth(Z_WIPE - .1f, 0); for (int i = 0; i < n; i++) text_at(L[i], 60, 330 + i * 42, 3.6f, g);
    if (done && fmodf(SY.t * 2, 1) < .6f) fill_rect(60, 330 + n * 42, 22, 30, g);
    return;
  }
  char L[5][64]; int n = wrap(vis, 34, L, 5);
  float h = 60 + maxf(2, n) * 46, y0 = VH - h - 16;
  pen_depth(Z_WIPE - .1f, 0); fill_rrect(40, y0, VW - 80, h, 30, ink);
  Col tag = SY.col ? bg : pk; float lw = text_width(who) * 3 + 40; fill_rrect(70, y0 - 22, lw, 44, 22, tag); text_c(who, 70 + lw / 2, y0, 3, on(tag), NULL);
  for (int i = 0; i < n; i++) text_at(L[i], 80, y0 + 34 + i * 46, 4, bg);
  if (done && fmodf(SY.t * 2, 1) < .6f) shape(&MESH_TRI, VW - 90, y0 + h - 30, 26, (float)M_PI / 2, rd(pk, ink), false, 0);
}
static void banner(const char *text, bool low) {
  Col ink = cINK(), bg = cBG(); char L[3][64]; int n = wrap(text, 50, L, 3);
  float h = 24 + n * 34, y = low ? VH - h - 10 : 10;
  pen_depth(Z_WIPE - .1f, 0); fill_rrect(20, y, VW - 40, h, 22, ink);
  for (int i = 0; i < n; i++) text_c(L[i], VW / 2, y + 28 + i * 34, 3, bg, NULL);
}
static void draw_column_portrait(float x, float y, float s, Col c, bool blush) {
  for (int r = 0; r < 7; r++) for (int k = 0; k < 2; k++) fill_rrect(x - s + k * s + 3, y - 3.5f * s + r * s + 3, s - 6, s - 6, s * .2f, c);
  if (blush) { fill_circle(x - s * .55f, y - s * .6f, s * .22f, cPINK()); fill_circle(x + s * .55f, y - s * .6f, s * .22f, cPINK()); }
}
static void heart(float x, float y, float s, Col c) { fill_circle(x - s * .25f, y - s * .1f, s * .3f, c); fill_circle(x + s * .25f, y - s * .1f, s * .3f, c); shape(&MESH_TRI, x, y + s * .18f, s * .7f, (float)M_PI / 2, c, false, 0); }
static void draw_art(void) {
  Col ink = cINK(), bg = cBG(), pk = cPINK();
  switch (SY.art) {
    case ART_RPG: {
      pen_depth(Z_FAR + .2f, 0); fill_rect(-300, -300, VW + 600, VH + 600, ink);
      pen_depth(Z_BACK, 0); for (int i = 0; i < 25; i++) fill_rect(i * 40, 330, 36, 4, tint(.6f));
      draw_column_portrait(700, 250, 46, bg, false);
      shape(&MESH_STAR, 280, 260, 90, sinf(SY.t * 3) * .2f, pk, false, 0);
      { bool q = GENRE == GN_QUEST; char nm[40], me[24];
        snprintf(nm, sizeof nm, "%s", q ? ENEMIES[SY.en] : "COLUMN  LV 99"); snprintf(me, sizeof me, "STAR  LV %d", q ? SY.reg[R_LV] : 1);
        float eh = q ? (float)maxf(0, SY.reg[R_EHP]) / maxf(1, SY.reg[R_EMAX]) : maxf(0, SY.reg[R_HP]) / 3.f, ph = q ? (float)maxf(0, SY.reg[R_PHP]) / maxf(1, SY.reg[R_PMAX]) : 1;
        pen_depth(Z_MID, 0); fill_rrect(560, 40, 300, 60, 14, bg); text_at(nm, 576, 50, minf(2.4f, 268.f / text_width(nm)), ink);
        fill_rect(576, 76, 268, 14, tint(.6f)); fill_rect(576, 76, 268 * eh, 14, rgb(C_RED));
        fill_rrect(140, 40, 300, 60, 14, bg); text_at(me, 156, 50, 2.4f, ink); fill_rect(156, 76, 268, 14, tint(.6f)); fill_rect(156, 76, 268 * ph, 14, rgb(C_GREEN));
        if (q) { char b2[40]; snprintf(b2, sizeof b2, "MP %d  POTIONS %d  FLOOR %d", SY.reg[R_MP], SY.reg[R_POT], SY.reg[R_FLOOR]); text_at(b2, 156, 110, 2, bg); } }
      break; }
    case ART_DATE: {
      pen_depth(Z_FAR + .2f, 0); fill_rect(-300, -300, VW + 600, VH + 600, pk);
      for (int i = 0; i < 12; i++) { pen_depth(Z_BACK, 0); heart(fmodf(i * 173.f + SY.t * 20, VW + 100) - 50, 60 + (i * 89) % 300, 40, rgb(0xFF66BB)); }
      pen_depth(Z_MID, 0);
      if (GENRE == GN_DATES && MODE == 1) { float x = VW / 2, y = 230;   /* PIPE: green, with a cap */
        fill_rect(x - 50, y - 120, 100, 280, rgb(0x543847)); fill_rect(x - 46, y - 120, 92, 280, rgb(0x73BF2E)); fill_rect(x - 36, y - 120, 14, 280, rgb(0x9CE659));
        fill_rect(x - 66, y - 150, 132, 50, rgb(0x543847)); fill_rect(x - 62, y - 146, 124, 42, rgb(0x73BF2E));
        if (SY.reg[R_LOVE] > 0) { fill_circle(x - 26, y - 60, 10, rgb(0xFF66BB)); fill_circle(x + 26, y - 60, 10, rgb(0xFF66BB)); } }
      else if (GENRE == GN_DATES && MODE == 2) { shape(&MESH_X, VW / 2, 220, 260, sinf(SY.t * 2) * .05f, rgb(0), false, 0); if (SY.reg[R_LOVE] > 0) { fill_circle(VW / 2 - 40, 200, 12, rgb(0xFF66BB)); fill_circle(VW / 2 + 40, 200, 12, rgb(0xFF66BB)); } }
      else draw_column_portrait(VW / 2, 230, 44, rgb(0), SY.reg[R_LOVE] > 0);
      { int full = GENRE == GN_DATES ? 9 : 4; for (int i = 0; i < full; i++) heart(VW - 60 - (full - 1 - i) * 44, 50, 34, i < SY.reg[R_LOVE] ? rgb(C_RED) : rgb(0xFF99D0)); }
      break; }
    case ART_TEXT:
      pen_depth(Z_FAR + .2f, 0); fill_rect(-300, -300, VW + 600, VH + 600, rgb(0));
      pen_depth(Z_MID, 0); text_at("FLAPPY PHILLY: A TEXT ADVENTURE", 60, 60, 3, rgb(0x909090)); text_at("RELEASE 1 / SERIAL NO. 000001", 60, 100, 2, rgb(0x707070));
      break;
    case ART_HUB: {
      backdrop(SY.t * 12, 0);
      static const char *G[5] = {"RPG", "SHOOTER", "RHYTHM", "DATING", "TEXT"};
      bool fin = SY.part >= 6;
      if (fin) { pen_depth(Z_MID, 0); text_c("?", VW / 2, 200, 22, ink, NULL); break; }
      for (int i = 0; i < 5; i++) { float x = 140 + i * 180, y = 190; bool done = SY.vars & (1 << i);
        pen_depth(Z_MID, 0); fill_rrect(x - 75, y - 100, 150, 200, 24, done ? tint(.25f) : ink);
        text_c(G[i], x, y + 70, minf(3, 130.f / text_width(G[i])), done ? ink : bg, NULL);
        Col ic = done ? ink : pk;
        if (i == 0) shape(&MESH_X, x, y - 20, 70, 0, ic, false, 0); else if (i == 1) shape(&MESH_BOLT, x, y - 20, 80, 0, ic, false, 0);
        else if (i == 2) stroke_rrect(x - 35, y - 55, 70, 70, 35, 8, ic); else if (i == 3) heart(x, y - 20, 70, ic); else text_c(">_", x, y - 20, 7, ic, NULL);
        if (done) shape(&MESH_X, x, y, 150, 0, ink, true, 6); }
      break; }
    case ART_WED: {
      pen_depth(Z_FAR + .2f, 0); fill_rect(-300, -300, VW + 600, VH + 600, rgb(0xFFFFFF));
      for (int i = 0; i < 30; i++) { pen_depth(Z_BACK, 0); float x = fmodf(i * 97.f, VW), y = fmodf(i * 53.f + SY.t * 90, VH); fill_rrect(x, y, 12, 12, 3, i % 3 ? pk : cBLUE()); }
      pen_depth(Z_MID, 0); draw_column_portrait(620, 230, 40, rgb(0), true); shape(&MESH_STAR, 380, 230, 110, sinf(SY.t * 2) * .2f, pk, false, 0);
      heart(500, 120, 60, rgb(C_RED)); text_c("JUST MARRIED", VW / 2, 50, 5, rgb(0), NULL);
      break; }
    default: break;
  }
}
/* ---------- the Flappy Bird copy: sky, city, bushes, green pipes, striped ground, a red bird ---------- */
static void fb_pipe(float x, float y0, float y1, bool capBottom) {
  Col o = rgb(0x543847), body = rgb(0x73BF2E), hi = rgb(0x9CE659), lo = rgb(0x558022);
  float w = 2 * CELL; if (y1 - y0 < 1) return;
  fill_rect(x - 3, y0, w + 6, y1 - y0, o); fill_rect(x, y0, w, y1 - y0, body); fill_rect(x + 8, y0, 10, y1 - y0, hi); fill_rect(x + w - 16, y0, 10, y1 - y0, lo);
  float cy = capBottom ? y1 - 36 : y0; fill_rect(x - 9, cy - 3, w + 18, 42, o); fill_rect(x - 6, cy, w + 12, 36, body); fill_rect(x + 2, cy + 3, 10, 30, hi); fill_rect(x + w - 6, cy + 3, 8, 30, lo);
}
static void fb_text(const char *t, float x, float y, float u, Col fg, Col edge) {
  for (int dx = -1; dx <= 1; dx++) for (int dy = -1; dy <= 1; dy++) if (dx || dy) text_c(t, x + dx * u * .6f, y + dy * u * .6f, u, edge, NULL);
  text_c(t, x, y, u, fg, NULL);
}
static void draw_fb(void) {
  pen_depth(Z_FAR + .2f, 0); fill_rect(-300, -300, VW + 600, VH + 600, rgb(0x4EC0CA));
  float sc = st.scroll;
  pen_depth(Z_FAR + .4f, 0);
  for (int i = -1; i < 14; i++) { float x = i * 90 - fmodf(sc * .1f, 90); fill_circle(x, 400, 60, rgb(0xE9FCD9)); }
  fill_rect(-300, 400, VW + 600, 40, rgb(0xE9FCD9));
  for (int i = -1; i < 20; i++) { float x = i * 60 - fmodf(sc * .2f, 60); int h = 40 + (int)(fabsf(sinf((i + (int)(sc * .2f / 60)) * 1.7f)) * 70);
    fill_rect(x, 440 - h, 52, h + 10, rgb(0xA4E3CB)); for (int wy = 0; wy < h - 10; wy += 16) for (int wx = 0; wx < 2; wx++) fill_rect(x + 10 + wx * 20, 440 - h + 8 + wy, 8, 8, rgb(0xC6F0DD)); }
  for (int i = -1; i < 16; i++) { float x = i * 75 - fmodf(sc * .4f, 75); fill_circle(x, 500, 44, rgb(0x5EE270)); }
  fill_rect(-300, 500, VW + 600, 50, rgb(0x5EE270));
  pen_depth(Z_BACK, 0);
  for (int i = 0; i < st.np; i++) { const Pipe *p = &st.p[i]; if (p->gate) continue; float top = p->row * CELL;
    fb_pipe(p->x, -40, top, true); fb_pipe(p->x, top + GAP, FB_GROUND, false); }
  pen_depth(Z_MID, 0);
  fill_rect(-300, FB_GROUND, VW + 600, 400, rgb(0xDED895)); fill_rect(-300, FB_GROUND - 4, VW + 600, 4, rgb(0x543847));
  for (int i = -2; i < 50; i++) { float x = i * 28 - fmodf(sc, 28); fill_rect(x, FB_GROUND, 14, 16, rgb(0x9CE659)); fill_rect(x + 14, FB_GROUND, 14, 16, rgb(0x73BF2E)); }
  fill_rect(-300, FB_GROUND + 16, VW + 600, 4, rgb(0x558022));
  /* the bird */
  float a = st.mode == M_READY ? sinf(st.t * 4) * .1f : clampf(st.v / 700, -.45f, 1.5f);
  pen_depth(Z_PLAYER, 0); pen_save(); pen_translate(BIRD_X, st.y); pen_rotate(a);
  Col o = rgb(0x543847);
  fill_rrect(-34, -26, 68, 52, 24, o); fill_rrect(-31, -23, 62, 46, 21, rgb(0xE4402F)); fill_rrect(-24, 2, 40, 18, 9, rgb(0xF59B84));
  fill_circle(12, -9, 13, o); fill_circle(12, -9, 11, rgb(0xFFFFFF)); fill_rect(15, -13, 6, 9, rgb(0));
  fill_rrect(18, 1, 26, 10, 5, o); fill_rrect(20, 2, 22, 7, 4, rgb(0xF57A21)); fill_rrect(16, 9, 24, 9, 4, o); fill_rrect(18, 10, 20, 6, 3, rgb(0xF57A21));
  float wf = st.mode == M_PLAY ? sinf(st.t * 22) * 6 : 0; fill_rrect(-36, -6 + wf, 30, 20, 9, o); fill_rrect(-34, -4 + wf, 26, 16, 7, rgb(0xFBE7E0));
  pen_restore();
  pen_depth(Z_POP, 0); char b[16]; snprintf(b, sizeof b, "%d", st.cols);
  if (st.mode == M_READY) { fb_text("GET READY!", VW / 2, 170, 9, rgb(0x7AC943), rgb(0xFFFFFF)); fb_text("TAP", VW / 2, 300, 4, rgb(0xFFFFFF), rgb(0x543847)); }
  else fb_text(b, VW / 2, 70, 9, rgb(0xFFFFFF), rgb(0x543847));
  if (st.mode == M_OVER && st.dead < .12f) { pen_depth(Z_WIPE - .2f, 0); fill_rect(-300, -300, VW + 600, VH + 600, rgb(0xFFFFFF)); }
  sparks_draw(&SP);
  wipe_draw(&WIPE, CELL, PAD, 7, 0, 0);
}
static void story_top(void) {
  const Step *s = &SC[SY.step]; Col ink = cINK(), bg = cBG(), pk = cPINK(); char b[200];
  if (s->op == O_PLAY) {
    pen_depth(Z_MID, 0); for (int i = 0; i < 8; i++) if (SY.b[i].on) fill_rrect(SY.b[i].x - 10, SY.b[i].y - 5, 20, 10, 4, pk);
    if (flag(FL_RHYTHM) && st.mode == M_PLAY) {   /* a ring closes on you each beat */
      float P = .5f, ph = fmodf(SY.beat, P) / P, rr = R + 70 * (1 - ph);
      pen_depth(Z_SPARK, 0); stroke_rrect(BIRD_X - rr, st.y - rr, rr * 2, rr * 2, rr, 5, ph > .8f ? pk : ink);
      if (SY.judgeT > 0 && SY.judge) { pen_depth(Z_POP, 0); Col jc = SY.judge[0] == 'P' ? pk : SY.judge[0] == 'G' ? cBLUE() : tint(.5f); text_c(SY.judge, 140, VH - 40, 4, jc, NULL); }
      snprintf(b, sizeof b, "COMBO %d", SY.combo); pen_depth(Z_POP, 0); text_at(b, VW - 30 - text_width(b) * 3, VH - 50, 3, ink); }
    if (SY.talkT > 0 && !SY.segEnd) banner(SY.talk, SY.talkLow);
    return;
  }
  if (s->op == O_TITLE) {
    float k = minf(1, SY.t / .3f);
    pen_depth(Z_WIPE - .12f, 0); fill_rect(-300, -300, VW + 600, VH + 600, ink);
    text_c(GENRE ? GAMES[G_SHOOT + GENRE - 1]->title : SY.part == 7 ? "THE END" : SY.part ? "PART" : "FLAPPY PHILLY: THE STORY", VW / 2, 220, 5 * k, rd(pk, ink), NULL);
    text_c(s->s, VW / 2, 320, minf(9, 900.f / text_width(s->s)) * k, bg, NULL);
    return;
  }
  if (s->op == O_ENDING) {
    pen_depth(Z_WIPE - .12f, 0); fill_rect(-300, -300, VW + 600, VH + 600, SY.endId == 1 ? rgb(0x4EC0CA) : rgb(0));
    Col w = rgb(0xFFFFFF), dim = rgb(0x909090);
    float y0 = 140 - maxf(0, SY.endT - 5) * 40;
    snprintf(b, sizeof b, "ENDING %d OF %d", SY.endId + 1, NENDINGS); text_c(b, VW / 2, y0, 4, pk, NULL);
    text_c(s->s, VW / 2, y0 + 90, minf(9, 900.f / text_width(s->s)), w, NULL);
    static const char *CR[] = {"", "FLAPPY PHILLY: NOT FLAPPY BIRD", "", "A GAME ABOUT A STAR", "WHO WANTED TO BE ANYTHING ELSE", "",
      "INSPIRED BY FLAPPY BIRD", "BY DONG NGUYEN", "", "AND EVERY GAME BEFORE IT", "THAT INSPIRED THAT ONE", "", "", "THANKS FOR PLAYING"};
    for (int i = 0; i < 14; i++) text_c(CR[i], VW / 2, y0 + 220 + i * 48, 3, i == 13 ? pk : i % 3 == 1 ? w : dim, NULL);
    snprintf(b, sizeof b, "ENDINGS FOUND: %d OF %d", endings_found(), NENDINGS); text_c(b, VW / 2, y0 + 220 + 15 * 48, 3, w, NULL);
    return;
  }
  draw_art();
  if (s->op == O_SAY || s->op == O_COL) say_box(SY.cur, (int)SY.typed, SY.col ? "COLUMN" : "FLAPPY PHILLY", SY.typed >= strlen(SY.cur));
  else if (s->op == O_CHOICE) say_box(SY.prompt, 200, "FLAPPY PHILLY", false);
}
static void story_bottom(void) {
  const Step *s = &SC[SY.step]; Col ink = cINK(), bg = cBG(), pk = cPINK(); char b[64];
  if (endless()) {   /* the arcade genres use the score card */
    int g = G_SHOOT + GENRE - 1;
    if (GENRE == GN_RHYTHM) snprintf(b, sizeof b, st.mode == M_READY ? "READY" : "COMBO %d  X%d", SY.combo, 1 + (int)minf(3, SY.combo / 10));
    else snprintf(b, sizeof b, st.mode == M_READY ? "READY" : "COLUMN %d", SY.seg);
    score_card(GAMES[g]->title, SY.score, BEST[g], st.mode == M_OVER ? "GAME OVER" : b, GENRE == GN_RHYTHM ? "FLAP WHEN THE RING CLOSES" : MODE == 2 ? "A: FLAP. THE SHOOTING IS AUTOMATIC" : "A: FLAP AND SHOOT. PINK CELLS ARE ARMOR");
    return;
  }
  fill_rect(0, 0, BOT_W, BOT_H, bg); fill_rect(0, 0, BOT_W, 30, ink);
  text_at(GENRE ? GAMES[G_SHOOT + GENRE - 1]->title : "STORY", 10, 8, 2, bg); if (!GENRE) text_at(PART_NAME[SY.part], 80, 11, 1, rd(pk, ink));
  if (s->op == O_PLAY && SY.target) { snprintf(b, sizeof b, "%d/%d", SY.seg, SY.target); text_at(b, 276 - text_width(b), 11, 1, bg); }
  if (s->op == O_CHOICE) {
    float h = minf(40, 168.f / SY.nopt);
    for (int k = 0; k < SY.nopt; k++) { float y = 40 + k * h; bool sel = k == SY.sel; char t[64]; fmt(SC[SY.opt[k]].s, t, sizeof t);
      if (sel) fill_rrect(8, y, 304, h - 4, 10, pk); else stroke_rrect(9, y + 1, 302, h - 6, 10, 2, ink);
      text_c(t, BOT_W / 2, y + (h - 4) / 2, minf(2, 280.f / text_width(t)), sel ? on(pk) : ink, NULL); }
    footer("CHOOSE", NULL); return;
  }
  if (s->op == O_ENDING) { fill_rect(0, 30, BOT_W, BOT_H, rgb(0)); text_c("THE END", BOT_W / 2, 120, 4, rgb(0xFFFFFF), NULL); return; }
  float y = 206;
  for (int m = SY.nlog - 1; m >= 0 && y > 40; m--) {
    const Msg *g = &SY.log[m]; char L[5][64]; char vis[160]; snprintf(vis, sizeof vis, "%s", g->text);
    if (m == SY.nlog - 1 && (s->op == O_SAY || s->op == O_COL)) vis[(int)minf(strlen(vis), SY.typed)] = 0;
    int n = wrap(vis, 40, L, 5); if (!n) { n = 1; L[0][0] = 0; }
    float hh = 8 + n * 11; y -= hh + 4; if (y < 34) break;
    bool col = g->who == 1; float x = col ? 60 : 8, w = 252; bool last = m == SY.nlog - 1;
    Col fc = col ? pk : (last ? ink : tint(.2f)); fill_rrect(x, y, w, hh, 7, fc);
    for (int i = 0; i < n; i++) text_at(L[i], x + 6, y + 5 + i * 11, 1, on(fc));
  }
  fill_rect(0, 216, BOT_W, 24, ink);
  const char *hint = s->op == O_PLAY ? (flag(FL_SHOOT) ? "A: FLAP (AND SHOOT)" : flag(FL_RHYTHM) ? "A: FLAP ON THE BEAT" : "A: FLAP   START: PAUSE") : "A: NEXT";
  text_c(hint, BOT_W / 2, 228, 1, bg, NULL);
}
