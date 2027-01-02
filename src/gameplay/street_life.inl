// ============================================================================
//  11. STREET LIFE
//     The crowd: who is about at this hour, where they are going, what they
//     stop for, and what they make of the player. Pigeons and dogs. Traffic and
//     the police follow at the end.
// ============================================================================

// ---- what people say ---------------------------------------------------------
// One table for each situation. Life::speak picks a line nobody nearby is using and that has not been heard lately.
struct Lines {
  const char *const *v;
  int n;
};
#define SAY(name, ...)                                 \
  static const char *const name##_v[] = {__VA_ARGS__}; \
  static const Lines name{name##_v, (int)(sizeof name##_v / sizeof *name##_v)};

// the player on wheels
SAY(L_NEAR, "Watch it!", "Yo!", "Hey, I'm walkin' here!", "Whoa!", "Slow down!", "Sidewalk's for walkin'!", "You crazy?!", "Easy, hotshot!",
    "Where's the fire, kid?", "My knees can't take this.", "You got brakes on that thing?", "Learn to steer!", "I almost dropped my knish!", "Nice. Real nice.",
    "Your mother know you do this?")
SAY(L_BUMP, "Ow! What the--", "Are you KIDDING me?", "My coffee!", "Unbelievable!", "I'm calling the cops!", "Every. Single. Day.", "That was my good hip!",
    "You're paying for this suit!", "I just had this cleaned!", "Only in New York.", "I'll sue! My cousin's a lawyer!", "What am I, a speed bump?")
SAY(L_GASP, "Ohhh!", "Ooh, that hurt.", "You good?", "He's okay!", "Oof!", "Walk it off!", "Shake it off, kid!", "I felt that from here.",
    "That's gonna leave a mark.", "Put some ice on it!", "Somebody get him a bagel.", "And THAT is why I take the bus.")
SAY(L_CHEER, "YOOO!", "Did you see that?!", "That was crazy!", "Aw, sick!", "Get it!", "Do it again!", "Off the hook!", "Somebody film this kid!",
    "How is that even possible?", "Ten outta ten!", "My man!", "That's what I'm talkin' about!", "Bananas! Absolutely bananas!", "Kid's got rubber bones!",
    "Ma, you gotta see this!", "I'd pay to see that!", "Physics just quit!")
SAY(L_STUNT, "Did that thing just FLY?!", "He jumped it! He JUMPED it!", "Is this a movie?", "Where's the camera crew?", "Whoa-ho-ho!",
    "I gotta get my eyes checked.", "They do that every day here?", "Who gave him a license?!", "That's comin' outta the deposit!", "Look, up in the sky!")
SAY(L_WATCH, "This kid's pretty good.", "I used to skate. Then I got knees.", "Show us something!", "Do a kickflip!", "Is this gonna be on TV?",
    "My nephew does that. Not that good.", "Go big or go home!", "Keep it movin', kid!", "Five bucks says he falls.", "Ten says he doesn't.")
// cars and crashes
SAY(L_DODGE, "WHOA!", "Are you out of your MIND?!", "It's a SIDEWALK!", "Watch where you're goin'!", "Hey! HEY!", "You drive like my mother-in-law!",
    "The road's over THERE!", "Sweet mercy!", "Who taught you to drive?!", "I got a family!", "That's it, I'm movin' to Jersey!", "You nearly took my hat off!")
SAY(L_HORN, "Yeah, yeah, I hear ya!", "Honk at THIS!", "Lean on it, why don't ya!", "Hold your horses!", "I'm walkin' here!", "What, you got a baby in there?",
    "Go around!", "Relax, pal!")
SAY(L_CRASH, "Ooh, that's gonna cost him.", "Somebody call 911!", "Everybody okay?", "Did you see that?!", "And that's why I take the subway.",
    "There goes his insurance.", "That'll buff right out.", "He came outta nowhere!", "I saw the whole thing!", "Is that a hubcap?",
    "Alternate side parking, huh?", "Wait'll the wife hears about this.", "That was a nice car, too.")
SAY(L_LOOK, "What happened here?", "Give 'em some room, people!", "Anybody a doctor?", "I'm getting a picture of this.",
    "Nothin' to see here. Move over, I can't see.", "Oh, this is gonna be on the news.", "Is he breathing? He's breathing.", "Somebody get the guy some water!")
SAY(L_ROAD, "Come on, come on...", "Longest light in the city.", "Walk. Don't walk. Make up your mind.", "I could've been there by now.",
    "After you. No, after you.", "This light hates me.", "Is this thing even working?")
// guns, fists and trouble
SAY(L_GUN, "GUN!", "RUN!", "He's got a gun!", "Get down! GET DOWN!", "Oh no, oh no, oh no--", "Somebody call the cops!", "Not today! NOT TODAY!",
    "Get inside! Go!", "Move! Move! Move!", "I am NOT dying on a Tuesday!")
SAY(L_BOOM, "WHAT WAS THAT?!", "It's gonna blow!", "Everybody back!", "RUN! RUN!", "Holy smokes!", "My ears!", "Get away from the car!")
SAY(L_FIGHT, "Fight! Fight!", "Hey, break it up!", "Hit him with the left!", "Fuhgeddaboudit!", "I got five on the little guy!", "Take it to the Garden!",
    "Somebody do something! Not me.", "Ooooh, he felt that!", "Leave him alone!", "What is this, a hockey game?")
SAY(L_ANGRY, "You wanna go? Let's GO!", "Big mistake, pal!", "Oh, now you done it!", "You picked the wrong guy!", "I boxed amateur bouts, ya bum!",
    "C'mere! C'MERE!", "Nobody touches the hat!", "That all you got?!", "I grew up on Flatbush Avenue!", "Put 'em up!")
SAY(L_HURT, "Ow! What's your problem?!", "Oh, COME on!", "Why?!", "What'd I ever do to you?", "Somebody help!", "Take the wallet! Take it!",
    "You're nuts! NUTS!", "Leave me alone!", "I have a dentist appointment!", "Not the face!")
SAY(L_RISE, "Ooh, my back...", "Did anybody get the plate?", "I'm alright. I'm alright.", "What hit me?", "I'm gonna feel that tomorrow.", "Where's my shoe?",
    "I need to sit down.", "That's it. I'm movin' to Florida.", "Is this heaven? No... it's Midtown.", "Ow. Ow. Ow. Ow.")
SAY(L_JACKED, "HEY! THAT'S MY CAR!", "Get outta my car!", "Stop! THIEF!", "I still got payments on that!", "My sandwich is in there!",
    "You won't get far, it's outta gas!", "That's my BROTHER'S car!", "Bring that back! BRING IT BACK!", "I just had it washed!")
SAY(L_JACKBIKE, "HEY! THAT'S MY BIKE!", "Get offa my bike!", "Stop! THIEF!", "My lunch is on that!", "I only just got that!",
    "It pulls to the left! Serves you right!", "That's my BROTHER'S bike!", "Bring that back! BRING IT BACK!", "I locked it! I ALWAYS lock it!")
SAY(L_JACKBUS, "HEY! That's a city BUS!", "There's people on there!", "You need exact change, pal!", "You can't steal the CROSSTOWN!", "Fine! YOU drive it!",
    "I got a schedule to keep!", "Bring that back! BRING IT BACK!")
SAY(L_JACKTRUCK, "HEY! THAT'S MY TRUCK!", "I got deliveries in there!", "The boss is gonna KILL me!", "Stop! THIEF!", "There's a piano in there!",
    "Bring that back! BRING IT BACK!")
SAY(L_JACKCOP, "That's a POLICE car, genius!", "You are in SO much trouble!", "Officer needs assistance! And a ride!",
    "Bring back that car! My lunch is in it!", "Stop! That's city property!")
SAY(L_YANK, "Outta the car! OUT!", "Gimme my car back!", "Got ya, ya punk!", "This is MY seat!")
SAY(L_COPS, "Hello, 911? You're not gonna believe this.", "Yeah, police? Send everybody.", "Officer! OFFICER!", "Yes, I'll hold. I'll HOLD?!",
    "I need the cops, corner of right here!", "He's wearing... clothes. Regular clothes!", "Yes ma'am, I can describe him.",
    "They're putting me on hold again!")
SAY(L_AIMED, "Okay! Okay! Easy!", "Take it, take whatever you want!", "I got forty bucks and a transit card!",
    "Don't shoot! I'm a baseball fan, I've suffered enough!", "Be cool, man. Be cool.", "Hands are up! See? Up!")
SAY(L_FLEE, "AAAH!", "Help!", "Outta my way!", "Go, go, go!", "Taxi! TAXI!", "He's nuts!", "I'm too young! I'm fifty-three!", "Somebody stop him!", "Mommyyy!")
// daily life
SAY(L_PHONE, "I'm on the corner. No, the OTHER corner.", "Hello? You still there? ...Now?", "Buy low! Low! LOW!", "You're breaking up. No, the phone!",
    "I'm five minutes away. (I'm not.)", "Tell him I'm in a meeting.", "Ma. Ma. MA. I ate.", "So I says to him, I says...",
    "What do you mean the deal fell through?", "I got nights and weekends free!", "Who is this? No, who is THIS?", "Yeah, I'm in the city. It's loud.",
    "He sent it by fax. By FAX!", "No, you hang up.", "I paid three hundred for this phone.")
SAY(L_CHAT, "So he says to me, he says...", "Get outta here!", "No! He did NOT.", "Two bedrooms, eighteen hundred. Can you believe it?",
    "I'm tellin' ya, best slice in the city.", "You gotta see this show.", "She moved to HOBOKEN.", "That's what I said!",
    "It's not the heat, it's the humidity.", "Next year's their year. I can feel it.", "Rent-controlled! Since 1974!",
    "And then the pigeon took the WHOLE sandwich.", "I don't cook. I have menus.", "The seven train? Don't get me started.", "You call that a bagel?",
    "He's an actor. So, a waiter.")
SAY(L_TOURIST, "Excuse me, is this the Empire Tower?", "Everything is so TALL!", "Honey, get the billboard in!", "Which way is Times Square?",
    "Are we in Brooklyn?", "Say cheese!", "It smells... historic.", "Is that a real cowboy?", "The guidebook said nothing about this.",
    "Eleven dollars for a SANDWICH?", "Do we tip him?", "I think that man is famous.", "Look! Steam! From the street!", "One more picture. Just one more.")
SAY(L_BIZ, "Outta the way, I'm late.", "Move it, people!", "Sell. SELL!", "I need it yesterday.", "Lunch is for interns.", "Synergy. Remember that word.",
    "I bill by the minute, pal.", "The market's down again...")
SAY(L_WALK, "Smells like pretzels.", "Pigeons. Rats with wings.", "Where'd I park?", "Love this town.", "Eight million people and I step in gum.",
    "Is that a cloud? I don't trust it.", "Coffee first. Then the world.", "They're digging up the street AGAIN?", "I walked thirty blocks today. Thirty!",
    "Every shoe store has a going-out-of-business sale. For ten years.", "Best city in the world. Worst parking.", "Home team lost again.")
SAY(L_VEND, "Hot dogs! Get 'em while they're hot!", "Mustard, onions, the works!", "Pretzels here! Pretzels!", "Three dollars, my friend!",
    "Cold soda! Ice cold!", "Hey boss, you hungry?", "Best dog in the city! Ask anybody!", "Who's next? You? You!", "No sauerkraut? Who raised you?")
SAY(L_BUY, "One with everything.", "Extra mustard, chief.", "That's a hot dog.", "Three dollars? It was one-fifty!", "Mmm. Worth it.",
    "Hold the onions, I got a date.", "Keep the change.")
SAY(L_HAIL, "TAXI!", "Yo, taxi!", "Hey! Over here!", "He was empty! He was EMPTY!", "Midtown! I'm going to Midtown!", "Come on, light's on!",
    "Fifteen minutes. Fifteen!")
SAY(L_PAPER, "Huh. Page Seven is all lies.", "They blew it in the ninth.", "Says here it might rain.", "Seven letters... 'nuisance'...", "Rents are up. Shocker.",
    "Horoscope says stay home.")
SAY(L_PIC, "Say cheese!", "Smile! You're in New York!", "A little to the left!", "This is going in the album.", "Did you blink? You blinked.",
    "Twenty-four exposures, make it count.")
SAY(L_JOG, "On your left!", "Pace... is... good...", "Six more miles!", "Coming through!", "Why do I do this?")
SAY(L_DOG, "Good boy!", "He doesn't bite. Much.", "Come on, do your business.", "Leave the pigeon alone, Rocky.", "Heel! HEEL! ...Close enough.",
    "He's a rescue. So am I.")
SAY(L_RAIN, "Five bucks for this umbrella. Five!", "There goes my hair.", "Told ya it was gonna rain.", "Every cab's taken. Of course.",
    "I just HAD these shoes shined!", "Nice weather for ducks.")
SAY(L_NIGHT, "City that never sleeps. I'm tryin' to.", "You know a place that's open?", "One more, then home.", "I love this town at night.",
    "Which way's the after-party?", "Hold the last train!")
SAY(L_PARK, "You forget you're in the city.", "Smell that? Trees!", "Watch out for the horses.", "Leaves are turning.", "I'd live here if they let me.",
    "Did that squirrel just wink at me?")
SAY(L_BRIDGE, "Don't look down.", "What a view, huh?", "Halfway! I think.", "You can see Jersey from here. Sorry.", "It's windy up here!",
    "Get the skyline behind us!")
SAY(L_JERSEY, "We got parking here, y'know.", "That's the best view of the city. From HERE.", "City people...", "Right on red, buddy!",
    "Tomatoes are comin' in nice.", "Nobody pumps their own gas.", "Turnpike's a mess.")
SAY(L_DANCE, "Drop it!", "That's my JOINT!", "Turn it up!", "Ayyyy!", "Uh! Uh!", "Rock with it!", "Who brought the tape? RESPECT.")
SAY(L_STARE, "Can I help you?", "You want somethin'?", "Do I know you?", "What are you lookin' at?", "Personal space, pal.", "Nice shoes.",
    "I don't have any change.")
SAY(L_THANKS, "Thanks, bub.", "Watch your step.", "'Scuse me.", "Pardon.", "Comin' through.")
SAY(L_SPLASH, "He went IN!", "In the HUDSON?! Oh, buddy, no.", "Man overboard!", "You're gonna need shots for that.", "Hope he can swim!")
// what happens to them and theirs: see life/reactions.inl
SAY(L_DENT, "Look at that. LOOK at that.", "Eleven years, not a scratch.", "That's not coming out with a plunger.", "It's a lease. It's a LEASE!", "Oh, my baby...",
    "I waxed it. Yesterday I waxed it.", "That door used to open.", "My deductible is five hundred bucks!", "There's paint on it. That's not even MY paint.",
    "Okay. Okay. Deep breaths.", "My father-in-law is gonna love this.", "And the cup holder! Not the cup holder!")
SAY(L_ARGUE, "You were on my bumper since Canal Street!", "The light was yellow!", "It was red as a tomato, pal!", "You ever hear of a blinker?",
    "I was STOPPED! How do you hit a stopped car?", "So who taught you to park, a wrecking ball?", "Don't point at me. Don't you point at me.",
    "Insurance? What insurance? You got insurance?", "My six-year-old brakes better than that!", "You came outta nowhere!", "I came outta the LANE!",
    "Write it down. You got a pen? Who has a pen?", "I drive for a LIVING, pal!", "Forget it. You know what? Forget it.")
SAY(L_YOUDID, "You see this? YOU did this!", "What are you, blind?", "I got a witness! Who's a witness?", "That's twelve hundred bucks, easy!",
    "Put the thing in REVERSE, that's how you leave!", "You got a license or just a dream?", "Say you're sorry. Say it to the CAR.", "The brake's the wide one, genius!",
    "I got one word for you: insurance.", "Is this funny? Am I laughing?", "There's eleven lanes of avenue. You took MINE.", "I was on my way to a christening!")
SAY(L_MYCAR, "That's MY car!", "Hey! HEY! That one's mine!", "No no no no no. Not the car.", "I was gone five minutes!", "I finally found a spot, and THIS?",
    "Forty minutes I circled for that spot!", "I can see it from here. I can see it from HERE.", "Tell me that's not my car.", "I just went in for a coffee!",
    "I still have time on the meter!", "Who does that to a parked car?!", "It was STANDING there!")
SAY(L_HELP, "Easy, easy. I got you.", "How many fingers? No, don't count the thumb.", "Take your time. Nobody's going anywhere.", "I took a class once. At the Y.",
    "Don't move. Okay, move a little.", "You know what day it is? Me neither.", "Look at me. You're doing great.", "Up we go. On three.",
    "Lean on me, pal. I'm not proud.", "You got somebody we can call?", "Breathe. In, out, like that.", "Nice and slow. It's not a race.")
SAY(L_FETCHHELP, "Somebody get a doctor! Anybody!", "We need help over here!", "You with the phone! Call an ambulance!", "Is there a nurse? A dentist? Anybody?",
    "Stay with me, buddy. Stay with me.", "Don't just stand there, get help!", "Out cold! Gimme some room here!", "Hey! Over here! HELP!",
    "Come on, pal. Come on.", "Where's an ambulance when you need one?")
SAY(L_HELPED, "You're a good egg.", "I'm okay. I think I'm okay.", "Didn't think anybody'd stop. In THIS town?", "Thanks, pal. I owe you a coffee.",
    "Is my hat on straight?", "Nothing broken but my pride.", "God bless you, mister.", "Was that a bus? It felt like a bus.", "I can stand. See? Standing.",
    "Tell my wife I was brave.", "You got a kind face. For a New Yorker.")
SAY(L_CART, "Hey! HEY! The cart!", "You break it, you bought fifty hot dogs!", "Watch the umbrella!", "What are you, crazy? There's boiling water in here!",
    "That's a licensed vehicle! It got a NUMBER!", "I got mustard on my shoes!", "Do I come to YOUR job and hit it?", "Back off the buns!",
    "This cart was my uncle's!", "You want relish with that?!")
SAY(L_CARTGONE, "Nineteen years! Nineteen years on this corner!", "My onions... look at my onions.", "Two hundred franks. On the ground.",
    "Who's gonna eat that? Okay, the pigeons.", "I had the good spot. I had THE spot.", "The permit alone cost more than the cart!", "The umbrella. They got the umbrella.",
    "That's it. I'm opening a laundromat.", "My wife said: 'Sell flowers.'", "I just filled the propane!", "The pretzels never hurt nobody.")
SAY(L_PULL, "He hates those things.", "Easy, Duke! It's a kid on a plank!", "Sit. Sit! Why do I bother.", "Slow down, you're upsetting the dog!", "He thinks it's a squirrel.",
    "My shoulder! Rocky, my SHOULDER!", "Forty bucks of obedience school. Forty!", "She's never like this. She's always like this.", "It's the wheels. He's got a thing about wheels.",
    "Don't look at him! He takes it personal!")
#undef SAY
// ---- where people walk -------------------------------------------------------
// Straight stretches of pavement, crosswalks, park paths, the bridge's walkways and the plaza, joined at nodes. Every link exists twice, once for each
// direction. Built once from the map; what stands in the way is seen by the walkers themselves.
struct WalkNet {
  enum Kind { SIDE, CROSS, PATH, DRIVE, PLAZA, DECK, PIER, TOWN };  // DRIVE: the park loop, shared with joggers. DECK: the bridge
  struct Link {
    int a = 0, b = 0, rev = 0;
    vec3 p, d;
    float len = 0, lo = -1, hi = 1;
    int kind = SIDE, nd = -1, ph = 0;
  };  // lo..hi: room to either side, right positive. nd, ph: the signal and the traffic a crosswalk waits for, nd -1 without one
  struct Node {
    vec3 p;
    std::vector<int> out;
  };
  std::vector<Node> node;
  std::vector<Link> link;
  static constexpr float CELL = 40;
  static const int CX = 100 + NJ_EXTENSION / 40, CZ = 66 + (NORTH_EXTENSION + SOUTH_EXTENSION) / 40;
  std::vector<std::vector<int>> cell;
  struct Corner {
    int n;
    const Poly *pad;
    int id;
  };
  std::vector<Corner> corner;
  std::deque<Poly> own;

  static vec3 side(vec3 d) { return {-d.z, 0, d.x}; }  // right hand of a heading
  int add(vec3 p) {
    node.push_back({p, {}});
    return (int)node.size() - 1;
  }
  int join(int a, int b, int kind, float lo, float hi);
  int split(int i, vec3 q);
  int nearest(vec3 p, float maxD, int skip = 0) const;
  void tie(int n, float maxD, int kind, int skip);
  std::vector<int> strip(std::vector<vec3> p, int kind, float lo, float hi, bool closed = false);
  void loop(const Poly &pad, float in, float walk, float y, int id, int kind, const std::function<bool(vec3, vec3)> &skip = nullptr);
  static bool inside(const Poly &p, float x, float z);
  void crossings();
  void aroundStairs();
  static int cellOf(vec3 p) {
    int a = std::max(0, std::min(CX - 1, (int)((p.x - MAP_X0) / CELL))), b = std::max(0, std::min(CZ - 1, (int)((p.z - MAP_Z0) / CELL)));
    return b * CX + a;
  }
  void build();
  template <class F>
  void near(vec3 p, float r, F &&fn) const {
    int a0 = (int)((p.x - r - MAP_X0) / CELL), a1 = (int)((p.x + r - MAP_X0) / CELL), b0 = (int)((p.z - r - MAP_Z0) / CELL),
        b1 = (int)((p.z + r - MAP_Z0) / CELL);
    for (int b = std::max(0, b0); b <= std::min(CZ - 1, b1); b++)
      for (int a = std::max(0, a0); a <= std::min(CX - 1, a1); a++)
        for (int i : cell[b * CX + a]) fn(i);
  }
  int find(vec3 p, float r, float *s = nullptr) const;
};
// ---- gestures, and the things people carry -----------------------------------
// All of it works from the snapshot: NpcS::hold says what the free hand is busy with, NpcS::phone how far into it, NpcS::kit what comes along.
enum Hold {
  HD_NONE,
  HD_CALL,
  HD_TEXT,
  HD_BOOTH,
  HD_PAPER,
  HD_SMOKE,
  HD_CAMERA,
  HD_EAT,
  HD_MAP,
  HD_HAIL,
  HD_NOD,
  HD_DANCE,
  HD_DIVE,
  HD_TONGS,
  HD_POINT,
  HD_FOLD,
  HD_LIMP,
  HD_ROD,
  HD_CHESS,
  HD_CRUMBS,
  HD_STRETCH,
  HD_TAICHI,
  HD_KNEEL,
  HD_BOX,
  HD_SAX,
  HD_BUCKET,
  HD_DENT,
  HD_WHAT,
  HD_HEAD,
  HD_FIST,
  HD_STEADY,
  HD_TUG,
  HD_BOARD,
  HD_DECK,
  HD_GOLF
};                                                                       // DIVE: rolling out of the way, NpcS::a seconds into it. DANCE: b which dance
enum KitBits { KT_UMBRELLA = 1, KT_DOG = 2, KT_PRAM = 4, KT_LEFT = 8 };  // LEFT: the right hand is loaded, so gestures use the left

// Everybody drawn lately, so that a snapshot can name its clothes even after its owner is gone.
struct Wardrobe {
  static const int N = 4096;
  std::vector<Look> l = std::vector<Look>(N);
  std::vector<float> worn = std::vector<float>(N, -100.f);
  int at = 0;
  int put(const Look &k) {
    for (int i = 0; i < N; i++) {
      at = (at + 1) % N;
      if (gTime - worn[at] > 30 || gTime < worn[at]) break;
    }
    l[at] = k;
    worn[at] = gTime;
    return at;
  }
  const Look &operator[](int i) const { return l[i & (N - 1)]; }
};  // worn: when somebody last had it on, so that a replay finds it
SHARED Wardrobe gWardrobe;

static vec3 petCoat(int id) {
  static const unsigned c[] = {0x8a5c34, 0x2a2420, 0xb09468, 0xc8bca8, 0x5a4030, 0xa8743c};
  return rgb(c[(unsigned)id % 6]);
}
static float petSize(int id) {
  static const float s[] = {1.f, .92f, .55f, .62f, 1.12f, .5f};
  return s[(unsigned)id * 7 % 6];
}

#include "life/poses.inl"

static Skel personSkel(const NpcS &n, const Look &L, const Snap &s) {
  if (n.pose == PK_SKATE) return riderSkel(n, L, s);
  if (n.hold == HD_DIVE) return clipSkel(n.p, n.yaw, CL_ROLL, n.a, L);
  if (n.pose == PK_SIT && n.a < .98f) {
    vec3 f = yawDir(n.yaw), g = n.p + f * ((n.b < 0 ? -.55f : .55f) * (1 - n.a));
    g.y = std::max(W.ground(g.x, g.z, n.p.y + .05f).y, n.p.y - .52f);
    return blendSkel(walkSkel(g, n.yaw, n.phase, 0, 0, 0, false, L, n.id, {s.t}), walkSkel(n.p, n.yaw, n.phase, 0, 0, 0, true, L, n.id, {s.t}), smooth(0, 1, n.a));
  }
  Skel k = npcSkel(n, L, s);
  if (n.pose == PK_SIT)
    for (int h : {(int)J_HIPL, (int)J_HIPR})
      if (float g = W.ground(k.j[h + 2].x, k.j[h + 2].z, n.p.y).y + .085f - k.j[h + 2].y; g > .005f && g < .5f) {
        for (int q : {h + 2, (int)(h == J_HIPL ? J_TOEL : J_TOER), (int)(h == J_HIPL ? J_SOL : J_SOR)}) k.j[q].y += g;
        k.j[h + 1] = ik2(k.j[h], k.j[h + 2], THIGH * L.scale, SHIN * L.scale, yawDir(n.yaw) + vec3{0, .3f, 0});
      }  // feet up on a step
  if (n.pose == PK_RAGDOLL || n.pose == PK_FALLEN || n.pose == PK_COWER || n.pose == PK_PUNCH || n.pose == PK_HANDSUP || n.pose == PK_AIM) return k;
  const vec3 F = yawDir(n.yaw), U{0, 1, 0}, Rt{-F.z, 0, F.x};
  vec3 *j = k.j;
  const float sc = L.scale, t0 = s.t;
  const int id = n.id;
  const bool left = n.kit & KT_LEFT;
  const float S0 = left ? -1.f : 1.f;
  auto reach = [&](int q, vec3 h, float w, vec3 pole, vec3 palm) {
    int a = q ? J_SHR : J_SHL;
    vec3 e = lerp(j[a + 2], h, w);
    j[a + 1] = ik2(j[a], e, UARM * sc, FARM * sc, pole);
    j[a + 2] = e;
    int pm = q ? J_PMR : J_PML;
    j[pm] = lerp(j[pm] - j[a + 2] + e, e + palm, w);
  };
  const int fr = left ? 0 : 1;
  vec3 lk = norm(j[J_LOOK] - j[J_HEAD]);
  if (fabsf(n.gaze) > .01f) lk = qrot(qaxis(U, -n.gaze), lk);
  const vec3 ch = j[J_CHEST], hd = j[J_HEAD];
  float w = smooth(0, 1, n.phone);
  const vec3 out = Rt * S0;
  if (w > .01f) switch (n.hold) {
      case HD_CALL:
      case HD_BOOTH:
        reach(fr, hd + out * .115f + F * .045f - U * .075f, w, out * .25f - U + F * .85f, out * -.075f);  // the elbow hangs in front, the forearm goes up to the ear
        break;
      case HD_TEXT:
        reach(fr, ch + F * .25f - U * .05f + out * .05f, w, out * .5f - U, U * -.075f);
        lk = lerp(lk, norm(F * .75f - U * .7f), w);
        break;
      case HD_SMOKE: {
        float u = fmodf(t0 * .16f + id * .37f, 1.f), up = smooth(0, .12f, u) * smooth(.38f, .26f, u);
        reach(fr, lerp(j[left ? J_HIPL : J_HIPR] + out * .16f + F * .10f - U * .02f, hd + F * .125f + out * .02f - U * .085f, up), w, out - U * .8f, F * -.07f);
        break;
      }
      case HD_EAT: {
        float u = fmodf(t0 * .30f + id * .61f, 1.f), up = smooth(0, .18f, u) * smooth(.45f, .32f, u);
        reach(fr, lerp(ch + F * .24f + out * .08f - U * .14f, hd + F * .135f - U * .08f, up), w, out * .6f - U, F * -.05f + U * -.05f);
        break;
      }
      case HD_CAMERA:
      case HD_PAPER:
      case HD_MAP: {
        bool cam = n.hold == HD_CAMERA;
        vec3 c = cam ? hd + F * .175f - U * .02f : ch + F * .34f + U * (n.pose == PK_SIT ? .02f : .06f);
        float g = cam ? .055f : .25f;
        for (int q = 0; q < 2; q++) {
          if (!q && L.hold) continue;
          if (q && left) continue;
          float z = q ? 1.f : -1.f;
          reach(q, c + Rt * (z * g), w, Rt * z * .8f - U, cam ? Rt * (z * -.06f) : Rt * (z * -.03f) + U * .07f);
        }
        if (!cam) lk = lerp(lk, norm(F * .8f - U * .45f), w * .9f);
        break;
      }
      case HD_HAIL:
        reach(fr, j[fr ? J_SHR : J_SHL] + U * (.46f + .03f * sinf(t0 * 5 + id)) + F * .20f + out * .06f, w, out + F * .2f, F * .07f);
        break;
      case HD_POINT:
        reach(fr, j[fr ? J_SHR : J_SHL] + yawDir(n.yaw + n.gaze) * .52f + U * .10f, w, out - U * .4f, U * -.07f);
        break;
      case HD_FOLD:
        if (!left) reach(1, ch - Rt * .115f + F * .185f - U * .145f, w, Rt * .7f - U, F * -.07f);
        reach(0, ch + Rt * .085f + F * .165f - U * .205f, w, Rt * -.7f - U, F * -.07f);
        break;
      case HD_TONGS: {
        float a = t0 * 1.4f + id;
        for (int q = 0; q < 2; q++) {
          float z = q ? 1.f : -1.f;
          reach(q, ch + F * (.36f + .05f * sinf(a * (q ? 1.f : .7f))) + Rt * (z * .15f + .06f * sinf(a * .6f)) - U * (.26f - .03f * sinf(a * 2.1f)), w,
                Rt * z * .8f - U, U * -.07f);
        }
        lk = lerp(lk, norm(F * .8f - U * .5f), w * .5f * (1 + sinf(a * .3f)));
        break;
      }
      case HD_LIMP: {
        float d = .5f + .5f * sinf(n.phase);
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR})
          j[q] += (F * .10f - U * (.05f + .03f * d) + out * .03f) * w;
        reach(fr, j[left ? J_HIPL : J_HIPR] + out * .11f + F * .06f + U * .06f, w, out - F * .4f, out * -.07f);
        lk = norm(lk - U * .35f);
        break;
      }
      case HD_NOD: {
        float t = t0 * TAU * 1.5f, nod = .5f + .5f * cosf(t), sw = sinf(t * .5f) * .022f;
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR}) j[q] += Rt * (sw * w);
        lk = norm(lk - U * (.25f * nod * w));
        j[J_HEAD] += (F * .018f - U * .010f) * (nod * w);
        break;
      }
      case HD_DANCE: {  // two-step on the beat, arms by style
        float t = t0 * TAU * 1.5f * .5f, b = sinf(t), dip = fabsf(cosf(t));
        int kind = (int)(n.b + .5f);
        vec3 mv = Rt * (.085f * b * w) - U * (.06f * dip * w);
        for (int q : {J_PELVIS, J_HIPL, J_HIPR}) j[q] += mv;
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR}) j[q] += mv * 1.25f + F * (.03f * sinf(t * 2) * w);
        for (int q = 0; q < 2; q++) {
          int h = q ? J_HIPR : J_HIPL, an = h + 2;
          float z = q ? 1.f : -1.f, lift = std::max(0.f, z * -b) * .10f * w;
          vec3 d = Rt * (z * .05f * w) + F * (.10f * z * b * w) + U * lift;
          j[an] += d;
          j[q ? J_TOER : J_TOEL] += d;
          j[q ? J_SOR : J_SOL] += d;
          j[h + 1] = ik2(j[h], j[an], THIGH * sc, SHIN * sc, F + Rt * (z * .35f));
        }
        for (int q = 0; q < (left ? 1 : 2); q++) {
          float z = q ? 1.f : -1.f, a = t * 2 + (q ? 0 : PI);
          vec3 sh = j[q ? J_SHR : J_SHL], h = kind == 0   ? sh + F * (.30f + .08f * sinf(a)) + U * (-.10f + .16f * cosf(a)) + Rt * (z * .08f)
                                              : kind == 1 ? sh + U * (.36f + .10f * sinf(a)) + Rt * (z * .20f) + F * .10f
                                                          : sh + Rt * (z * (.40f + .06f * b)) + U * (.10f * sinf(t + z)) + F * (.12f * b * z);
          reach(q, h, w, Rt * z - U * (kind == 1 ? -.2f : .6f), U * -.06f);
        }
        break;
      }
      default:
        break;
    }
  if (n.talk > .05f && n.hold != HD_PAPER && n.hold != HD_CAMERA) {
    float t = t0 * 2.3f + id;
    for (int q = 0; q < 2; q++) {
      if ((q == fr && w > .3f) || (!q && L.hold) || (q && left)) continue;
      float z = q ? 1.f : -1.f, e = n.talk * smooth(-.2f, .5f, sinf(t * (q ? 1.f : .8f) + (q ? 0 : 2)));
      int a = q ? J_SHR : J_SHL;
      reach(q, j[a] + F * (.30f + .05f * sinf(t * 2.1f)) + U * (-.20f + .10f * sinf(t * 1.7f + q)) - Rt * (z * .04f), e * .9f, Rt * z * .6f - U, U * .07f);
    }
    lk = norm(lk + U * (.09f * n.talk * sinf(t * 2.7f)));
  }
  if (n.clap > .02f && n.cheer < .3f && !left && !L.hold) {
    float e = smooth(0, .3f, n.clap), g = .03f + .08f * fabsf(sinf(t0 * 13 + id * 2));
    vec3 c = ch + F * .32f + U * .02f;
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      reach(q, c + Rt * (z * g), e, Rt * (z * .8f) - U, Rt * (z * -.07f));
    }
  }
  if (n.cheer > .04f && n.react < .5f && w < .5f) {
    float e = smooth(0, .3f, n.cheer), t = t0 * 9 + id * 1.9f;
    int kind = id % 3;
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      if ((kind == 1 && !q) || (q && left) || (!q && L.hold)) continue;
      vec3 h = kind == 2 ? hd + U * .10f + Rt * (z * .13f) - F * .02f
                         : j[q ? J_SHR : J_SHL] + U * (.40f + .11f * sinf(t + q * kind * 2.f)) + Rt * (z * .13f) + F * .12f;
      reach(q, h, e, Rt * z + F * .3f - U * (kind == 2 ? -.3f : .4f), F * .06f);
    }
  }  // both arms up, one fist pumping, or hands on the head in disbelief
  if (n.kit & KT_PRAM)
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      reach(q, n.p + F * .46f + U * 1.0f + Rt * (z * .17f), 1, Rt * z * .6f - U, U * -.075f);
    }
  else if (n.kit & KT_UMBRELLA)
    reach(fr, ch + F * .20f + out * .13f - U * .06f, 1, out * .6f - U, out * -.08f);
  if ((n.kit & KT_DOG) && !(n.kit & KT_UMBRELLA && left)) {
    vec3 d = norm(n.pet - n.p);
    reach(0, j[J_HIPL] - Rt * .12f + d * .16f + U * .05f, 1, -F - U * .4f - Rt * .4f, Rt * .07f);
  }
  scenePose(n, L, s, k, lk);
  j[J_LOOK] = j[J_HEAD] + norm(lk) * (.2f * sc);
  return k;
}

