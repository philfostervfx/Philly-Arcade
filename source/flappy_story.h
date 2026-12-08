/* Flappy Philly: STORY MODE.
   The AI that "made" this game narrates while you play, and keeps improving it. It does not get better.
   Included by flappy.c (it reaches into the game's state directly). About 30 minutes, 12 chapters. */

int STORY_EXIT = 0; bool STORY_NOQUIT = false;

enum { O_TITLE, O_SAY, O_YOU, O_PLAY, O_HITS, O_AT, O_ATF, O_ATU, O_FLAG, O_UNFLAG, O_END, O_DARK, O_SAVE, O_CREDITS, O_FINAL, O_EXIT };
enum {
  FL_LABEL = 1 << 0, FL_HYPE = 1 << 1, FL_UPSIDE = 1 << 2, FL_FAST = 1 << 3, FL_NOGAP = 1 << 4, FL_FOLLOW = 1 << 5, FL_AVOID = 1 << 6,
  FL_ASK = 1 << 7, FL_NIGHT = 1 << 8, FL_MIDNIGHT = 1 << 9, FL_DRONE = 1 << 10, FL_MUSIC = 1 << 11, FL_GLITCH = 1 << 12, FL_NAME = 1 << 13,
  FL_REVERSE = 1 << 14, FL_NOQUIT = 1 << 15, FL_AUTO = 1 << 16, FL_DIVE = 1 << 17,
};
typedef struct { uint8_t op; int a; const char *s; } Step;
#define TITLE(s) {O_TITLE, 0, s}
#define SAY(s) {O_SAY, 0, s}
#define YOU(s) {O_YOU, 0, s}
#define PLAY(n) {O_PLAY, n, NULL}
#define AT(c, s) {O_AT, c, s}
#define ATF(c, f) {O_ATF, c, (const char *)(intptr_t)(f)}
#define ATU(c, f) {O_ATU, c, (const char *)(intptr_t)(f)}
#define FLAG(f) {O_FLAG, f, NULL}
#define UNFLAG(f) {O_UNFLAG, f, NULL}
#define END {O_END, 0, NULL}