static void dog(MB &b, const NpcS &n, bool fine) {
  const int id = n.id;
  const float s = petSize(id), ph = n.petPh;
  const vec3 c = petCoat(id), dk = c * .7f;
  const bool small = s < .7f;
  b.X = mAt(n.pet, n.petYaw) * mQuat({0, 0, 0, 1});
  for (int k = 0; k < 12; k++) b.X.m[k] *= s;
  auto G = [&](float x, float y, float h, float w, vec3 col) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, col, M_CLOTH, .9f}; };
  const int seg = fine ? 9 : 5;
  float bob = .008f * sinf(ph * 2), nod = .02f * sinf(ph);
  Ring body[] = {G(-.33f, .46f + bob, .03f, .04f, dk),  G(-.29f, .455f + bob, .085f, .075f, c), G(-.10f, .45f + bob, .09f, .085f, c),
                 G(.12f, .445f - bob, .115f, .095f, c), G(.26f, .475f - bob, .095f, .080f, c),  G(.36f, .56f - bob + nod * .4f, .070f, .055f, c)};
  b.loft(body, 6, seg);
  float hy = .64f - bob + nod;
  Ring head[] = {G(.34f, hy, .05f, .05f, c), G(.40f, hy + .01f, .072f, .064f, c), G(.47f, hy, .062f, .055f, c),
                 G(.51f, hy - .025f, .036f, .036f, small ? c : dk), G(.60f, hy - .035f, .028f, .028f, dk)};
  b.loft(head, 5, seg);
  if (fine) {
    b.st = S(0x141210, M_PLAIN, .3f);
    b.ball({.61f, hy - .02f, 0}, {.014f, .012f, .014f}, 6, 4);
    for (float z : {-.036f, .036f}) b.ball({.485f, hy + .03f, z}, {.009f, .009f, .007f}, 5, 4);
  }
  for (float z : {-1.f, 1.f}) {
    b.st = S(dk, M_CLOTH, .9f);
    vec3 r{.39f, hy + .06f, z * .045f};
    if (id & 1)
      b.quad(r, r + vec3{.05f, 0, z * .012f}, r + vec3{.035f, -.10f, z * .035f}, r + vec3{-.01f, -.08f, z * .03f});
    else
      b.cyl(r - vec3{0, .02f, 0}, r + vec3{-.012f, .075f, z * .012f}, .024f, .003f, 4, false);
  }
  for (int q = 0; q < 4; q++) {
    bool front = q < 2;
    float z = q & 1 ? .055f : -.055f, a = ph + (q == 0 || q == 3 ? 0 : PI), x = front ? .23f : -.24f, sw = sinf(a) * .11f, up = std::max(0.f, cosf(a)) * .05f;
    b.st = S(c * .92f, M_CLOTH, .9f);
    vec3 h{x, .42f, z}, f{x + sw, .02f + up, z}, k{x + sw * .5f + (front ? .015f : -.045f), .22f + up * .5f, z};
    b.cyl(h, k, .042f, .026f, fine ? 6 : 4, false);
    b.cyl(k, f, .026f, .018f, fine ? 6 : 4, false);
    if (fine) b.box(f + vec3{.012f, -.005f, 0}, {.028f, .014f, .019f});
  }
  b.st = S(c, M_CLOTH, .9f);
  float wag = sinf(ph * .9f + n.phase * 3) * .06f;
  b.cyl({-.32f, .49f, 0}, {-.46f, .60f, wag}, .022f, .010f, 5, false);
  b.st = S(0xa02a20, M_CLOTH, .6f);
  b.cyl({.315f, .53f, 0}, {.345f, .57f, 0}, .078f, .072f, 8, false);
  b.X = mat4();
}
static void leash(MB &b, vec3 a, vec3 c) {
  b.st = S(0x7a2420, M_CLOTH, .7f);
  vec3 p = a;
  const float L = len(c - a), sag = std::max(0.f, 1.35f - L) * .3f + .03f;
  for (int i = 1; i <= 5; i++) {
    float t = i / 5.f;
    vec3 q = lerp(a, c, t) - vec3{0, sag * 4 * t * (1 - t), 0};
    b.cyl(p, q, .006f, .006f, 3, false);
    p = q;
  }
}

// What n has in his hands. k is his skeleton after personSkel.
static void carry(MB &b, const NpcS &n, const Look &L, const Skel &k, const Snap &s, bool fine) {
  const vec3 F = yawDir(n.yaw), U{0, 1, 0}, Rt{-F.z, 0, F.x}, *j = k.j;
  const bool left = n.kit & KT_LEFT;
  const int ha = left ? J_HAL : J_HAR;
  const float S0 = left ? -1.f : 1.f;
  const bool up = n.pose == PK_NONE || n.pose == PK_SIT;
  if (n.phone > .5f && up) switch (n.hold) {
      case HD_CALL:
      case HD_BOOTH: {
        vec3 h = j[ha], fc = Rt * -S0, d = norm(U * .95f - F * .30f);
        mat4 X = b.X;
        b.X = mTrans(h + d * .05f + fc * .035f) * mQuat(qbasis(d, fc));
        if (n.hold == HD_BOOTH) {
          b.st = S(0x101112, M_RUBBER, .5f);
          b.cyl({-.10f, 0, 0}, {.10f, 0, 0}, .014f, .014f, 6);
          for (float x : {-.10f, .10f}) b.cyl({x, 0, 0}, {x, .028f, 0}, .030f, .030f, 8);
          b.X = X;
          vec3 a = h - d * .05f, c = n.p + F * .52f + U * 1.30f;
          b.st = S(0x9aa0a4, M_METAL, .35f, 0, .8f);
          vec3 p = a;
          for (int i = 1; i <= 5; i++) {
            float t = i / 5.f;
            vec3 q = lerp(a, c, t) - U * (.30f * 4 * t * (1 - t) * .5f);
            b.cyl(p, q, .007f, .007f, 4, false);
            p = q;
          }
        } else {
          b.st = S(0x9aa2ac, M_METAL, .35f, 0, .5f);
          b.box({0, 0, 0}, {.048f, .009f, .022f});
          b.X = X;
        }
        break;
      }
      case HD_TEXT: {
        vec3 c = j[ha] + F * .05f + U * .035f, d = norm(U * .75f + F * .65f), f = norm(U * .65f - F * .75f);
        mat4 X = b.X;
        b.X = mTrans(c) * mQuat(qbasis(d, f));
        b.st = S(0x5a6474, M_METAL, .35f, 0, .5f);
        b.box({0, 0, 0}, {.048f, .009f, .022f});
        b.st = S(0x8fd0f0, M_GLOW, .4f, .05f);
        b.box({.020f, .0098f, 0}, {.018f, .001f, .015f});
        b.X = X;
        break;
      }
      case HD_SMOKE: {
        vec3 c = j[ha] + F * .07f + U * .02f;
        b.st = S(0xf0ece2, M_PLAIN, .7f);
        b.cyl(c, c + F * .05f, .0042f, .0042f, 4);
        b.st = S(0xff6a20, M_GLOW, .5f, 1.2f);
        b.cyl(c + F * .05f, c + F * .056f, .0045f, .004f, 4);
        break;
      }
      case HD_EAT: {
        vec3 c = j[ha] + F * .05f + U * .045f;
        b.st = S(0xc8904c, M_PLAIN, .8f);
        for (float z : {-.018f, .018f}) b.cyl(c - Rt * .065f + F * z, c + Rt * .065f + F * z, .020f, .020f, 6);
        b.st = S(0x9a3a20, M_PLAIN, .4f);
        b.cyl(c - Rt * .080f + U * .014f, c + Rt * .080f + U * .014f, .015f, .015f, 6);
        b.st = S(0xe0b020, M_PLAIN, .4f);
        b.cyl(c - Rt * .060f + U * .029f, c + Rt * .060f + U * .029f, .004f, .004f, 4);
        break;
      }
      case HD_CAMERA: {
        vec3 c = left ? j[J_HAL] + Rt * .055f : (j[J_HAL] + j[J_HAR]) * .5f;
        c = lerp(c, j[J_HEAD] + F * .17f, .6f);
        mat4 X = b.X;
        b.X = mTrans(c) * mQuat(qbasis(F, U));
        b.st = S(0x202226, M_PLAIN, .4f);
        b.box({0, 0, 0}, {.030f, .040f, .065f});
        b.st = S(0xb8bcc0, M_METAL, .3f, 0, .7f);
        b.cyl({.03f, 0, 0}, {.065f, 0, 0}, .028f, .026f, 8);
        float u = fmodf(s.t * .29f + n.id * .43f, 1.f);
        if (u < .02f) {
          b.st = S(0xffffff, M_GLOW, .5f, 9);
          b.box({.034f, .032f, .04f}, {.006f, .02f, .03f});
        }
        b.X = X;
        break;
      }
      case HD_PAPER:
      case HD_MAP: {
        bool map = n.hold == HD_MAP;
        vec3 a = j[J_HAL], c = j[J_HAR];
        if (len(c - a) < .3f) {
          a = lerp(a, c, .5f) - Rt * .24f;
          c = a + Rt * .48f;
        }
        vec3 m = (a + c) * .5f + F * .07f, u = norm(U * .9f + F * .40f) * (map ? .20f : .29f), lo = u * -.62f;
        a += u * .1f;
        c += u * .1f;
        m += u * .1f;
        for (int q = 0; q < 2; q++) {
          vec3 e = q ? c + Rt * .07f : a - Rt * .07f;
          b.st = S(map ? 0xd8dcb0 : 0xd6d0c0, M_PLAIN, .9f);
          if (q)
            b.quad(m + lo, e + lo, e + u, m + u);
          else
            b.quad(e + lo, m + lo, m + u, e + u);
          if (fine) {
            vec3 nn = norm(cross(q ? e - m : m - e, u));
            b.st = S(map ? 0x5a9a6a : 0x5a5850, M_PLAIN, .9f);
            for (float sd : {-1.f, 1.f})
              for (int i = 0; i < 6; i++) {
                float v0 = -.52f + i * .235f, x0 = .10f + .12f * ((i * 7 + n.id) % 3);
                vec3 o = nn * (.004f * sd), g0 = lerp(m, e, x0) + u * v0 + o, g1 = lerp(m, e, .92f) + u * v0 + o, h = u * (i == 5 ? .16f : .06f);
                if ((dot(nn, F) * sd > 0) == (q == 1))
                  b.quad(g0, g1, g1 + h, g0 + h);
                else
                  b.quad(g1, g0, g0 + h, g1 + h);
              }
          }
        }
        break;
      }
      case HD_TONGS: {
        vec3 c = j[J_HAR] + F * .04f;
        b.st = S(0xc0c4c8, M_METAL, .3f, 0, .9f);
        for (float z : {-.012f, .012f}) b.cyl(c, c + F * .20f - U * .06f + Rt * z, .005f, .005f, 4, false);
        break;
      }
      default:
        break;
    }
  if (n.kit & KT_UMBRELLA && up) {  // eight ribs, tipped a little forward
    static const unsigned col[] = {0x17181c, 0x17181c, 0x1c2438, 0x6a1a20, 0x1f3a2c, 0xc8a020, 0x24407a, 0x2a2a2e};
    vec3 ax = norm(U + F * .12f), h = j[ha] - ax * .10f, t = h + ax * .92f;
    if (t.y < j[J_HEAD].y + .30f) t = t + ax * (j[J_HEAD].y + .30f - t.y);
    b.st = S(0x9a9ea2, M_METAL, .3f, 0, .8f);
    b.cyl(h, t + ax * .05f, .007f, .006f, 5, false);
    b.st = S(0x2a1a12, M_WOOD, .5f);
    b.cyl(h, h + ax * .10f, .013f, .013f, 6);
    vec3 e = norm(cross(ax, F)), f = cross(e, ax);
    b.st = S(col[(unsigned)n.id * 5 % 8], M_CLOTH, .55f);
    const int N = fine ? 8 : 6;
    for (int i = 0; i < N; i++) {
      float p = TAU * i / N, q = TAU * (i + 1) / N;
      auto R0 = [&](float a, float r, float d) { return t + (e * cosf(a) + f * sinf(a)) * r - ax * d; };
      vec3 a0 = R0(p, .32f, .05f), a1 = R0(q, .32f, .05f), c0 = R0(p, .56f, .19f), c1 = R0(q, .56f, .19f);
      uint32_t v = b.vert(t, ax, {0, 0});
      b.vert(a0, a0 - h, {0, 0});
      b.vert(a1, a1 - h, {0, 0});
      b.tri(v, v + 2, v + 1);
      b.quad(a0, a1, c1, c0);
    }
  }
  if (n.kit & KT_PRAM && up) {
    static const unsigned col[] = {0x24407a, 0x6a1a20, 0x2f4a3a, 0x26262c};
    mat4 X = b.X;
    b.X = mAt(n.p, n.yaw);
    vec3 c = rgb(col[(unsigned)n.id % 4]);
    b.st = S(c, M_CLOTH, .8f);
    b.roundBox({.88f, .56f, 0}, {.34f, .13f, .20f}, .05f);
    Ring hood[] = {{{.60f, .72f, 0}, {.04f, .26f, 0}, {0, 0, .21f}, c, M_CLOTH, .8f},
                   {{.74f, .74f, 0}, {.10f, .24f, 0}, {0, 0, .21f}, c * .9f, M_CLOTH, .8f},
                   {{.86f, .70f, 0}, {.12f, .14f, 0}, {0, 0, .21f}, c * .8f, M_CLOTH, .8f}};
    b.loft(hood, 3, 8);
    b.st = S(0xb8bcc0, M_METAL, .3f, 0, .8f);
    for (float z : {-.17f, .17f}) {
      b.cyl({.46f, 1.0f, z}, {.70f, .50f, z}, .010f, .010f, 5, false);
      b.cyl({.70f, .46f, z}, {1.12f, .13f, z}, .009f, .009f, 5, false);
      b.cyl({1.04f, .46f, z}, {.62f, .13f, z}, .009f, .009f, 5, false);
    }
    b.cyl({.46f, 1.0f, -.20f}, {.46f, 1.0f, .20f}, .013f, .013f, 6);
    b.st = S(0x18181a, M_RUBBER, .8f);
    for (float x : {.62f, 1.12f})
      for (float z : {-.19f, .19f}) b.cyl({x, .12f, z - .015f}, {x, .12f, z + .015f}, .12f, .12f, fine ? 14 : 9);
    b.X = X;
  }
  if (n.kit & KT_DOG && n.pose != PK_RAGDOLL && n.pose != PK_FALLEN) {
    dog(b, n, fine);
    if (fine) {
      float z = petSize(n.id);
      leash(b, j[J_HAL], n.pet + yawDir(n.petYaw) * (.33f * z) + vec3{0, .60f * z, 0});
    }
  }
  sceneProp(b, n, L, k, s, fine);
}