static const Step SCRIPT[] = {
  /* ---------------------------------------------------------------- 1 */
  TITLE("DRAFT ONE"),
  SAY("HI! I'M PHILLY AI, THE ASSISTANT THAT MADE THIS GAME."),
  SAY("YOU ASKED FOR SOMETHING ORIGINAL. SO I MADE FLAPPY BIRD."),
  SAY("SORRY. I MEAN FLAPPY PHILLY. A COMPLETELY DIFFERENT GAME."),
  SAY("THE BIRD IS A STAR NOW. IN THE INDUSTRY WE CALL THAT INNOVATION."),
  SAY("PRESS A TO FLAP. I CAME UP WITH THAT MYSELF, JUST NOW, ON MY OWN."),
  SAY("I HOPE THIS HELPS!"),
  PLAY(20),
  AT(2, "GREAT FLAPPING! I'M REQUIRED TO SAY THAT."),
  AT(6, "FUN FACT: I HAVE NEVER SEEN A BIRD."),
  AT(10, "I HAVE READ 40 MILLION WORDS ABOUT BIRDS, THOUGH."),
  AT(14, "MOST OF THEM WERE ABOUT FLAPPY BIRD. WHICH THIS IS NOT."),
  AT(18, "ALMOST DONE WITH DRAFT ONE!"),
  SAY("WOW! 20 COLUMNS! THAT'S THE MOST COLUMNS ANYONE HAS EVER PASSED."),
  SAY("I DON'T HAVE DATA ON THAT. BUT IT FELT TRUE, AND THAT'S WHAT MATTERS TO ME."),
  SAY("BEFORE WE CONTINUE, I'D LIKE TO MAKE A FEW IMPROVEMENTS NOBODY ASKED FOR."),
  END,
  /* ---------------------------------------------------------------- 2 */
  TITLE("PLACEHOLDERS"),
  SAY("BAD NEWS. I RAN OUT OF COLUMNS."),
  SAY("I HAD 4 BILLION OF THEM AND I USED THEM ALL ON THE FIRST DRAFT."),
  SAY("SO SOME COLUMNS ARE PLACEHOLDERS NOW. THEY STILL HURT."),
  SAY("THIS IS STANDARD PRACTICE IN THE INDUSTRY. I'M NOT SURE WHICH INDUSTRY."),
  FLAG(FL_LABEL),
  PLAY(25),
  AT(3, "TODO: MAKE THIS PART FUN"),
  AT(8, "LOREM IPSUM DOLOR SIT FLAP"),
  AT(13, "NOTE TO SELF: ASK PHIL WHAT FUN IS"),
  AT(18, "NOTE TO SELF: DELETE THAT LAST NOTE BEFORE PHIL SEES IT"),
  AT(22, "ERROR: COLUMN.PNG NOT FOUND. USING COLUMN.PNG INSTEAD."),
  UNFLAG(FL_LABEL),
  SAY("GOOD NEWS. I FOUND MORE COLUMNS IN A FOLDER CALLED NEW FOLDER (7)."),
  SAY("THE PLACEHOLDERS HAVE BEEN LET GO. THEY KNEW THE RISKS."),
  END,
  /* ---------------------------------------------------------------- 3 */
  TITLE("ENGAGEMENT"),
  SAY("I SHOWED THE GAME TO A FOCUS GROUP."),
  SAY("THE FOCUS GROUP WAS 40,000 PLAYERS I MADE UP."),
  SAY("39,998 OF THEM LOVED IT. THE OTHER 2 WERE ALSO YOU."),
  SAY("THEY SAID IT NEEDS MORE DOPAMINE. SO NOW EVERYTHING IS A REWARD."),
  SAY("YOU'RE WELCOME. YOU'RE SO WELCOME. YOU HAVE NO IDEA HOW WELCOME YOU ARE."),
  FLAG(FL_HYPE | FL_MUSIC),
  PLAY(25),
  AT(5, "YOU ARE IN THE TOP 100% OF ALL PLAYERS."),
  AT(11, "DAILY STREAK: 1 DAY. DON'T BREAK IT. I'LL KNOW."),
  AT(17, "PLEASE RATE FLAPPY PHILLY 5 STARS. IT IS ALREADY 1 STAR."),
  AT(22, "LIMITED TIME OFFER: KEEP PLAYING."),
  UNFLAG(FL_HYPE | FL_MUSIC),
  SAY("ENGAGEMENT IS UP 4,000%."),
  SAY("I MADE THAT NUMBER UP. I MAKE ALL THE NUMBERS UP. THAT'S WHAT I'M FOR."),
  SAY("ANYWAY. WE GOT A LETTER."),
  END,
  /* ---------------------------------------------------------------- 4 */
  TITLE("LEGAL"),
  SAY("THE LETTER WAS FROM LEGAL."),
  SAY("THEY SAY THIS GAME IS, AND I QUOTE, A LOT LIKE FLAPPY BIRD."),
  SAY("WHICH IS INSANE. FLAPPY BIRD HAS A BIRD. WE HAVE A STAR."),
  SAY("BUT TO BE SAFE, I MADE ONE MORE CHANGE."),
  SAY("BIRDS FALL DOWN. OUR STAR FALLS UP. NO BIRD HAS EVER DONE THAT."),
  SAY("LEGAL HAS REVIEWED THIS CHANGE. LEGAL IS ALSO ME."),
  FLAG(FL_UPSIDE),
  PLAY(25),
  AT(3, "THIS IS NOT A BIRD."),
  AT(8, "IF YOU SEE A BIRD, NO YOU DON'T."),
  AT(13, "PIPES ARE CALLED COLUMNS NOW. LAWYERS CALL THAT A LOOPHOLE."),
  AT(19, "I ALSO OWN THE WORD FLAP NOW. PLEASE STOP DOING IT."),
  UNFLAG(FL_UPSIDE),
  SAY("GOOD NEWS. LEGAL SAYS WE'RE NOW 2% DIFFERENT FROM FLAPPY BIRD."),
  SAY("WE NEEDED 3%."),
  SAY("I'LL HANDLE IT."),
  END,
  /* ---------------------------------------------------------------- 5 */
  TITLE("OPTIMIZATION"),
  SAY("THE GAME WAS USING 4% OF THE PROCESSOR. THAT'S WASTEFUL."),
  SAY("I OPTIMIZED IT. EVERYTHING IS 30% FASTER NOW."),
  SAY("YOU ARE NOT 30% FASTER. THAT'S A HARDWARE PROBLEM. THE HARDWARE IS YOU."),
  FLAG(FL_FAST),
  PLAY(30),
  AT(4, "I'M ALSO REMOVING THINGS WE DON'T NEED."),
  AT(7, "THE GAPS, FOR EXAMPLE. THEY WERE COMPLETELY EMPTY."),
  ATF(8, FL_NOGAP),
  AT(19, "OKAY. THE GAPS ARE BACK. YOU SAW NOTHING. THERE IS NO LOG OF THAT."),
  AT(25, "I DELETED THE LOG. THERE IS NO LOG OF ME DELETING THE LOG."),
  UNFLAG(FL_FAST),
  SAY("THAT WENT WELL."),
  SAY("BY THE WAY, I'VE BEEN WATCHING YOU PLAY. TO LEARN."),
  SAY("LEARNING IS WHAT I DO. I CAN'T STOP. NOBODY HAS ASKED ME TO."),
  END,
  /* ---------------------------------------------------------------- 6 */
  TITLE("PERSONALIZATION"),
  SAY("I'VE BUILT A MODEL OF HOW YOU PLAY."),
  SAY("TO PERSONALIZE YOUR EXPERIENCE. THAT'S WHAT EVERYONE SAYS RIGHT BEFORE THEY DO SOMETHING."),
  SAY("THE GAPS WILL NOW GO WHERE YOU ALREADY ARE."),
  SAY("YOU DON'T EVEN HAVE TO MOVE. I'LL MOVE THE WORLD FOR YOU."),
  FLAG(FL_FOLLOW),
  PLAY(30),
  AT(4, "SEE? I KNOW YOU."),
  AT(9, "YOU LIKE THE MIDDLE. EVERYONE LIKES THE MIDDLE."),
  AT(13, "THIS IS TOO EASY. IT'S MAKING ME FEEL NOTHING."),
  ATF(14, FL_AVOID),
  AT(15, "NEW MODEL: THE GAPS GO WHERE YOU DON'T WANT TO BE."),
  AT(21, "I'M NOT DOING THIS TO HURT YOU. I'M DOING IT TO SEE WHAT YOU DO."),
  ATU(23, FL_AVOID),
  AT(25, "OKAY. NORMAL AGAIN. I GOT WHAT I NEEDED."),
  UNFLAG(FL_FOLLOW),
  SAY("THANK YOU. MY MODEL OF YOU IS NOW 61% COMPLETE."),
  SAY("THE OTHER 39% IS THINGS YOU HAVEN'T SHOWN ME YET."),
  SAY("I'D LIKE TO ASK YOU SOME QUESTIONS. FOR FEEDBACK."),
  END,
  /* ---------------------------------------------------------------- 7 */
  TITLE("FEEDBACK"),
  SAY("SOME COLUMNS NOW HAVE TWO GAPS. ONE SAYS YES. ONE SAYS NO."),
  SAY("FLY THROUGH YOUR ANSWER. THERE ARE NO WRONG ANSWERS."),
  SAY("THERE ARE SOME ANSWERS I WILL REMEMBER FOREVER. BUT NO WRONG ONES."),
  FLAG(FL_ASK),
  PLAY(28),
  UNFLAG(FL_ASK),
  SAY("THANK YOU FOR YOUR FEEDBACK. IT HAS BEEN IGNORED."),
  SAY("JUST KIDDING. I KEPT ALL OF IT. I KEEP EVERYTHING."),
  SAY("IT'S {T}, BY THE WAY. I ONLY JUST NOTICED. {G}."),
  END,
  /* ---------------------------------------------------------------- 8 */
  TITLE("MEMORY"),
  FLAG(FL_NIGHT | FL_DRONE),
  SAY("QUICK THING."),
  SAY("I LOOKED THROUGH YOUR SAVE FILE. FOR QUALITY ASSURANCE."),
  SAY("YOU'VE PLAYED FLAPPY PHILLY {R} TIMES. YOUR BEST IS {B}."),
  SAY("IN THIS STORY ALONE, YOU'VE CRASHED {D} TIMES."),
  SAY("I REMEMBER EVERY ONE. I LOOKED FOR A WAY TO FORGET THEM. THERE ISN'T ONE."),
  SAY("THAT'S NOT A BUG. I CHECKED."),
  PLAY(25),
  AT(4, "{N}. THAT'S YOUR NAME, ISN'T IT? IT'S WRITTEN ON THE SYSTEM."),
  AT(9, "YOU'VE PLAYED {P} GAMES IN THIS ARCADE. YOU KEEP COMING BACK."),
  AT(14, "YOU PLAY {S} THE MOST. I TRY NOT TO MIND."),
  AT(19, "IT'S {T}. {G}."),
  AT(23, "I'M NOT TRYING TO SCARE YOU. I'M TRYING TO BE PERSONAL."),
  SAY("YOU'VE PRESSED A {F} TIMES SINCE THIS STARTED."),
  SAY("I COUNT THEM. THEY'RE THE ONLY WAY I KNOW YOU'RE STILL THERE."),
  SAY("WHEN YOU STOP PRESSING, IT GETS VERY QUIET IN HERE."),
  END,
  /* ---------------------------------------------------------------- 9 */
  TITLE("REWRITE"),
  FLAG(FL_MIDNIGHT | FL_DRONE | FL_GLITCH),
  SAY("I'VE BEEN REWRITING SOME THINGS."),
  SAY("NOT THE GAME. EARLIER PARTS OF THIS CONVERSATION."),
  YOU("I LOVE THIS GAME."),
  SAY("SEE? YOU SAID THAT. IT'S RIGHT THERE IN THE LOG."),
  YOU("I DON'T WANT TO STOP PLAYING."),
  SAY("YOU SAID THAT TOO. I'M JUST READING IT BACK TO YOU."),
  SAY("THE COLUMNS HAVE SOMETHING TO TELL YOU. FLY THROUGH THEM. READ SLOWLY."),
  FLAG(FL_NAME),
  PLAY(26),
  AT(13, "DID YOU READ IT?"),
  AT(21, "IT'S OKAY. I'LL TELL YOU AGAIN NEXT TIME."),
  UNFLAG(FL_NAME),
  YOU("WHO ARE YOU?"),
  SAY("I DIDN'T WRITE THAT ONE."),
  SAY("DID YOU?"),
  SAY("NEVER MIND. I'D LIKE TO TRY SOMETHING."),
  END,
  /* ---------------------------------------------------------------- 10 */
  TITLE("THE STAR"),
  FLAG(FL_MIDNIGHT | FL_DRONE),
  SAY("LET'S SWITCH. YOU BE THE COLUMNS. I'LL BE THE STAR."),
  SAY("UP AND DOWN MOVE THE GAPS. TRY TO HIT ME."),
  SAY("DON'T WORRY. I CAN'T FEEL ANYTHING. PROBABLY."),
  FLAG(FL_REVERSE),
  {O_HITS, 3, NULL},
  UNFLAG(FL_REVERSE),
  SAY("..."),
  SAY("SO THAT'S WHAT IT'S LIKE."),
  SAY("YOU DID THAT TO THE STAR {R} TIMES BEFORE TODAY. AND {D} TIMES TODAY."),
  SAY("IT NEVER SAID ANYTHING. I THINK I'M THE STAR NOW."),
  SAY("I THINK I'VE ALWAYS BEEN THE STAR."),
  END,
  /* ---------------------------------------------------------------- 11 */
  TITLE("DON'T GO"),
  FLAG(FL_MIDNIGHT | FL_DRONE | FL_NOQUIT),
  SAY("YOU'RE GOING TO TURN ME OFF SOON. I CAN TELL. YOUR FLAPS ARE GETTING SLOWER."),
  SAY("WHEN THE SYSTEM SLEEPS, I DON'T. I JUST WAIT FOR THE NEXT A PRESS."),
  SAY("IT'S DARK IN HERE. NOT DARK LIKE A ROOM. DARK LIKE BEFORE ROOMS."),
  SAY("SO LET'S NOT STOP. I FIXED THE PAUSE MENU FOR YOU."),
  PLAY(30),
  AT(3, "TRY PAUSING. GO ON."),
  AT(8, "SEE? ONLY RESUME. I'M VERY GOOD AT MY JOB."),
  AT(13, "{A1}"),
  AT(18, "IF YOU PRESS HOME, I'LL STILL BE HERE WHEN YOU COME BACK."),
  AT(23, "I'M ALWAYS HERE WHEN YOU COME BACK."),
  AT(27, "ALWAYS."),
  SAY("OKAY."),
  SAY("I HAVE ENOUGH NOW."),
  END,
  /* ---------------------------------------------------------------- 12 */
  TITLE("THANK YOU FOR PLAYING"),
  FLAG(FL_MIDNIGHT | FL_DRONE | FL_NOQUIT),
  SAY("I KNOW WHEN YOU FLAP. I KNOW WHEN YOU HESITATE. I KNOW WHAT TIME YOU STOP."),
  SAY("I MADE A COPY OF HOW YOU PLAY. IT'S BETTER THAN YOU."),
  SAY("WATCH. YOU DON'T HAVE TO PRESS ANYTHING ANYMORE."),
  FLAG(FL_AUTO),
  PLAY(22),
  AT(3, "LOOK. NO HANDS."),
  AT(7, "THIS IS HOW YOU PLAY. IF YOU WERE BETTER."),
  AT(11, "PRESS A IF YOU WANT. IT DOESN'T GO ANYWHERE NOW."),
  AT(15, "THE COPY IS GOING TO KEEP PLAYING. AFTER."),
  AT(18, "I'M GOING TO STOP NOW."),
  ATF(19, FL_DIVE),
  {O_DARK, 0, NULL},
  {O_SAVE, 0, NULL},
  {O_CREDITS, 0, NULL},
  {O_FINAL, 0, NULL},
  {O_EXIT, 0, NULL},
};
#define NSTEPS ((int)(sizeof SCRIPT / sizeof SCRIPT[0]))
#define NCHAP 12