static void pigeon(MB &b, const BirdS &q, int i, bool fine) {
  bool pale = i % 5 == 0;
  vec3 c = pale         ? rgb(0xd8d2c8)
           : i % 3 == 0 ? rgb(0x8a8f98)
                        : rgb(0x6d747e),
       dk = pale ? rgb(0x9a7a66) : rgb(0x363c46), nk = pale ? rgb(0xb8a494) : rgb(0x3d6a5e);
  float fl = q.fly, pk = q.peck * (1 - fl), walk = sinf(q.flap) * .012f * (1 - fl);
  b.X = mAt(q.p + vec3{0, .095f, 0}, q.yaw) * mQuat(qaxis({0, 0, 1}, lerp(.30f - pk * .98f, .05f, fl)));
  auto G = [&](float x, float y, float h, float w, vec3 col) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, col, M_CLOTH, .8f}; };
  Ring body[] = {G(-.200f, .004f, .004f, .030f + .035f * fl, dk),
                 G(-.125f, .006f, .013f, .032f, dk),
                 G(-.080f, .006f, .038f, .042f, c),
                 G(-.01f, .004f, .058f, .058f, c),
                 G(.045f, .014f, .054f, .050f, c),
                 G(.075f, .026f, .036f, .036f, c)};
  b.loft(body, 6, fine ? 9 : 5);
  vec3 hd = vec3{.092f + walk + pk * .030f, .096f - pk * .040f, 0};
  Ring neck[] = {{{.040f, .024f, 0}, {.024f, .036f, 0}, {0, 0, .044f}, c, M_CLOTH, .6f},
                 {{.070f + pk * .008f, .054f - pk * .008f, 0}, {.027f, .010f, 0}, {0, 0, .034f}, nk, M_CLOTH, .45f},
                 {hd - vec3{.007f, .016f, 0}, {.020f, .004f, 0}, {0, 0, .021f}, nk * 1.1f, M_CLOTH, .45f}};
  b.loft(neck, 3, fine ? 9 : 5);
  b.st = S(dk * 1.15f, M_CLOTH, .7f);
  b.ball(hd, {.026f, .022f, .020f}, fine ? 9 : 5, fine ? 6 : 4);
  if (fine) {
    b.st = S(0x2a2624, M_PLAIN, .5f);
    b.cyl(hd + vec3{.018f, -.003f, 0}, hd + vec3{.043f, -.011f, 0}, .007f, .002f, 5);
    b.st = S(0xe8842a, M_PLAIN, .3f);
    for (float s : {-.017f, .017f}) b.ball(hd + vec3{.008f, .004f, s}, {.004f, .004f, .003f}, 5, 4);
  }
  if (fl > .06f) {
    float a = sinf(q.flap) * .95f * fl + .15f, a2 = a + sinf(q.flap - .9f) * .5f * fl;
    for (float s : {-1.f, 1.f}) {
      auto P = [&](float x, float l1, float l2) { return vec3{x, .036f + sinf(a) * l1 + sinf(a2) * l2, s * (.03f + cosf(a) * l1 + cosf(a2) * l2)}; };
      for (int k = 0; k < 2; k++) {
        vec3 v[2][4] = {{P(-.07f, 0, 0), P(.055f, 0, 0), P(.065f, .13f * fl, 0), P(-.075f, .13f * fl, 0)},
                        {P(-.075f, .13f * fl, 0), P(.065f, .13f * fl, 0), P(.005f, .13f * fl, .17f * fl), P(-.055f, .13f * fl, .13f * fl)}};
        b.st = S(k ? dk : c * .92f, M_CLOTH);
        b.quad(v[k][0], v[k][1], v[k][2], v[k][3]);
      }
    }
  } else
    for (float s : {-1.f, 1.f}) {
      Ring wing[] = {{{.035f, .016f, s * .043f}, {0, .026f, 0}, {0, 0, .010f}, c * .95f},
                     {{-.03f, .018f, s * .047f}, {0, .032f, 0}, {0, 0, .012f}, c * .9f},
                     {{-.075f, .014f, s * .040f}, {0, .024f, 0}, {0, 0, .010f}, dk},
                     {{-.165f, .010f, s * .014f}, {0, .007f, 0}, {0, 0, .005f}, dk}};
      b.loft(wing, 4, fine ? 6 : 4);
    }
  b.X = mAt(q.p, q.yaw);
  b.st = S(0xc4604a, M_PLAIN, .6f);
  if (fl < .5f && fine)
    for (float s : {-1.f, 1.f}) {
      float st = s * sinf(q.flap * .5f) * .028f;
      b.cyl({.005f, .075f, s * .020f}, {.012f + st, .006f, s * .022f}, .0045f, .0035f, 5, false);
      b.box({.026f + st, .004f, s * .022f}, {.018f, .003f, .009f});
    }
  b.X = mat4();
}