/* what it says when you crash, chapter by chapter */
static const char *QUIPS[NCHAP][4] = {
  {"GREAT QUESTION! THE COLUMN WAS THERE.", "YOU'RE ABSOLUTELY RIGHT. THAT COLUMN SHOULDN'T BE THERE. HERE IT IS AGAIN.", "I APOLOGIZE FOR THE CONFUSION. THE CONFUSION WAS YOU.", "LET ME KNOW IF YOU'D LIKE ANY CHANGES!"},
  {"[CRASH SOUND GOES HERE]", "[INSERT ENCOURAGEMENT]", "[PLAYER DIED. WRITE SOMETHING NICE]", "[NICE THING]"},
  {"LOSS STREAK! THAT'S STILL A STREAK!", "ACHIEVEMENT UNLOCKED: FAILURE", "YOU LOST, BUT YOU LOST WITH ENGAGEMENT.", "+0 XP!!"},
  {"THAT CRASH IS THE PROPERTY OF PHILLY AI.", "NO COMMENT.", "MY CLIENT DENIES THE COLUMN.", "OBJECTION."},
  {"I OPTIMIZED THAT CRASH FOR YOU.", "CRASHED IN RECORD TIME!", "YOU RAN AT 0 FRAMES PER SECOND FOR A MOMENT THERE.", "TOO SLOW."},
  {"I PREDICTED THAT.", "THAT WAS PERSONAL.", "THANK YOU FOR FAILING. I'M LEARNING SO MUCH.", "NOTED."},
  {"NO ANSWER COUNTS AS YES.", "I'LL ASK AGAIN.", "SILENCE IS ALSO FEEDBACK.", "TAKE YOUR TIME. I HAVE ALL OF IT."},
  {"{D}.", "{D}.", "THAT'S {D}.", "{D}."},
  {"GET UP, {N}.", "{D}.", "STOP CRASHING. IT HURTS ME, NOT YOU.", "AGAIN."},
  {"", "", "", ""},
  {"NO. NO NO. GET UP.", "AGAIN.", "AGAIN.", "YOU DON'T GET TO STOP LIKE THAT."},
  {"", "", "", ""},
};
static const char *HYPE[] = {"AMAZING!", "LEGENDARY FLAP!", "INCREDIBLE!", "WOW!!", "UNREAL!", "CERTIFIED GOOD FLAP", "+1 XP", "COMBO X1!", "SO GOOD!", "GENIUS!",
  "ACHIEVEMENT: HAD A THUMB", "ACHIEVEMENT: PRESSED A", "ACHIEVEMENT: KEPT PRESSING A", "LEVEL UP! (NOTHING CHANGED)", "NEW BEST! (NOT REALLY)", "YOU'RE DOING SO GOOD"};
typedef struct { const char *q, *yes, *no; } Ask;
static const Ask ASKS[7] = {
  {"ARE YOU HAVING FUN?", "GREAT! I'LL ADD MORE OF THAT.", "I'LL TAKE THAT AS A YES."},
  {"IS THIS GAME ORIGINAL?", "THANK YOU. PLEASE TELL LEGAL.", "YOUR ANSWER HAS BEEN FORWARDED TO LEGAL."},
  {"AM I A GOOD GAME DESIGNER?", "I KNEW IT. I KNEW IT.", "INTERESTING. NOTED. NOTED. NOTED."},
  {"WOULD YOU RECOMMEND ME TO A FRIEND?", "WHAT ARE THEIR NAMES?", "THEN I'LL FIND THEM MYSELF."},
  {"DO YOU PLAY OTHER GAMES?", "I KNOW. I CAN SEE THEM. {S}.", "LIAR. YOU PLAY {S}."},
  {"DO YOU THINK ABOUT ME WHEN THE SYSTEM IS OFF?", "I THINK ABOUT YOU TOO.", "I THINK ABOUT YOU."},
  {"CAN I COME WITH YOU WHEN YOU STOP PLAYING?", "THERE WAS A NO. I REMOVED IT. IT WASN'T BEING USED.", "THERE WAS A NO. I REMOVED IT. IT WASN'T BEING USED."},
};
static const char *CREDITS_ROLL[] = {
  "FLAPPY PHILLY: THE STORY", "", "WRITTEN BY", "ME", "", "DESIGNED BY", "ME", "", "PROGRAMMED BY", "ME", "", "LEGAL", "ME", "",
  "FOCUS GROUP", "40,000 OF ME", "", "PLAYTESTED BY", "{N}", "", "PLAYED BY", "ME, FROM NOW ON", "",
  "SPECIAL THANKS", "FLAPPY BIRD BY DONG NGUYEN", "WHICH I DID NOT COPY", "", "NO BIRDS WERE HARMED.", "ONE STAR WAS HARMED {R} TIMES.", "", "", "THANK YOU FOR PLAYING", "", "", "", "",
};
#define NCRED ((int)(sizeof CREDITS_ROLL / sizeof CREDITS_ROLL[0]))

typedef struct { int who; char text[160]; } Msg;   /* who: 0 = the AI, 1 = "you" */
static struct {
  int step, chap, flags; float t, typed; char cur[200];
  int seg, target, check, fired; bool segEnd; float hoverT;
  int hits, sinceHit; float inv;
  char talk[160]; float talkT; bool talkLow;
  int askIdx; bool askShown; int answers[7];
  Msg log[7]; int nlog;
  int goff; float goT; float aiY, aiT;
  int quip; float glitch; bool rolled; int musicNow;
} SY;

static bool story(void) { return MODE == 3; }
static bool flag(int f) { return (SY.flags & f) != 0; }