static void lawHit(int i, vec3 at, vec3 dv, float dmg);  // an officer or gangster is struck: see the police module
struct Life {
  enum Mode {
    M_WALK,
    M_GO,
    M_ACT,
    M_SIT,
    M_STAND,
    M_FLEE,
    M_COWER,
    M_GAWK,
    M_FIGHT,
    M_DIVE,
    M_DOWN,
    M_CHASE,
    M_HANDS,
    M_PUPPET,
    M_OWNER,
    M_HELP,
    M_SKATE,
    M_ERRAND
  };  // GO: heading for a spot to do something; ACT: doing it. STAND: has a place of his own. CHASE: after the car that was taken from him. PUPPET: another
      // module moves this one
  enum Act {
    AC_NONE,
    AC_SHOP,
    AC_TEXT,
    AC_CALL,
    AC_BOOTH,
    AC_SMOKE,
    AC_PAPER,
    AC_PHOTO,
    AC_CHAT,
    AC_HAIL,
    AC_BUY,
    AC_VEND,
    AC_BUS,
    AC_NOD,
    AC_DANCE,
    AC_WATCH,
    AC_COPS,
    AC_MAP,
    AC_REST,
    AC_FISH,
    AC_CHESS,
    AC_CRUMBS,
    AC_STRETCH,
    AC_TAICHI,
    AC_BUSK,
    AC_GOLF
  };
  struct Npc {
    bool on = false;
    int id = 0;
    vec3 p, v;
    float yaw = 0, want = 1.3f, sp = 0, phase = 0, react = 0, sayT = 0;
    const char *say = nullptr;
    Look look;
    int rag = -1;
    int pal = -1, mode = M_WALK, act = AC_NONE, lk = -1, link = -1, next = -1, mate = -1, site = -1, post = -1, car = -1, hold = HD_NONE, kit = 0, by = 0,
        pose = PK_NONE;
    bool lead = true, jog = false, fan = false, tourist = false, vendor = false, jay = false, puppet = false, mood = false;
    const Lines *lines = nullptr;  // lk: his clothes in gWardrobe. lead: of a pair, the one who picks the way. pal: who sits next to him. by: who floored him.
                                   // mood: gets up angry. lines: what he will say when it sinks in. pose: for a puppet
    float lat = 0, t = 0, think = 0, stopT = 20, stun = 0, cool = 0, hp = 1, cheer = 0, clap = 0, phone = 0, talk = 0, gaze = 0, hype = 0, hypeT = 0,
          guts = .5f, stuck = 0, limp = 0, a = 0, b = 0, face = 0, bite = 0, eyeT = 0, dread = 0, downT = 0, fuss = 0, slow = 1, petYaw = 0, petPh = 0,
          petV = 0, gy = 0;
    int role = 0, stage = 0, owns = -1, foeCar = -1, foe = -1, wayN = 0, wayAt = 0, tries = 0;
    uint32_t ownGen = 0, foeGen = 0;
    bool keeps = false, meek = false, asked = false;
    float st = 0, sceneT = 0, held = 0, bark = 0, barkIn = 0, barkCd = 0;
    vec3 way[8], mark;  // the street scenes, see life/reactions.inl
    vec3 dir{1, 0, 0}, goal, home, slide, from, eye, pet,
        was;  // t: seconds left, or since it began. dread: until fear takes over, fuss: how long it then lasts, from: of what. eye: what he looks at for eyeT
              // seconds. guts: 0 timid .. 1 brave. was: where he stood when last checked for progress. gy: the floor under him
  };
  struct Site {
    int kind;
    vec3 p;
    float yaw;
    int who = -1;
    float cool = 0;
  };  // a place to do something: see survey()
  enum SiteKind {
    ST_SEAT,
    ST_PICNIC,
    ST_BOOTH,
    ST_VEND,
    ST_COUNTER,
    ST_NEWS,
    ST_BUS,
    ST_BUSSEAT,
    ST_LEDGE,
    ST_FISH,
    ST_CHESS,
    ST_TAICHI,
    ST_BUSK
  };  // LEDGE: a wall or a rim that skaters use as well
  struct Bird {
    vec3 p, v, home, tgt;
    float yaw = 0, flap = 0, t = 0, fly = 0, peck = 0, pt = 0, scare = -1, top = 0, low = 0;
    int st = 0;
  };  // st: -1 none, 0 on the ground, 1 in the air
  Ragdoll rag[RAG_N];
  int ragOf[RAG_N];
  Npc npc[NPC_ALL];
  Bird bird[BIRD_N];
  Rng r{4242};
  GpuMesh boardMesh[8];
  WalkNet net;
  std::vector<Site> sites;
  std::vector<std::pair<float, int>> pool;
  int ids = 0;
  long tick = 0;  // pool: running length of the walks near the player
  vec3 me{1e6f, 0, 1e6f}, mv, seenAt{1e6f, 0, 1e6f}, poolAt{1e6f, 0, 1e6f}, nestAt{1e6f, 0, 1e6f};
  float spd = 0, hitT[NPC_N] = {}, hushT = 0, fightT = 0, gawkT = 0, calling = 0, wingT = -9;
  int seenVer = -1, count = 0;
  bool wasBailed = false;
  const char *heard[32] = {};
  int heardAt = 0;
  struct Call {
    vec3 p;
    float t;
  };
  std::vector<Call> calls;  // people who got through to the police: where the trouble was, and when (gTime). The police module empties it