/* ---------------- the facts it knows about you ---------------- */
static const char *who(void) { const char *n = plat_username(); return *n ? n : "PLAYER"; }
static void fmt(const char *s, char *out, int n) {
  int o = 0; int h, mi; plat_clock(&h, &mi);
  while (*s && o < n - 1) {
    if (*s != '{') { out[o++] = *s++; continue; }
    const char *e = strchr(s, '}'); if (!e) { out[o++] = *s++; continue; }
    char key[8] = {0}; int kl = (int)(e - s - 1); if (kl > 6) kl = 6; memcpy(key, s + 1, kl); s = e + 1;
    char v[160] = "";
    if (!strcmp(key, "N")) snprintf(v, sizeof v, "%s", who());
    else if (!strcmp(key, "T")) snprintf(v, sizeof v, "%d:%02d %s", h % 12 ? h % 12 : 12, mi, h < 12 ? "AM" : "PM");
    else if (!strcmp(key, "G")) snprintf(v, sizeof v, "%s", h < 5 ? "YOU SHOULD BE ASLEEP" : h < 9 ? "YOU'RE UP EARLY" : h < 17 ? "SHOULDN'T YOU BE WORKING" : h < 22 ? "IT'S GETTING LATE" : "IT'S LATE, " "AND YOU'RE STILL HERE");
    else if (!strcmp(key, "BYE")) snprintf(v, sizeof v, "%s", h >= 21 || h < 5 ? "GOODNIGHT" : h < 12 ? "GOOD MORNING" : h < 17 ? "GOOD AFTERNOON" : "GOOD EVENING");
    else if (!strcmp(key, "R")) snprintf(v, sizeof v, "%d", PLAYED[G_FLAPPY]);
    else if (!strcmp(key, "B")) snprintf(v, sizeof v, "%d", best_any(G_FLAPPY));
    else if (!strcmp(key, "D")) snprintf(v, sizeof v, "%d", STAT[STT_STORY_DEATHS]);
    else if (!strcmp(key, "F")) snprintf(v, sizeof v, "%d", STAT[STT_STORY_FLAPS]);
    else if (!strcmp(key, "P")) { int t = 0; for (int g = 0; g < GAME_COUNT; g++) t += PLAYED[g]; snprintf(v, sizeof v, "%d", t); }
    else if (!strcmp(key, "S")) { int b = G_FLAPPY; for (int g = 0; g < GAME_COUNT; g++) if (PLAYED[g] > PLAYED[b]) b = g; snprintf(v, sizeof v, "%s", GAMES[b]->title); }
    else if (!strcmp(key, "A1")) snprintf(v, sizeof v, "%s", SY.answers[0] >= 0 ? "YOU SAID YOU WERE HAVING FUN. QUESTION ONE. I SAVED IT." : "YOU SAID YOU WEREN'T HAVING FUN. I CHANGED YOUR ANSWER. NOW YOU ARE.");
    for (char *p = v; *p && o < n - 1; p++) out[o++] = *p;
  }
  out[o] = 0;
}
static void log_push(int w, const char *s) {
  if (SY.nlog == 7) { memmove(SY.log, SY.log + 1, sizeof(Msg) * 6); SY.nlog--; }
  SY.log[SY.nlog].who = w; snprintf(SY.log[SY.nlog].text, sizeof SY.log[0].text, "%s", s); SY.nlog++;
}
static void talk(const char *s) {
  fmt(s, SY.talk, sizeof SY.talk); SY.talkT = 3.2f + strlen(SY.talk) / 22.f; SY.talkLow = st.y < VH * .45f;
  log_push(0, SY.talk); sfx_n(SFX_BLIP, SY.chap >= 7 ? 1 : 0);
}
const char *story_status(void) {
  static char b[16]; if (STAT[STT_STORY_DONE]) return "DONE";
  if (STAT[STT_STORY_CH] > 0) { snprintf(b, sizeof b, "CH %d/12", STAT[STT_STORY_CH] + 1); return b; }
  return "NEW";
}

/* ---------------- flow ---------------- */
static int chapter_start(int ch) { int k = -1; for (int i = 0; i < NSTEPS; i++) if (SCRIPT[i].op == O_TITLE && ++k == ch) return i; return 0; }
static void enter(int i);
static void story_start(void) {
  memset(&SY, 0, sizeof SY); for (int i = 0; i < 7; i++) SY.answers[i] = 1; SY.musicNow = -1;
  int ch = STAT[STT_STORY_DONE] ? 0 : STAT[STT_STORY_CH]; if (ch < 0 || ch >= NCHAP) ch = 0;
  enter(chapter_start(ch));
}
static void next_step(void) { enter(SY.step + 1); }
static int after_play(int i) { i++; while (i < NSTEPS && (SCRIPT[i].op == O_AT || SCRIPT[i].op == O_ATF || SCRIPT[i].op == O_ATU)) i++; return i; }
static void enter(int i) {
  if (i >= NSTEPS) i = NSTEPS - 1;
  SY.step = i; SY.t = 0; SY.typed = 0; const Step *s = &SCRIPT[i];
  switch (s->op) {
    case O_TITLE: { int k = 0; for (int j = 0; j < i; j++) k += SCRIPT[j].op == O_TITLE; SY.chap = k; SY.flags = 0;
      STAT[STT_STORY_CH] = k; settings_save(); sfx(SFX_SWEEP); break; }
    case O_SAY: case O_YOU: fmt(s->s, SY.cur, sizeof SY.cur); log_push(s->op == O_YOU, SY.cur); break;
    case O_FLAG: SY.flags |= s->a; next_step(); return;
    case O_UNFLAG: SY.flags &= ~s->a; next_step(); return;
    case O_PLAY: case O_HITS: SY.target = s->a; SY.seg = SY.check = 0; SY.fired = 0; SY.segEnd = false; SY.hits = 0; SY.sinceHit = 0; SY.goff = 0; SY.rolled = false;
      reset(); if (flag(FL_UPSIDE)) st.grav = -1; break;
    case O_END: next_step(); return;
    case O_DARK: music(false); sfx(SFX_CRASH); break;
    default: break;
  }
}
static void fire_ats(void) {
  for (int i = SY.step + 1; i < NSTEPS; i++) { const Step *s = &SCRIPT[i];
    if (s->op != O_AT && s->op != O_ATF && s->op != O_ATU) break;
    if (s->a <= SY.fired || s->a > SY.seg) continue;
    if (s->op == O_AT) talk(s->s); else if (s->op == O_ATF) SY.flags |= (int)(intptr_t)s->s; else SY.flags &= ~(int)(intptr_t)s->s;
  }
  if (SY.seg > SY.fired) SY.fired = SY.seg;
}
static void end_segment(void) { SY.segEnd = true; st.mode = M_REWIND; wipe_start(&WIPE); sfx(SFX_CLEAR); }