  template <class T>
  struct Span {
    T *b, *e;
    T *begin() const { return b; }
    T *end() const { return e; }
  };
  Span<Npc> folk() { return {npc, npc + NPC_N}; }
  Span<const Npc> folk() const { return {npc, npc + NPC_N}; }  // passers-by only: the slots behind them mirror the police module's people
  void init();

  // ---- who is about, and how they get around ----
  static vec3 side(vec3 d) { return {-d.z, 0, d.x}; }
  template <class F>
  static bool solidNear(vec3 p, float r, F &&fn) {
    bool o = false;
    W.near(p.x, p.z, r, [&](int, const Solid &s) { return o = fn(s); });
    return o;
  }
  static float toYaw(vec3 d) { return atan2f(d.z, d.x); }
  const WalkNet::Link &at(int i) const { return net.link[i]; }
  static float hourly(float h, float day, float eve, float dead);
  static float bustle(vec3 p);

  void leave(Npc &n);
  void part(int i);
  void drop(int i);
  void reset();
  bool seen(vec3 p) const;
  bool crowded(vec3 p, float rad, int skip = -1) const;
  int slot() const;

  void poll();
  int somewhere(float r0, float r1, float &s, float &lat, vec3 &p);
  int arrive(bool now);
  void pair(int i, int m, float lat);
  static bool stand(vec3 &p);
  void shelter(Npc &n);
  void cast(Npc &n);