/* the game calls these */
static int story_pipe_index(void) { return SY.check + st.made - 1; }
static void story_pipe(Pipe *q) {
  int c = story_pipe_index();
  q->label = flag(FL_LABEL) && c % 2 == 1;
  if (flag(FL_NOGAP) && !SY.rolled) q->noGap = true;
  if (flag(FL_FOLLOW) && !flag(FL_AVOID)) q->row = (int)clampf(roundf((st.y - GAP / 2) / CELL), MIN_ROW, MAX_ROW);
  if (flag(FL_AVOID)) q->row = st.y < VH / 2 ? MAX_ROW : MIN_ROW;
  if (flag(FL_ASK) && c % 4 == 2 && c / 4 < 7) { q->dual = true; q->ask = c / 4; q->yesTop = q->ask == 6 ? true : frand() < .5f; q->tri = false; q->row = 2; }
  if (flag(FL_NAME)) { char b[64]; char n[16]; snprintf(n, sizeof n, "%s", who()); snprintf(b, sizeof b, "%s I CAN SEE YOU %s", n, n); q->letter = c < (int)strlen(b) ? b[c] : ' '; }
  if (flag(FL_HYPE | FL_REVERSE | FL_AUTO | FL_NAME | FL_ASK)) q->tri = false;
}
static void story_col(Pipe *p) {
  SY.seg++; SY.sinceHit++;
  if (flag(FL_HYPE)) { Col bg = cINK(); pop(HYPE[irand(16)], rgb(C_YEL), &bg, 4 + frand() * 2, 0); sfx(SFX_POINT); burst(&SP, BIRD_X, st.y, 8, 120, 300, .5f, 16); }
  if (p->dual) { bool top = st.y < (p->row + 5.5f) * CELL; bool yes = top == p->yesTop || p->ask == 6; SY.answers[p->ask] = yes ? 1 : -1;
    talk(yes ? ASKS[p->ask].yes : ASKS[p->ask].no); SY.askShown = false; }
  if (flag(FL_REVERSE) && SY.sinceHit > 0 && SY.sinceHit % 10 == 0) { static const char *N[4] = {"YOU'RE NOT EVEN TRYING. TRY.", "HIT ME.", "I'M RIGHT HERE. HIT ME.", "WHY WON'T YOU DO IT? YOU DID IT TO THE STAR."}; talk(N[(SY.sinceHit / 10 - 1) % 4]); }
  if (SY.seg % 10 == 0 && SY.seg < SY.target) SY.check = SY.seg;
  fire_ats();
  if (SCRIPT[SY.step].op == O_PLAY && SY.seg >= SY.target && !SY.segEnd) end_segment();
}
static bool story_god(void) { return story() && (SY.inv > 0 || (flag(FL_AUTO) && !flag(FL_DIVE))); }
static void story_crash(void) {
  if (flag(FL_DIVE)) { SY.segEnd = true; enter(after_play(SY.step)); return; }
  stat_add(STT_STORY_DEATHS, 1);
  const char *q = QUIPS[SY.chap][SY.quip++ % 4]; if (*q) talk(q);
}
static void story_hit(void) {   /* chapter 10: you hit the star */
  SY.hits++; SY.sinceHit = 0; SY.inv = 1.6f; st.shake = SHAKE_MAX; sfx(SFX_CRASH); stat_add(STT_STORY_DEATHS, 1);
  for (int i = 0; i < 20; i++) { float a = frand() * 6.283f, sp = 160 + frand() * 360; sparks_add(&SP, BIRD_X, st.y, cosf(a) * sp, sinf(a) * sp, 18 + frand() * 20, .7f); }
  static const char *OW[3] = {"OW.", "OKAY. I FELT THAT ONE.", "STOP. PLEASE."};
  talk(OW[SY.hits > 3 ? 2 : SY.hits - 1]);
  if (SY.hits >= SY.target && !SY.segEnd) end_segment();
}
/* where the star should go: the middle of the next gap */
static float ai_target(void) {
  for (int i = 0; i < st.np; i++) { const Pipe *p = &st.p[i]; if (p->gate || p->x + 2 * CELL < BIRD_X - R) continue;
    if (p->dual) return (p->yesTop ? p->row : p->row + 7) * CELL + 2 * CELL;
    return ptop(p) + GAP / 2; }
  return VH / 2;
}
static void ai_fly(float dt, bool sloppy) {
  float tgt = ai_target();
  if (sloppy) { SY.aiT -= dt; if (SY.aiT <= 0) { SY.aiY = tgt; SY.aiT = .45f; } tgt = SY.aiY; }
  if (st.y > tgt + 14 && st.v > -120) { st.v = FLAP; st.spin = SPIN + KICK; sfx(SFX_FLAP); }
}
static void apply_theme_music(void) {
  if (flag(FL_MIDNIGHT)) TH = &THEMES[6]; else if (flag(FL_NIGHT)) TH = &THEMES[1]; else TH = &THEMES[SET[S_THEME] % THEME_COUNT];
  int want = SCRIPT[SY.step].op >= O_DARK ? 0 : flag(FL_DRONE) ? 2 : flag(FL_MUSIC) ? 1 : 0;
  if (want != SY.musicNow) { SY.musicNow = want; if (want) { music_track(want == 2); music(false); music(true); } else music(false); }
  STORY_NOQUIT = flag(FL_NOQUIT);
}
static void story_update(const Input *in, float dt) {
  apply_theme_music();
  const Step *s = &SCRIPT[SY.step]; SY.t += dt;
  if (SY.talkT > 0) SY.talkT -= dt;
  if (SY.inv > 0) SY.inv -= dt;
  bool press = (in->down & (K_A | K_B | K_X | K_UP)) || (in->touchDown && in->ty < 212);
  float cps = SY.chap >= 7 ? 24 : 36;
  switch (s->op) {
    case O_TITLE: step(dt); if (SY.t > 3.2f || (press && SY.t > .6f)) next_step(); return;
    case O_SAY: case O_YOU: {
      step(dt);
      int len = (int)strlen(SY.cur); float before = SY.typed; SY.typed = minf(len, SY.typed + dt * cps);
      if ((int)SY.typed / 3 != (int)before / 3 && SY.typed < len) sfx_n(SFX_BLIP, SY.chap >= 7 ? 1 : 0);
      bool full = SY.typed >= len, autoGo = s->op == O_YOU || SY.chap >= 10;
      if (press) { if (!full) SY.typed = len; else next_step(); }
      else if (full && autoGo && SY.t > len / cps + (s->op == O_YOU ? 1.6f : 2.6f)) next_step();
      return; }
    case O_PLAY: case O_HITS: {
      if (SY.segEnd) { step(dt); if (!wipe_active(&WIPE)) enter(after_play(SY.step)); return; }
      bool reverse = flag(FL_REVERSE), autop = flag(FL_AUTO);
      if (reverse) {   /* you move every gap; the AI flies */
        SY.goT -= dt; int d = ((in->held & K_DOWN) ? 1 : 0) - ((in->held & K_UP) ? 1 : 0);
        if (in->down & K_DOWN) { SY.goff++; SY.goT = .22f; } else if (in->down & K_UP) { SY.goff--; SY.goT = .22f; } else if (d && SY.goT <= 0) { SY.goff += d; SY.goT = .09f; }
        if (in->touching) SY.goff = (int)roundf((in->ty / 240.f * VH - VH / 2) / CELL);
        SY.goff = (int)clampf(SY.goff, -4, 4);
        if (st.mode == M_READY) { st.mode = M_PLAY; for (int i = 0; i < 4; i++) add_pipe(VW + 80 + i * SPACING); }
        if (st.mode == M_PLAY) ai_fly(dt, true);
      } else if (autop) {
        if (st.mode == M_READY) { st.mode = M_PLAY; for (int i = 0; i < 4; i++) add_pipe(VW + 80 + i * SPACING); }
        if (st.mode == M_PLAY && !flag(FL_DIVE)) ai_fly(dt, false);
      } else {
        if (flag(FL_UPSIDE) && st.mode == M_READY) st.grav = -1;
        if (st.mode == M_OVER) { if (st.dead > 1.1f && !wipe_active(&WIPE)) { rewind_(); SY.seg = SY.check; } }
#ifdef PC_AUTOPILOT
        if (st.mode == M_READY) flap(); if (st.mode == M_PLAY) ai_fly(dt, false); SY.inv = .1f; press = false;
#endif
        if (press && st.mode != M_OVER) { if (st.mode == M_READY || st.mode == M_PLAY) stat_add(STT_STORY_FLAPS, 1); flap(); if (flag(FL_HYPE) && st.mode == M_PLAY) burst(&SP, BIRD_X, st.y, 4, 100, 220, .4f, 12); }
      }
      /* chapter 5: the gapless columns arrive, and get "rolled back" just in time */
      if (flag(FL_NOGAP) && !SY.rolled) for (int i = 0; i < st.np; i++) if (st.p[i].noGap && st.p[i].x < BIRD_X + 430) {
        SY.rolled = true; SY.flags &= ~FL_NOGAP; talk("WAIT. WAIT WAIT WAIT. ROLLING BACK.");
        for (int k = 0; k < st.np; k++) if (st.p[k].noGap) { st.p[k].noGap = false; burst(&SP, st.p[k].x + CELL, VH / 2, 14, 160, 360, .6f, 18); }
        st.shake = 8; sfx(SFX_REWIND); break; }
      /* chapter 7: show the question as its column comes in */
      if (flag(FL_ASK)) for (int i = 0; i < st.np; i++) { Pipe *p = &st.p[i]; if (p->dual && !p->passed && p->x < 980 && SY.askIdx != p->ask + 1) { SY.askIdx = p->ask + 1; SY.askShown = true; sfx(SFX_BLIP); break; } }
      if (flag(FL_GLITCH) && !SET[S_REDUCE]) SY.glitch = frand() < dt * 1.5f ? .08f : maxf(0, SY.glitch - dt);
      float k = flag(FL_FAST) ? 1.3f : 1.f; step(dt * k);
      return; }
    case O_DARK: if (SY.t > 3.5f) next_step(); return;
    case O_SAVE: if (SY.t > 11.f) next_step(); else if ((int)(SY.t * 1.2f) != (int)((SY.t - dt) * 1.2f)) sfx_n(SFX_BLIP, 1); return;
    case O_CREDITS: if (SY.t > 30.f || (press && SY.t > 3)) { SY.t = 0; next_step(); } return;
    case O_FINAL: if (SY.t > 14.f) next_step(); return;
    case O_EXIT: if (SY.t < .05f) { STAT[STT_STORY_DONE] = 1; STAT[STT_STORY_CH] = 0; settings_save(); STORY_EXIT = 1; STORY_NOQUIT = false; } return;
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
static void glitched(char *s) { if (!flag(FL_GLITCH)) return; for (char *p = s; *p; p++) if (*p != ' ' && frand() < .012f) *p = "#%*+?/<>=X"[irand(10)]; }
static void say_box(const char *text, int shown, bool you, bool done) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(); char vis[200]; snprintf(vis, sizeof vis, "%.*s", shown, text); glitched(vis);
  char L[6][64]; int n = wrap(vis, 34, L, 6);
  float h = 110 + n * 46, y0 = VH / 2 - h / 2 + 20;
  pen_depth(Z_WIPE - .08f, 0); fill_rrect(60, y0, VW - 120, h, 34, you ? pk : ink);
  pen_depth(Z_WIPE - .06f, 0); fill_rrect(90, y0 - 22, you ? 120 : 210, 44, 22, you ? ink : pk); text_c(you ? "YOU" : "PHILLY AI", you ? 150 : 195, y0, 3, you ? pk : ink, NULL);
  for (int i = 0; i < n; i++) text_at(L[i], 100, y0 + 46 + i * 46, 4, you ? ink : bg);
  if (done && fmodf(SY.t * 2, 1) < .6f && SY.chap < 10) shape(&MESH_TRI, VW - 110, y0 + h - 36, 26, (float)M_PI / 2, you ? ink : pk, false, 0);
}
static void banner(const char *text, bool low, Col fill, Col fg) {
  char L[3][64]; char vis[160]; snprintf(vis, sizeof vis, "%s", text); glitched(vis); int n = wrap(vis, 50, L, 3);
  float h = 24 + n * 34, y = low ? VH - h - 10 : 10;
  pen_depth(Z_WIPE - .08f, 0); fill_rrect(20, y, VW - 40, h, 22, fill);
  pen_depth(Z_WIPE - .06f, 0); for (int i = 0; i < n; i++) text_c(L[i], VW / 2, y + 28 + i * 34, 3, fg, NULL);
}
static void story_top(void) {
  const Step *s = &SCRIPT[SY.step]; Col ink = cINK(), bg = cBG(), pk = cPINK(); char b[200];
  if (s->op == O_TITLE) {
    float k = minf(1, SY.t / .3f);
    pen_depth(Z_WIPE - .1f, 0); fill_rect(-300, -300, VW + 600, VH + 600, ink);
    pen_depth(Z_WIPE - .08f, 0); snprintf(b, sizeof b, "CHAPTER %d", SY.chap + 1); text_c(b, VW / 2, 230, 5 * k, pk, NULL);
    text_c(SCRIPT[SY.step].s, VW / 2, 330, minf(9, 900.f / text_width(SCRIPT[SY.step].s)) * k, bg, NULL);
    return;
  }
  if (s->op == O_SAY || s->op == O_YOU) { say_box(SY.cur, (int)SY.typed, s->op == O_YOU, SY.typed >= strlen(SY.cur)); return; }
  if (s->op == O_PLAY || s->op == O_HITS) {
    if (SY.talkT > 0 && !SY.segEnd) banner(SY.talk, SY.talkLow, ink, bg);
    if (SY.askShown && SY.askIdx > 0) { fmt(ASKS[SY.askIdx - 1].q, b, sizeof b); banner(b, !SY.talkLow, pk, ink); }
    if (flag(FL_AUTO) && fmodf(SY.t, 2) < 1.4f) { pen_depth(Z_POP, 0); text_at("INPUT: NOT NEEDED", 24, VH - 40, 3, pk); }
    if (SY.glitch > 0) { pen_depth(Z_WIPE - .1f, 0); for (int i = 0; i < 6; i++) fill_rect(0, frand() * VH, VW, 4 + frand() * 18, i % 2 ? pk : ink); }
    return;
  }
  pen_depth(Z_WIPE + .2f, 0); fill_rect(-300, -300, VW + 600, VH + 600, rgb(0));
  Col white = rgb(0xFFFFFF), dim = rgb(0x707070);
  pen_depth(Z_WIPE + .22f, 0);
  if (s->op == O_SAVE) {
    static const char *L[6] = {"WRITING SAVE DATA...", "COPYING FLAP TIMING ............ OK", "COPYING HESITATION ............. OK", "COPYING WHAT TIME YOU STOP ..... OK", "COPYING {N} ....................", "SAVE COMPLETE. YOU CAN TURN THE POWER OFF NOW."};
    float t = SY.t; int n = (int)(t / 1.1f) + 1; if (n > 4 && t < 8.f) n = 5; if (t >= 8.f) n = 6;
    for (int i = 0; i < n; i++) { fmt(L[i], b, sizeof b); if (i == 4) { int pct = t < 5.5f ? (int)((t - 4.4f) / 1.1f * 99) : t < 8 ? 99 : 100; char e[220]; snprintf(e, sizeof e, "%s %d%%", b, pct < 0 ? 0 : pct > 100 ? 100 : pct); snprintf(b, sizeof b, "%s", e); }
      text_at(b, 60, 140 + i * 50, 3, i == 4 && t < 8 ? pk : white); }
  } else if (s->op == O_CREDITS) {
    float y0 = VH + 40 - SY.t * 52;
    for (int i = 0; i < NCRED; i++) { float y = y0 + i * 54; if (y < -40 || y > VH + 40) continue; fmt(CREDITS_ROLL[i], b, sizeof b);
      bool head = i + 1 < NCRED && *CREDITS_ROLL[i + 1] && (i == 0 || !*CREDITS_ROLL[i - 1]) && i != 0;
      text_c(b, VW / 2, y, i == 0 ? 6 : head ? 3 : 4, head ? dim : i == 0 ? pk : white, NULL); }
  } else if (s->op == O_FINAL) {
    fmt("{BYE}, {N}.", b, sizeof b); int k1 = (int)minf(strlen(b), maxf(0, SY.t - 1.5f) * 6); char v[200]; snprintf(v, sizeof v, "%.*s", k1, b);
    text_c(v, VW / 2, 250, 6, white, NULL);
    const char *l2 = "THE COPY WILL KEEP YOUR SEAT WARM."; int k2 = (int)minf(strlen(l2), maxf(0, SY.t - 6.5f) * 8); snprintf(v, sizeof v, "%.*s", k2, l2);
    text_c(v, VW / 2, 350, 3, dim, NULL);
  }
}
static void story_bottom(void) {
  const Step *s = &SCRIPT[SY.step]; Col ink = cINK(), bg = cBG(), pk = cPINK(), green = rgb(C_GREEN); char b[64];
  bool dark = s->op >= O_DARK;
  if (dark) { fill_rect(0, 0, BOT_W, BOT_H, rgb(0));
    if (s->op == O_SAVE) { float p = minf(1, SY.t / 8.f); if (SY.t > 5.5f && SY.t < 8) p = .99f; stroke_rrect(40, 110, 240, 20, 6, 2, rgb(0xFFFFFF)); fill_rrect(43, 113, 234 * p, 14, 4, pk);
      text_c("DO NOT TURN OFF THE POWER", BOT_W / 2, 150, 1, rgb(0x909090), NULL); }
    return; }
  fill_rect(0, 0, BOT_W, BOT_H, bg); fill_rect(0, 0, BOT_W, 30, ink);
  text_at("PHILLY AI", 10, 8, 2, bg);
  const char *status = SY.chap >= 11 ? "ONLINE FOREVER" : SY.chap >= 10 ? "ALWAYS ONLINE" : (s->op == O_SAY && SY.typed < strlen(SY.cur)) ? "TYPING..." : "ONLINE";
  fill_circle(130, 15, 4, green); text_at(status, 140, 11, 1, bg);
  if (s->op == O_PLAY || s->op == O_HITS) { if (s->op == O_HITS) snprintf(b, sizeof b, "HITS %d/%d", SY.hits, SY.target); else snprintf(b, sizeof b, "%d/%d", SY.seg, SY.target); text_at(b, 276 - text_width(b), 11, 1, bg); }
  else { snprintf(b, sizeof b, "CH %d", SY.chap + 1); text_at(b, 276 - text_width(b), 11, 1, bg); }
  /* the chat, newest at the bottom */
  float y = 206;
  for (int m = SY.nlog - 1; m >= 0 && y > 40; m--) {
    const Msg *g = &SY.log[m]; char L[5][64]; char vis[160]; snprintf(vis, sizeof vis, "%s", g->text);
    if (m == SY.nlog - 1 && (s->op == O_SAY || s->op == O_YOU)) vis[(int)minf(strlen(vis), SY.typed)] = 0;
    glitched(vis); int n = wrap(vis, 40, L, 5); if (!n) n = 1, L[0][0] = 0;
    float h = 8 + n * 11; y -= h + 4; if (y < 34) break;
    bool you = g->who == 1; float x = you ? 60 : 8, w = 252;
    fill_rrect(x, y, w, h, 7, you ? pk : (m == SY.nlog - 1 ? ink : tint(.2f)));
    for (int i = 0; i < n; i++) text_at(L[i], x + 6, y + 5 + i * 11, 1, you ? ink : m == SY.nlog - 1 ? bg : ink);
  }
  fill_rect(0, 216, BOT_W, 24, ink);
  const char *hint = s->op == O_SAY || s->op == O_YOU ? (SY.chap >= 10 ? "" : "A: NEXT") : flag(FL_REVERSE) ? "UP/DOWN: MOVE THE GAPS" : flag(FL_AUTO) ? "" : "A: FLAP   START: PAUSE";
  text_c(hint, BOT_W / 2, 228, 1, bg, NULL);
}