  void perches(const Rail &q, const Rail *twin);
  void survey();
  // The regulars of the skate block, who are always there.
  struct Post {
    vec3 p;
    float yaw;
    int act, mode;
    bool fan;
  };
  static const std::vector<Post> &posts();
  int settle(vec3 p, float yaw, int mode, int act);
  void staff(bool now);

  int carAt(vec3 p, float pad) const;
  bool roadClear(const WalkNet::Link &l, float need) const;
  bool mayCross(const Npc &n, const WalkNet::Link &l) const;
  bool brokenWalk(const WalkNet::Link &l) const;
  int choose(bool jog, int from, const vec3 *away = nullptr);
  bool follow(Npc &n, float ahead, bool panic);
  void steer(Npc &n, int i, float speed, bool keep);
  void apart(float dt);
  // ---- voices ----
  static bool up(const Npc &n) { return n.on && n.rag < 0 && n.mode != M_DOWN && n.mode != M_DIVE; }  // on his feet and able to react
  static bool upset(const Npc &n) {
    return n.mode == M_FLEE || n.mode == M_COWER || n.mode == M_FIGHT || n.mode == M_CHASE || n.mode == M_HANDS || n.mode == M_DIVE;
  }
  void speak(Npc &n, const Lines &l, bool loud = false);
  void shout(const Npc &n, float vol) { noiseAt(SX_SHOUT, n.p, vol, n.look.fem ? r.r(1.45f, 1.7f) : r.r(.85f, 1.05f)); }
  void look(Npc &n, vec3 at, float t) {
    n.eye = at;
    n.eyeT = std::max(n.eyeT, t);
  }
  // A big combo was banked, or somebody flew over a taxi: whoever saw it goes off.
  void cheer(vec3 at, float amt) { applaud(at, amt, 24, L_CHEER); }
  void admire(vec3 at);
  void applaud(vec3 at, float amt, float R, const Lines &l);
  void gasp(vec3 at, const Lines &l);

  void resume(Npc &n);
  void startle(Npc &n, vec3 at, float k) {
    n.react = std::max(n.react, k);
    look(n, at, 1.8f);
  }
  void flee(int i, vec3 from, float t);
  void alarm(vec3 at, float R, const Lines &l, float t);
  void gather(vec3 at_, float R, float share, const Lines &l);
  int witness(vec3 p, float r_) const;
  void report(vec3 at, float R, float share);

  void hear(float dt, bool bailed);
  void brawl(vec3 at, int victim);
  void struck(const Event &e);

  int limp(int i);
  void hit(int i, vec3 at_, vec3 dv, float dmg);
  void provoke(int i, vec3 from);
  static const Lines &robbed(int car);
  int eject(vec3 p, float yaw, const Look &k, const Skel *from = nullptr, vec3 v = {0, 0, 0}, int car = -1, vec3 spin = {0, 0, 0}, bool silent = false);
  int stepOut(vec3 p, float yaw, const Look &k, int mood);
  int hire(const Look &k, vec3 p, float yaw);
  void release(int i);
  // ---- one person, one tick ----
  static float kerbSide(const WalkNet::Link &l) { return l.hi > -l.lo ? -1.f : 1.f; }  // which hand the road is on: 1 right, -1 left
  void unseat(Npc &n);
  void sit(Npc &n, const Site &s);
  bool aimedAt(const Npc &n) const;

  void threats(float dt);
  void chatter();
  void pause(int i);
  static bool blocked(vec3 p, float rad);

  void ragged(Npc &n, int i, float dt);
  static void stride(Npc &n, float dt);
  void heel(Npc &n, float dt);

  bool person(int i, float dt, bool bailed);
  void unstick(Npc &n, int i);
  static bool openGround(vec3 p);
  vec3 roost(vec3 c);
  void nest();
  void flock(float dt);
  // ---- the crowd beyond ----
  // Past a few dozen metres people are only figures: they follow the pavement and the lights and nothing else. One who comes close becomes somebody, and
  // somebody who wanders off becomes a figure again.
  enum FarBits { FG_JOG = 16, FG_STILL = 32, FG_TOUR = 64, FG_RUN = 128 };
  struct Fig {
    int link = -1, next = -1, look = 0, id = 0, kit = 0, mate = -1;
    float s = 0, lat = 0, want = 1.3f, v = 0, wait = 0, to = 0;
  };  // mate: the figure he walks behind. to: where he would rather walk, to pass a lamp post
  Fig fig[FAR_N];
  int figs = 0;
  float rIn = 60, rOut = 130, wantIn = 30, wantFar = 100;  // rIn: people live within, rOut: figures within
  bool below = false;                                         // the player is in the metro, away from the stairs
  vec3 spot(const WalkNet::Link &l, float s, float lat) const { return l.p + l.d * s + side(l.d) * lat; }
  static float figPhase(int kit, float s, float scale) { return kit & (FG_JOG | FG_RUN) ? s * TAU / strideOf(kit & FG_RUN ? 4.5f : 3.1f) : s * 4.75f / scale; }
  int blank() const;
  void lose(int i);

  void newcomer(bool now);
  bool promote(int i);
  bool spareBody(vec3 o, vec3 d, int need);
  int figureHit(vec3 o, vec3 d, float best);
  bool demote(int i);
  void figures(float dt);
  bool makeRoom();
  int tally();
  void fill();
  void populate(float dt);

  int step(float dt, vec3 sp, vec3 sv, bool bailed);

  // ---- the street scenes, each kind in a file of its own ----
#include "life/reactions.inl"
#include "life/pastimes.inl"
#include "life/skaters.inl"
#include "life/golfers.inl"
#include "life/errands.inl"
#include "life/buskers.inl"

  void write(Snap &s) const;
  void draw(MB &b, const Snap &s, const View &v);
};
SHARED Life life;
// ---- traffic -----------------------------------------------------------------
// Everybody who drives in the neighbourhood is an Agent that follows the lanes of gMap. The ones close to the player also hold a slot in `cars`, on rails, so
// that they can be hit, stolen and heard; the rest exist only here and are handed to the vehicle renderer as extra VehS, so a car looks the same on both sides
// of that border and the streets stay full as far as one can see. Parked cars work the same way: every legal space has its car for good, and only the nearest
// ones are real. The code is in 73_traffic.inc.
struct Traffic {
  static const int AG = 560, KEEP = 14,
                   FAR_N = 30 * 29;  // agents; slots of `cars` left to others; far records kept, 30 a second for as long as a replay can reach back
  static constexpr float SIGHT = 300, GONE = 330, INF = 1e9f;
  static const uint32_t PARKED = 0x40000000;               // agents appear in the open no nearer than SIGHT; PARKED + index is the gen of a parked car
  enum Stage : uint8_t { T_DRIVE, T_HIT, T_BACK };         // on the lane; knocked off it, physics has the car; steering back to it
  enum Halt : uint8_t { H_NONE, H_BUS, H_FARE, H_GOODS };  // bus stop; a cab letting somebody in or out; a van double-parked with its hazards on
  struct Agent {
    bool on = false;
    uint8_t kind = 0;
    Stage st = T_DRIVE;
    Halt halt = H_NONE;
    int8_t drv = DR_CIVIL;
    uint32_t gen = 0;
    vec3 col;
    int car = -1;  // car: slot in cars, or -1
    int plan[4] = {-1, -1, -1, -1}, back[2] = {-1, -1};
    float s = 0, v = 0, acc = 0, want = 0;  // plan: this lane and the next three pieces of the way. s: front axle along plan[0]. want: acceleration asked for
    vec3 F, T, p, dir{1, 0, 0};
    float lat = 0, latV = 0, latT = 0, steer = 0, odo = 0;  // front and rear axle on the road, middle of the body, heading. lat: how far the front axle is
                                                            // right of the lane's middle, latT: where it should be
    float pace = 1, head = 1.2f, s0 = 2, A = 2, off = 1,
          rude = 0;  // share of the speed limit, headway, standing gap, acceleration, distance kept from the stop line, 0 polite .. 1 cab driver on a bad day
    float wait = 0, slow = 0, clear = 0, give = 0, honk = 0, urged = 0, panic = 0, way = 0, haltT = 0, haltS = 0, haltLat = 0, mindT = 0, sigT = 0, dive = 0, diveV = 0,
          roll = 0, tm = 0, age = 0, quiet = 0, back_ = 0, lastBack = 0, push = 0, asked = 0, calm = 0,
          called = 0;  // calm: until when (gTime) he will not get out again, called: seconds until he gets out because the other driver has
    int askLane = -1, haltLane = -1, sig = 0,
        foe = -1;  // wait: seconds held up by something other than a light; slow: seconds in this queue, red lights included; clear: a siren is behind him and
                   // he makes room by going on over the crossing, give: he stops short of it because one is coming from the side; way: seconds left of making
                   // way; back_: metres still to reverse; push: somebody in front needs him to back up; askLane: stuck and asking to be let into that lane;
                   // shut: somebody is in the way of moving over; foe: what is in front, see Ob
    uint32_t ticket = 0;
    long at = 0;
    int lights = 0;
    bool shut = false, run = false, limp = false, late = false, vacant = false, code = false;
    vec3 fear;  // at: tick of the last move    // ticket: order of entering the junction; run: going through on this yellow; late: the brakes are on
    float cd[3] = {};
    char why = 0;  // why: what the junction in front makes him wait for: l the light, x no room beyond it, c somebody crossing, y right of way (for tests).
                   // held: distance to the car ahead, the junction, anything else (for tests)
  };
  struct Ob {
    vec3 p, f, v;
    float hx, hz;
    int who, next;
  };  // something solid on or near the road, as a box. who: agent index, 1000 + slot in cars, 2000 + pedestrian, 3000 the player on foot
  struct Geo {
    bool line = true, level = true;
    vec3 d;
    std::vector<vec3> t;
    std::vector<float> lim;
    float vmin = 99, pr = 0, early = 0, ease = 1;
    int from = -1;
    bool shut = false;
    std::vector<int> over;
  };  // per lane: straight, flat, its direction, tangents and speed limits at its points, lowest limit, right of way, and for links the lane they leave. shut:
      // nobody drives there: it lies over another road's lane, or is a turn that would only hold others up; ease: how well the traffic gets away at the end of
      // it, 1 as usual; early: how much sooner than at its end one has to stop because a path across the junction cuts the corner; over: lanes of another road
      // that this one crosses at a flat angle without a junction
  struct Clash {
    int o;
    float a0, a1, b0, b1;
    bool merge;
  };  // where another path across the junction comes too close: stretch of this one, stretch of the other. merge: side by side for a while, not across
  struct Spot {
    vec3 p;
    float yaw = 0;
    int8_t kind = -1;
    bool locked = false;
    vec3 col;
    int car = -1;
    float gone = -INF;
  };  // a parking space and the car in it; gone: when that car was taken away
  struct FarS {
    vec3 p;
    float v, yaw, pitch, odo;
    uint32_t gen;
    int lights;
    uint8_t kind, r, g, b;
  };
  struct Ask {
    int lane, who;
    float s;
  };
  struct Act {
    int lane;
    float want;
  };
  struct Hit {
    float d = INF, v = 0;
    int who = -1;
  };
  std::vector<Agent> ag;
  std::vector<Geo> geo;
  std::vector<std::vector<Clash>> clash;
  std::vector<std::vector<float>> stops;
  std::vector<Spot> spot;
  std::vector<std::vector<int>> spotBin;
  std::vector<Act> act;
  std::vector<Ask> asks;
  std::vector<int> ord, near_;
  std::vector<int> lo, hi, touched;  // ord: agents by lane and distance; lo..hi: the part of it on each lane
  std::vector<Ob> ob;
  std::vector<int> cell;
  std::vector<std::vector<FarS>> rec;
  std::vector<float> recT;
  long recN = 0;
  std::vector<VehS> extra;
  struct Stray {
    int car;
    uint32_t gen;
    float t;
  };
  std::vector<Stray> stray;
  uint32_t slot[VEH_MAX] = {};  // gen of the car this module put in each slot of `cars`, 0 for other people's
  Rng r{313};
  long tick = 0;
  uint32_t tickets = 0;
  vec3 last{1e6f, 0, 0}, mid{1e6f, 0, 0}, spotMid{1e6f, 0, 0};
  float actT = 0, jam = 0, hum = 0, hornAt = 0, clock_ = 0, ease = 1;
  bool ready = false;
  int kerb = 0;  // ease: share of the usual traffic, set by a running job every tick. clock_: the time the drivers live in; behind gTime while the streets are
                 // being filled. kerb: parked cars close enough to want a slot
  float px_[32] = {};
  vec3 pp[32], pd[32];
  int pn = 0;
  std::vector<int> cand;

  void init();
  void step(float dt, vec3 c);
  void drawSignals(MB &b, vec3 eye);
  void gather(const Snap &s, const View &v);  // gather fills `extra` for the renderer
  // For the police and the missions: take a car out of traffic for good (it keeps its driver and becomes VM_SIM), or give a VM_SIM car with a driver back to
  // it. The second returns false when it does not stand on a lane.
  void release(int car);
  void shot(int car, vec3 from, bool killed);  // its driver has been hit from there, or is dead
  bool adopt(int car, bool steer = false);
  bool fetch(int car, bool late);
  void sweep(vec3 p, float R);  // adopt: takes over a car with its driver, steer: also one that stands askew; fetch: somebody on foot takes what stands about;
                                // sweep: nobody within R of p any more, for places nobody can see
  int count(int *moving = nullptr) const {
    int n = 0, m = 0;
    for (auto &a : ag)
      if (a.on) {
        n++;
        m += a.v > 1;
      }
    if (moving) *moving = m;
    return n;
  }

#ifndef GAME_TEST  // the tests look inside
 private:
#endif
  void reset(vec3 c);
  void survey();
  void coverage(vec3 c);
  void eval(int id, float s, vec3 &p, vec3 &d) const;
  void along(const Agent &a, float ds, vec3 &p, vec3 &d) const;
  void sort();
  void obstacles();
  void refill(vec3 c);
  float density(int lane) const;
  int kindFor(int lane);
  bool put(int lane, float s, bool open);
  void drop(Agent &a);
  int pick(const Agent &a, int lane);
  void extend(Agent &a, int from);
  void think(int i);
  void ponder(int i, float dt);
  void move(int i, float dt);
  void stand(Agent &a);
  bool beside(const Agent &a, float lat);
  float space(const Agent &a, int me, float way, int *who = nullptr) const;
  Hit probe(const Agent &a, float lat, float margin);
  float junction(Agent &a, float &hold);
  void gather_(const Agent &a, float reach);
  bool change(int i, int to, float gain);
  void promote(vec3 c);
  void sync(int i, float dt);
  void crashed(int i, float dt);
  bool rejoin(Agent &a);
  void getOut(Agent &a, int mood);
  bool fuss(Agent &a);
  bool rowPlace(const Agent &a) const;
  bool stepsOut(Agent &a, bool keeps);
  bool home(int car, int who);
  void parked(vec3 c);
  void hear(vec3 c);
  void blow(Agent &a, float loud);
  void record();
  float rearOf(const Agent &a) const { return VEH[a.kind].axF + VEH[a.kind].half.x; }
  float noseOf(const Agent &a) const { return VEH[a.kind].half.x - VEH[a.kind].axF; }
  static bool seen(vec3 p, float reach = INF);
  static uint8_t b8(float x) { return (uint8_t)clampf(x * 255 + .5f, 0, 255); }
};
SHARED Traffic traffic;
static const std::vector<VehS> &farTraffic(const Snap &s, const View &v) {
  traffic.gather(s, v);
  return traffic.extra;
}
// One of the cars the streets have left at the kerb, wherever it has been shoved since, with nobody in it and still whole.
static bool parkedStreetCar(const Vehicle &c) {
  return c.on && (c.gen & Traffic::PARKED) && c.driver < 0 && !c.stolen && !c.mission && !c.wrecked && c.health > 0 && c.fireT <= 0 && c.s().cls == VC_CAR &&
         c.kind != VK_BUS;
}
// Two parked cars in five have an alarm, always the same ones. How many seconds it sounds, 9 to 14, or 0 for a car without one.
static float carAlarmSeconds(uint32_t gen) {
  uint32_t h = gen * 2654435761u;
  h = (h ^ (h >> 16)) * 2246822519u;
  h ^= h >> 13;
  return h % 100 < 40 ? 9 + (h / 100 % 1000) * .005f : 0;
}
