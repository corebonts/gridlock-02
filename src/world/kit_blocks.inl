  // ---- city blocks: streets, sidewalks, lots, buildings --------------------
  // blockNear makes everything seen and touched up close; blockFar draws the same plan from more than 150 m away with a few thousand vertices.
  // ---- printed matter for the wider city: shop fascias, marquees, street names, road markings ----
  // trade: d deli, p pizza, r restaurant, b bar, y cafe, g grocer, s souvenirs, v video, e electronics, f fabric and wholesale, c clothes, h shoes, x
  // drugstore, o office services, j jeweller, l laundry, n hair and nails, t tickets, q smart shop, m odds and ends
  struct Fascia {
    char trade;
    const char *name, *sub;
    unsigned bg, fg, trim;
    int font, look;
  };  // look: 0 framed board, 1 raised letters on dark, 2 split colour, 3 stripes, 4 roundel, 5 plain with a rule
  static const std::vector<Fascia> &fascias() {
    static const std::vector<Fascia> f = {{'d', "MIKE & TONY'S DELI", "HEROS * SALADS * COLD BEER", 0x0d5c36, 0xffffff, 0xf5c518, 0, 0},
                                          {'d', "44 GOURMET", "HOT BUFFET  SALAD BAR  24 HRS", 0x7a1420, 0xf7e27a, 0xf7e27a, 1, 5},
                                          {'d', "CURTAIN CALL DELI", "PASTRAMI * MATZO BALL SOUP", 0x1f3f9a, 0xffffff, 0xd8301f, 2, 3},
                                          {'d', "CORNER SMILES", "COFFEE  LOTTO  CIGARS  ICE", 0xf5c518, 0xb3141b, 0x0d5c36, 0, 0},
                                          {'d', "KIM'S FARM", "FRUIT * FLOWERS * JUICE BAR", 0x2a8a3c, 0xfff6e0, 0xf28a30, 3, 5},
                                          {'d', "EMPIRE GRILL & DELI", "BREAKFAST ALL DAY", 0xc21d1d, 0xffffff, 0xffffff, 0, 2},
                                          {'d', "NEW APPLE MARKET", "BEER * SODA * PHONE CARDS", 0xe8481f, 0xffe04a, 0x0d5c36, 0, 0},
                                          {'p', "RIZZO'S ORIGINAL", "PIZZA & PASTA SINCE 1959", 0x1a7a3c, 0xffffff, 0xc21d1d, 4, 3},
                                          {'p', "TWO GLOVES PIZZA", "SLICES  GARLIC KNOTS  CALZONE", 0xc21d1d, 0xffe04a, 0xffffff, 0, 0},
                                          {'p', "FAMOUS CARLO'S", "THE REAL FAMOUS ONE", 0xf4f0e4, 0xc21d1d, 0x1a7a3c, 4, 0},
                                          {'p', "HELL'S KITCHEN PIE CO", "COAL OVEN * WHOLE PIES", 0x1c1c20, 0xf28a30, 0xc21d1d, 1, 1},
                                          {'r', "SZECHUAN PALACE", "LUNCH SPECIAL $5.95", 0xb3141b, 0xf5c518, 0xf5c518, 5, 0},
                                          {'r', "EL COYOTE AZUL", "MEXICAN KITCHEN * MARGARITAS", 0x1f7ac0, 0xfff6e0, 0xf28a30, 4, 3},
                                          {'r', "BOMBAY GARDEN", "INDIAN BUFFET  TANDOORI", 0x7a2a4a, 0xf5c518, 0xf28a30, 5, 5},
                                          {'r', "SUSHI TORA", "SUSHI * NOODLES * SAKE", 0x18181c, 0xf4f0e4, 0xd8301f, 2, 4},
                                          {'r', "ATHENA DINER", "OPEN 24 HOURS * COCKTAILS", 0x1f5fae, 0xffffff, 0xc8ccd0, 3, 3},
                                          {'r', "CAFE DES ARTS", "BISTRO FRANCAIS", 0x5a1420, 0xf0e2c0, 0xc8a050, 5, 5},
                                          {'r', "THAI ORCHID 9", "PAD THAI * CURRY * DELIVERY", 0x4a2a7a, 0xffe9a8, 0x7ab040, 1, 5},
                                          {'r', "BIG SAL'S BBQ", "RIBS * CHICKEN * GREENS", 0x3a1c10, 0xf5a21c, 0xd8301f, 0, 1},
                                          {'r', "TAJ CURRY & KEBAB", "HALAL * TAXI DRIVERS WELCOME", 0x0d5c36, 0xf7e27a, 0xf7e27a, 0, 2},
                                          {'r', "LA HABANA", "COMIDAS CRIOLLAS  CAFE", 0xf2c21a, 0x8a1a1a, 0x1f5fae, 5, 0},
                                          {'r', "SEOUL HOUSE", "BARBECUE * KARAOKE UPSTAIRS", 0x20242c, 0xff8a5a, 0x3a7ac0, 1, 1},
                                          {'r', "O'MALLEY'S CHOP HOUSE", "STEAKS * OYSTERS * PINTS", 0x14301f, 0xe8d8a0, 0xc8a050, 5, 5},
                                          {'b', "THE RUSTY ANCHOR", "BAR * JUKEBOX * HAPPY HOUR 4-7", 0x16223a, 0xe8d8a0, 0xa8481f, 5, 1},
                                          {'b', "MCGINTY'S PUB", "KITCHEN OPEN LATE", 0x0f3a22, 0xf5c518, 0xf5c518, 5, 0},
                                          {'b', "RED ROOM", "COCKTAILS", 0x1a0c10, 0xff4a4a, 0xff4a4a, 1, 1},
                                          {'b', "FLANAGAN & DAUGHTER", "ALES * WHISKEY * DARTS", 0x2a1810, 0xe8c070, 0xc8a050, 5, 5},
                                          {'b', "SHOWBOAT SPORTS BAR", "20 SCREENS * WINGS 25c MONDAY", 0x1c1c22, 0xffe04a, 0xd8301f, 0, 2},
                                          {'b', "THE UNDERSTUDY", "PIANO BAR", 0x2a1440, 0xf0d8ff, 0xe5186f, 4, 1},
                                          {'y', "BLACK CAT COFFEE", "ESPRESSO * BAGELS * WRAPS", 0x141414, 0xf4ead0, 0xf28a30, 2, 4},
                                          {'y', "MIDTOWN BEAN CO.", "FRESH ROASTED DAILY", 0x3a2418, 0xf0dcb0, 0x7ab040, 3, 4},
                                          {'y', "H & J BAGELS", "HAND ROLLED * HOT ALL NIGHT", 0xf4f0e4, 0x1f3f9a, 0xd8301f, 0, 0},
                                          {'y', "MANGO MIKE'S", "FRANKS & TROPICAL DRINKS", 0xf28a30, 0xffffff, 0x1a7a3c, 0, 3},
                                          {'y', "SOUP OF THE DAY", "12 SOUPS * SALADS * BREAD", 0x7ab040, 0xffffff, 0x3a2418, 1, 5},
                                          {'y', "CORNER BAKE SHOP", "COOKIES * CAKES * CAPPUCCINO", 0xf7b8d0, 0x6a2a3a, 0xffffff, 4, 0},
                                          {'g', "9TH AVENUE FISH", "LIVE LOBSTER * WE STEAM", 0x1f7ac0, 0xffffff, 0xffffff, 0, 3},
                                          {'g', "BENEDETTO SAUSAGE", "PORK STORE  EST. 1932", 0xf4f0e4, 0xb3141b, 0x1a7a3c, 5, 0},
                                          {'g', "AEGEAN SPICE", "OLIVES * NUTS * COFFEE * FETA", 0x7a3a14, 0xf5c518, 0x1a7a3c, 3, 0},
                                          {'g', "GREEN VALLEY FOODS", "SUPERMARKET * OPEN 24 HOURS", 0x1a7a3c, 0xffffff, 0xf5c518, 0, 2},
                                          {'s', "I LOVE GIFTS NYC", "T-SHIRTS 5 FOR $10 * LUGGAGE", 0xffffff, 0xd8301f, 0x111111, 0, 0},
                                          {'s', "BIG CITY SOUVENIRS", "POSTCARDS * CAPS * STATUES", 0xe5186f, 0xffffff, 0xffe04a, 0, 3},
                                          {'s', "BROADWAY BAZAAR", "GIFTS  WATCHES  SUNGLASSES", 0x101a3a, 0xffe04a, 0xd8301f, 2, 1},
                                          {'s', "CROSSROADS GIFTS", "FILM * BATTERIES * UMBRELLAS", 0xf5c518, 0x111111, 0xd8301f, 0, 2},
                                          {'s', "GRAND SLAM CAPS", "JERSEYS * HATS * MEMORABILIA", 0x14284a, 0xffffff, 0xd8301f, 0, 3},
                                          {'v', "VIDEO VILLAGE", "DVD SALE $9.99 * VHS $2", 0x3a1a6a, 0xff70d0, 0x58f0d0, 0, 1},
                                          {'v', "8TH AVE VIDEO & GIFT", "MOVIES * TOYS * POSTERS", 0x1c1c22, 0xffe04a, 0xe5186f, 0, 1},
                                          {'v', "FUNLAND ARCADE", "GAMES * PINBALL * PHOTO BOOTH", 0x2a1a5a, 0x60ff90, 0xffe04a, 2, 1},
                                          {'e', "CITY CAMERA", "DIGITAL * LENSES * TAX FREE", 0xd8301f, 0xffffff, 0xf5c518, 0, 2},
                                          {'e', "UNCLE DAVE'S HI-FI", "STEREO * TV * DVD * CAR AUDIO", 0xffe04a, 0x1f3f9a, 0xd8301f, 0, 0},
                                          {'e', "WORLD OF PHONES", "UNLOCKED CELLS * REPAIR", 0x1f5fae, 0xffe04a, 0xffffff, 2, 5},
                                          {'e', "PC DOCTOR", "UPGRADES * CD BURNING * FAX", 0x58b0d0, 0x101a3a, 0xffffff, 0, 5},
                                          {'f', "STEIN & SONS FABRICS", "WHOLESALE * SILK * WOOL * LACE", 0xf0e6cc, 0x2c241c, 0xa8402c, 3, 0},
                                          {'f', "K & L BUTTON CO", "TRIMMINGS * ZIPPERS * BEADS", 0x2a4a7a, 0xffffff, 0xf5c518, 3, 0},
                                          {'f', "ROYAL TEXTILE CORP", "TO THE TRADE ONLY", 0x5a2a1a, 0xf4ead0, 0xc8a050, 5, 5},
                                          {'f', "7TH AVE LEATHER", "SKINS * HIDES * BY THE FOOT", 0x3a2412, 0xf0c050, 0xf0c050, 3, 1},
                                          {'f', "PARIS SEQUIN HOUSE", "IMPORTERS  BRIDAL  DANCE", 0x9a2a6a, 0xffffff, 0xf7b8d0, 4, 0},
                                          {'f', "ACE RIBBON & THREAD", "JOBBERS * CLOSEOUTS", 0xf5a21c, 0x1c1c22, 0x1c1c22, 0, 2},
                                          {'f', "MANNEQUIN WORLD", "DISPLAY * RACKS * HANGERS", 0x1c1c22, 0xf4f0e4, 0xe5186f, 2, 1},
                                          {'f', "GLOBAL FASHION INC", "LADIES DRESSES  WHOLESALE ONLY", 0xffffff, 0x9a2a6a, 0x9a2a6a, 0, 0},
                                          {'c', "STRUT", "MEN * WOMEN * DENIM", 0x0c0c10, 0xffffff, 0xffffff, 2, 1},
                                          {'c', "LUCILLE'S HATS", "FELT * STRAW * VELVET", 0xd8a8c0, 0x3a1a2a, 0xffffff, 4, 5},
                                          {'c', "HARRY'S SUIT CITY", "2 SUITS $199 * FREE ALTERATIONS", 0x14284a, 0xf5c518, 0xf5c518, 0, 2},
                                          {'c', "UPTOWN BRIDAL", "GOWNS * TUXEDO RENTAL", 0xf4f0ec, 0x8a7a9a, 0xc8a050, 4, 5},
                                          {'h', "SOLE BROTHERS", "SHOE REPAIR * SHINE * KEYS", 0x5a3418, 0xf0dcb0, 0xc8a050, 3, 0},
                                          {'h', "STEP LIVELY SHOES", "FAMOUS MAKERS 40% OFF", 0xd8301f, 0xffffff, 0xffffff, 1, 3},
                                          {'x', "HARBOR DRUGS", "PHARMACY * PHOTO * COSMETICS", 0x1f3f9a, 0xffffff, 0xd8301f, 1, 2},
                                          {'x', "BEEKMAN APOTHECARY", "PRESCRIPTIONS  SURGICAL SUPPLY", 0x1a5a4a, 0xf4ead0, 0xc8a050, 5, 5},
                                          {'x', "VALUE WAY PHARMACY", "VITAMINS * CARDS * SNACKS", 0xd8301f, 0xffffff, 0x1f3f9a, 0, 2},
                                          {'o', "QUICK BROWN FOX COPIES", "PRINTING * RESUMES * BINDING", 0xf28a30, 0x1c1c22, 0xffffff, 1, 5},
                                          {'o', "ATLANTIC TRAVEL", "CARIBBEAN $299  LONDON $349", 0x58b0d0, 0xffffff, 0xf5c518, 1, 3},
                                          {'o', "MANHATTAN MAIL & BOX", "SHIPPING * NOTARY * MAILBOXES", 0x2a4a7a, 0xf5c518, 0xf5c518, 0, 5},
                                          {'o', "STANDARD STATIONERS", "PENS * TONER * CALENDARS", 0x3a5a3a, 0xf4ead0, 0xf4ead0, 3, 0},
                                          {'j', "DIAMOND ROW EXCHANGE", "WE BUY GOLD * 60 DEALERS", 0x101014, 0xf0d070, 0xf0d070, 5, 1},
                                          {'j', "WEISS WATCH REPAIR", "BATTERIES * BANDS * CRYSTALS", 0x4a1020, 0xf0dcb0, 0xc8a050, 3, 5},
                                          {'l', "SWAN CLEANERS", "SAME DAY * TAILOR ON PREMISES", 0x2f8fd0, 0xffffff, 0xffffff, 4, 4},
                                          {'l', "PRINCE ST LAUNDRY", "SHIRTS 99c * WASH & FOLD", 0xf4f0e4, 0x2f8fd0, 0xe5186f, 0, 3},
                                          {'n', "SALON MIRAGE", "CUT * COLOR * BLOWOUT", 0x26262c, 0xe8c8d8, 0xd8a8c0, 2, 1},
                                          {'n', "JENNY NAIL SPA", "MANICURE $8 * WALK IN", 0xe07ad0, 0xffffff, 0xffffff, 4, 5},
                                          {'n', "COLUMBUS CUTS", "BARBERS * NO WAITING", 0xd8301f, 0xffffff, 0x1f3f9a, 0, 3},
                                          {'t', "HALF PRICE TICKETS", "SHOWS * TOURS * CONCERTS", 0xd8301f, 0xffffff, 0xffe04a, 0, 2},
                                          {'t', "SHEET MUSIC CITY", "PIANOS * SCORES * LESSONS", 0x1c1c22, 0xf4f0e4, 0xc8a050, 3, 5},
                                          {'q', "HALLORAN & REED", "CLOTHIERS SINCE 1888", 0x1a2a22, 0xe8d8a0, 0xc8a050, 5, 5},
                                          {'q', "MAISON VERNET", "PARIS  NEW YORK  TOKYO", 0xece4d4, 0x2a2420, 0xc8a050, 5, 5},
                                          {'q', "ORSINO", "MILANO", 0x101012, 0xf4f0ec, 0x3a3a40, 5, 1},
                                          {'q', "KESTREL BOOKS", "NEW * RARE * CAFE UPSTAIRS", 0x1a3a4a, 0xf4ead0, 0xf28a30, 3, 5},
                                          {'q', "THE TOY COMPANY", "THREE FLOORS OF FUN", 0xd8301f, 0xffe04a, 0x1f5fae, 1, 3},
                                          {'m', "9TH AVE LOCKSMITH", "24 HR EMERGENCY  KEYS MADE", 0xf5c518, 0xb3141b, 0x111111, 0, 0},
                                          {'m', "PSYCHIC ADVISOR", "PALM * TAROT * $5 SPECIAL", 0x3a1a6a, 0xffd0ff, 0x58f0d0, 4, 1},
                                          {'m', "PETS OF MIDTOWN", "FISH * BIRDS * GROOMING", 0x1a7a6a, 0xffffff, 0xf5c518, 1, 4}};
    return f;
  }
  struct Show {
    const char *house, *title, *line;
    unsigned bg, fg, hot;
    int font;
  };  // theatres and what is on. None of these ever ran
  static const std::vector<Show> &shows() {
    static const std::vector<Show> s = {{"THE ALDRICH", "TAXI DANCER", "THE NEW MUSICAL * 11 GREAT NEW SONGS", 0xf5c518, 0x141414, 0xd8301f, 0},
                                        {"MERCER THEATRE", "GASLIGHT ALLEY", "A THRILLER IN TWO ACTS", 0x14182a, 0xf0dca0, 0xd8301f, 5},
                                        {"THE LYDIA", "OH, MR. BRIDGES!", "SEATS NOW THRU SPRING", 0xf4f0e4, 0xc21d1d, 0x1f3f9a, 3},
                                        {"BELLWETHER", "THE LAST LIGHTHOUSE", "\"I WEPT. TWICE.\"", 0x123a5a, 0xffffff, 0xffe04a, 1},
                                        {"THE CORMORANT", "KINGS OF CANARSIE", "A MUSICAL WITH ATTITUDE", 0xd8301f, 0xffffff, 0xffe04a, 0},
                                        {"THE PALISADE", "SWEET MARGUERITE", "THE CLASSIC RETURNS", 0xe5186f, 0xfff0f8, 0xffe04a, 4},
                                        {"HOLLIS THEATRE", "TWELVE ANGRY CATS", "THE FUR FLIES AGAIN", 0x101010, 0x60ff90, 0xffe04a, 2},
                                        {"THE VANTAGE", "DESERT RADIO", "LIMITED ENGAGEMENT", 0xf28a30, 0x2a1408, 0xffffff, 1}};
    return s;
  }
  struct Inn {
    const char *name;
    unsigned bg, fg;
    int font;
  };
  static const std::vector<Inn> &inns() {
    static const std::vector<Inn> s = {{"HOTEL WINTHROP", 0x14301f, 0xe8d8a0, 5},   {"THE BELCOURT", 0x4a1020, 0xf0dcb0, 5},
                                       {"HOTEL EDGEMONT", 0x101a3a, 0xff6a5a, 2},   {"MIDTOWN PLAZA INN", 0x1f5fae, 0xffffff, 1},
                                       {"THE COLLINS ARMS", 0x26262c, 0xf0d070, 5}, {"HOTEL ST. CLAIR", 0x8a1a1a, 0xffffff, 3}};
    return s;
  }
  static const char *face(int k) {
    const char *f[] = {F_COND, F_FUTURA, F_IMPACT, F_ROCK, F_BRUSH, F_COPPER};
    return f[k];
  }

  inline static std::vector<vec4> tFascia, tShow, tHouse, tInn, tInnUp, tAvName;
  inline static vec4 tStName[ST_HI + 1], tBwayName, tArrow[3], tBusLane, tRail, tGrate, tPark, tRates, tBank, tGarage, tBoards[6], tFireHouse, tFreight,
      tNoPark, tOneWayL, tNewsTop, tCoffee, tMags, tStation[ST_HI - ST_LO + 1], tShed, tHoist, tAutoBody, tMenuBoard, tNumber[6];
  void paintCity() { pack(&Kit::city_); }
  void city_(Sheet &A) {
    for (auto *v : {&tFascia, &tShow, &tHouse, &tInn, &tInnUp, &tAvName}) v->clear();
    for (auto &s : fascias())
      tFascia.push_back(A.add(504, 63, [&](Paint &p) {
        CGContextScaleCTM(p.g, 504 / 640.f, 504 / 640.f);
        p.w = 640;
        p.h = 80;
        const char *f = face(s.font);
        float tx = 320, mw = 600;
        p.all(s.bg);
        if (s.look == 0) p.frame(s.trim, 4, 5);
        if (s.look == 1) {
          p.fill(s.trim, 0, 0, 640, 3);
          p.fill(s.trim, 0, 77, 640, 3);
        }
        if (s.look == 2) {
          p.fill(s.trim, 0, 0, 640, 25);
        }
        if (s.look == 3)
          for (int i = 0; i < 3; i++) p.fill(s.trim, 0, i * 7.f, 640, 3.5f);
        if (s.look == 4) {
          p.disc(s.trim, 46, 40, 32);
          star(p, s.bg, 46, 40, 24, 6, .5f);
          tx = 360;
          mw = 520;
        }
        if (s.look == 5) p.fill(s.trim, 60, 24, 520, 2);
        if (s.look == 1) p.text(s.name, f, 60, tx + 2, 45, 0x000000, mw);
        p.text(s.name, f, 60, tx, 50, s.fg, mw, 0, s.trim, s.look == 0 && s.font < 3 ? 2.f : 0.f);
        p.text(s.sub, F_HELV, 17, tx, 13, s.look == 2 ? s.bg : s.fg, mw);
      }));
    const char *av[AV_N] = {"12 AV", "11 AV", "10 AV", "9 AV", "8 AV", "7 AV", "6 AV", "5 AV", "MADISON AV", "PARK AV", "LEXINGTON AV", "3 AV", "2 AV", "1 AV"};
    auto blade = [&](const char *t) {
      return A.add(244, 50, [&](Paint &p) {
        p.all(0x0d5c36);
        p.frame(0xffffff, 3, 2.5f);
        p.text(t, F_HELV, 34, 122, 25, 0xffffff, 226);
      });
    };
    for (auto a : av) tAvName.push_back(blade(a));
    tBwayName = blade("BROADWAY");
    for (int n = ST_LO; n <= ST_HI; n++) {
      char t[16];
      snprintf(t, 16, "%d ST", n);
      tStName[n] = blade(t);
    }
    for (int k = 0; k < 6; k++)
      tNumber[k] = A.add(244, 50, [&](Paint &p) {
        const char *t[] = {"1185", "340 WEST", "555", "ONE EAST", "228", "777 THIRD"};
        p.text(t[k], F_COPPER, 48, 122, 25, 0xd8b060, 236);
      });
    tRail = A.add(256, 100, [](Paint &p) {
      for (int i = 0; i <= 12; i++) p.fill(0x1d2322, i * 20.7f, 0, 7, 100);
      p.fill(0x1d2322, 0, 88, 256, 12);
      p.fill(0x1d2322, 0, 44, 256, 7);
      p.fill(0x1d2322, 0, 0, 256, 9);
    });
    tGrate = A.add(256, 100, [](Paint &p) {
      for (int i = 0; i < 8; i++) p.fill(0x23292a, 0, i * 13.f, 256, 7);
      for (int i = 0; i < 5; i++) p.fill(0x23292a, i * 61.f, 0, 10, 100);
    });
    tNoPark = A.add(70, 100, [](Paint &p) {
      p.all(0xf4f0e4);
      p.frame(0xc21d1d, 3, 4);
      p.text("NO", F_HELV, 24, 35, 78, 0xc21d1d, 54);
      p.text("PARKING", F_HELV, 14, 35, 56, 0xc21d1d, 58);
      p.text("8AM-6PM", F_HELV, 12, 35, 40, 0xc21d1d, 58);
      p.text("MON THRU FRI", F_HELV, 9, 35, 27, 0xc21d1d, 58);
      p.line(0xc21d1d, 14, 14, 56, 14, 3);
    });
    tOneWayL = A.add(330, 100, [](Paint &p) {
      p.all(0x101010);
      p.poly(0xffffff, {{318, 36}, {82, 36}, {82, 10}, {10, 50}, {82, 90}, {82, 64}, {318, 64}});
      p.text("ONE WAY", F_HELV, 24, 202, 50, 0x101010, 210);
    });
    tNewsTop = A.add(420, 40, [](Paint &p) {
      p.all(0x1c342c);
      p.text("NEWS * CANDY * LOTTO * COLD SODA", F_COND, 28, 210, 20, 0xf5c518, 400);
    });
    tCoffee = A.add(420, 100, [](Paint &p) {
      p.all(0xb3141b);
      p.fill(0xf5c518, 0, 0, 420, 8);
      p.text("COFFEE & DONUTS", F_ROCK, 46, 210, 64, 0xffffff, 396);
      p.text("BAGELS 75c   EGG ON A ROLL $1.50", F_HELV, 18, 210, 24, 0xf5e0a0, 396);
    });
    tMags = A.add(620, 300, [](Paint &p) {
      p.all(0x1c1612);
      static const unsigned bg[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0xf4f0e4, 0xe5186f, 0x1a7a3c, 0x222230, 0xf28a30, 0x9ad0e8, 0x6a2a7a};
      static const char *nm[] = {"TEMPO", "RIDE", "HOME", "VIBES", "CHEF", "DRIFT", "SOLO", "GLOSS", "PIXEL", "KNIT", "METRO", "BASS", "STARS"};
      Rng q(3);
      for (int j = 0; j < 5; j++)
        for (int i = 0; i < 13; i++) {
          float x = 3 + i * 47.5f, y = 3 + j * 60;
          unsigned c = bg[(i * 7 + j * 3) % 10];
          p.fill(c, x, y, 42, 55);
          if (q.chance(.6f)) {
            static const unsigned sk[] = {0xe8b890, 0x9a6040, 0x6a4028, 0xf0c8a8};
            p.fill(bg[(i + j * 5 + 4) % 10], x + 8, y, 26, 18);
            p.disc(sk[q.i(4)], x + 21, y + 26, 10);
            p.fill(0x2a1a14, x + 12, y + 32, 18, 6);
          } else {
            p.disc(bg[(i * 3 + j + 5) % 10], x + 21, y + 22, 14);
            p.fill(bg[(i + j) % 10], x + 6, y + 6, 30, 7);
          }
          p.text(nm[(i * 5 + j * 4) % 13], F_IMPACT, 13, x + 21, y + 47, c == 0xf4f0e4 || c == 0xf5c518 ? 0xb01020 : 0xffffff, 38);
        }
    });
    for (int n : {33, 34, 42, 47, 50, 51, 53, 57, 59})
      tStation[n - ST_LO] = A.add(500, 96, [&](Paint &p) {
        p.all(0x141414);
        p.fill(0xffffff, 0, 84, 500, 4);
        char t[24];
        snprintf(t, sizeof t, "%d Street", n);
        p.text(t, F_HELV, 52, 18, 44, 0xffffff, 290, -1);
        static const unsigned c[] = {0x1f5fae, 0x3a8a3c, 0xd8301f, 0xf28a30, 0x7a3a9a};
        for (int i = 0; i < 3; i++) {
          p.disc(c[(n + i) % 5], 340 + i * 56.f, 44, 24);
          char d[2] = {(char)('1' + (n * 3 + i * 2) % 9), 0};
          p.text(d, F_HELV, 36, 340 + i * 56.f, 44, 0xffffff);
        }
      });
    tShed = A.add(420, 100, [](Paint &p) {
      p.all(0x2f5a8a);
      p.text("POST NO BILLS", F_COND, 44, 130, 50, 0xffffff, 230);
      p.fill(0xf28a30, 262, 0, 158, 100);
      p.text("KELLER", F_IMPACT, 34, 341, 66, 0x141414, 140);
      p.text("SCAFFOLD & HOIST", F_HELV, 14, 341, 34, 0x141414, 144);
    });
    tHoist = A.add(420, 100, [](Paint &p) {
      p.all(0x3f6a4a);
      p.fill(0xffffff, 12, 12, 220, 76);
      p.text("DANGER", F_IMPACT, 40, 122, 62, 0xc21d1d, 200);
      p.text("HARD HAT AREA", F_HELV, 20, 122, 28, 0x141414, 200);
      p.fill(0xf5c518, 250, 12, 158, 76);
      p.text("SIDEWALK CLOSED", F_COND, 22, 329, 60, 0x141414, 150);
      p.text("USE OTHER SIDE", F_COND, 22, 329, 32, 0x141414, 150);
    });
    tMenuBoard = A.add(120, 100, [](Paint &p) {
      p.all(0x1c2a22);
      p.frame(0x7a5a34, 3, 6);
      p.text("TODAY", F_CHALK, 20, 60, 82, 0xf4f0e4, 90);
      for (int i = 0; i < 5; i++) p.fill(0xd8d0c0, 18, 64 - i * 11.f, 50 + (i * 17 % 34), 3);
      p.text("$9.95", F_CHALK, 18, 84, 14, 0xffe04a, 60);
    });
    tFreight = A.add(420, 72, [](Paint &p) {
      p.all(0xd8c8a4);
      p.frame(0x2c241c, 4, 4);
      p.text("FREIGHT ENTRANCE", F_ROCK, 38, 210, 44, 0x2c241c, 380);
      p.text("DELIVERIES 8 - 4   NO STANDING", F_HELV, 14, 210, 14, 0x2c241c, 380);
    });
    tFireHouse = A.add(420, 72, [](Paint &p) {
      p.all(0xb3141b);
      p.fill(0xf5c518, 0, 0, 420, 5);
      p.fill(0xf5c518, 0, 67, 420, 5);
      p.text("ENGINE 47   LADDER 20", F_ROCK, 38, 210, 36, 0xf5c518, 390);
    });
    tAutoBody = A.add(640, 72, [](Paint &p) {
      p.all(0xf5c518);
      p.fill(0x111111, 0, 0, 640, 8);
      p.text("WESTSIDE AUTO BODY & GLASS", F_COND, 46, 320, 42, 0x111111, 600);
    });
    tBank = A.add(480, 72, [](Paint &p) {
      p.all(0x14284a);
      star(p, 0xf0d070, 40, 36, 24, 8, .5f);
      p.text("HUDSON & EAST BANK", F_COPPER, 42, 270, 38, 0xf0dcb0, 390);
    });
    // the big page: marquees, hotels, hoardings, paint on the road
    for (auto &s : shows())
      tShow.push_back(A.add(500, 150, [&](Paint &p) {
        p.all(s.bg);
        p.fill(s.hot, 0, 0, 500, 30);
        p.text(s.title, face(s.font), 74, 250, 90, s.fg, 470, 0, s.hot, s.bg == 0x101010 ? 0.f : 2.f);
        p.text(s.line, F_HELV, 19, 250, 15, s.hot == 0xffe04a || s.hot == 0xffffff ? 0x141414 : 0xffffff, 470);
        for (int i = 0; i < 25; i++) {
          p.disc(0xfff0b0, 10 + i * 20.f, 144, 4);
          p.disc(0xfff0b0, 10 + i * 20.f, 35, 4);
        }
      }));
    auto upright = [&](const char *t, unsigned bg, unsigned fg, int font, int w, int h) {
      return A.add(w, h, [&](Paint &p) {
        p.all(bg);
        p.frame(fg, 5, 3);
        std::string s;
        for (const char *c = t; *c; c++)
          if (*c != '.') s += *c;
        float st = (h - 30.f) / s.size();
        for (size_t i = 0; i < s.size(); i++) {
          char c[2] = {s[i], 0};
          p.text(c, face(font), std::min(st * 1.12f, w * .80f), w * .5f, h - 15 - (i + .5f) * st, fg, w * .74f);
        }
      });
    };
    for (auto &s : shows()) {
      const char *n = !strncmp(s.house, "THE ", 4) ? s.house + 4 : s.house;
      std::string t(n);
      size_t q = t.find(" THEATRE");
      if (q != std::string::npos) t = t.substr(0, q);
      tHouse.push_back(upright(t.c_str(), s.hot == 0xffe04a ? 0x8a1420 : 0x141c3a, 0xffe9a8, 2, 76, 400));
    }
    for (auto &s : inns())
      tInnUp.push_back(
          upright(strstr(s.name, "HOTEL") || strstr(s.name, "INN") ? "HOTEL" : strrchr(s.name, ' ') + 1, s.bg, s.fg, s.font == 5 ? 2 : s.font, 76, 400));
    tPark = upright("PARK", 0xf5c518, 0x141414, 0, 100, 400);
    tGarage = upright("GARAGE", 0xd8301f, 0xffffff, 0, 76, 400);
    tArrow[0] = A.add(90, 400, [](Paint &p) {
      p.poly(0xe8e6de, {{45, 390}, {82, 270}, {8, 270}});
      p.fill(0xe8e6de, 33, 14, 24, 260);
    });
    for (int k = 0; k < 2; k++)
      tArrow[k + 1] = A.add(150, 400, [&](Paint &p) {
        if (k) {
          CGContextTranslateCTM(p.g, 150, 0);
          CGContextScaleCTM(p.g, -1, 1);
        }
        p.fill(0xe8e6de, 100, 14, 24, 210);
        p.poly(0xe8e6de, {{100, 224}, {124, 224}, {74, 316}, {58, 290}});
        p.poly(0xe8e6de, {{12, 300}, {74, 250}, {88, 366}});
      });
    for (auto &s : inns())
      tInn.push_back(A.add(500, 64, [&](Paint &p) {
        p.all(s.bg);
        p.frame(s.fg, 4, 2.5f);
        p.text(s.name, face(s.font), 44, 250, 33, s.fg, 460);
      }));
    tRates = A.add(250, 128, [](Paint &p) {
      p.all(0xf5c518);
      p.frame(0x141414, 4, 5);
      p.text("PARK", F_IMPACT, 40, 66, 92, 0x141414, 100);
      p.text("1/2 HR  $8.45", F_HELV, 19, 182, 104, 0x141414, 118);
      p.text("1 HR  $15.20", F_HELV, 19, 182, 80, 0x141414, 118);
      p.text("24 HR  $28.73", F_HELV, 19, 182, 56, 0x141414, 118);
      p.text("18.25% PARKING TAX NOT INCLUDED", F_HELV, 12, 125, 22, 0xb3141b, 230);
    });
    tBusLane = A.add(250, 128, [](Paint &p) {
      p.text("LANE", F_HELV, 62, 125, 98, 0xe8e6de, 236);
      p.text("BUS", F_HELV, 62, 125, 32, 0xe8e6de, 236);
    });
    const char *big[6][3] = {{"VOLT COLA", "WAKE UP, NEW YORK", ""},
                             {"AIR MERIDIAN", "LONDON $299", "every way."},
                             {"NIGHTHAWK", "THE NEW 2003 COUPE", "0-60 before the light changes"},
                             {"CHANNEL 6", "GOOD EVENING, GOTHAM", "weeknights at 11"},
                             {"FIZZ!", "LEMON SODA", "now with more lemon"},
                             {"KAGE", "KNOCKOFFS WON'T LAST", "watches"}};
    const unsigned bc[6][3] = {{0xc21d1d, 0xffffff, 0xffe04a}, {0x2f8fd0, 0xffffff, 0x14284a}, {0x14141a, 0xd8dce4, 0xf28a30},
                               {0x101a4a, 0xffe04a, 0xffffff}, {0xf5e04a, 0x1a7a3c, 0xffffff}, {0xe8e4dc, 0x141414, 0xc21d1d}};
    for (int k = 0; k < 6; k++)
      tBoards[k] = A.add(503, 229, [&](Paint &p) {
        CGContextScaleCTM(p.g, 503 / 660.f, 503 / 660.f);
        p.w = 660;
        p.h = 300;
        p.all(bc[k][0]);
        Rng r(k + 90);
        const unsigned a = bc[k][1], b = bc[k][2];
        if (k == 0) {
          for (int i = 0; i < 9; i++) p.disc(0xe85a4a, 440 + r.r(-160, 200), r.r(0, 300), r.r(10, 60), -1, .5f);
          p.fill(0x7a1010, 520, 30, 84, 220);
          p.disc(0x7a1010, 562, 250, 42, 14);
          p.fill(0xf4f0e4, 520, 100, 84, 70);
          p.text("VOLT", F_IMPACT, 34, 562, 134, 0xc21d1d, 78);
        }
        if (k == 1) {
          for (int i = 0; i < 14; i++) p.disc(0xffffff, r.r(0, 660), r.r(0, 90), r.r(30, 80), 24, .55f);
          p.poly(0xf4f8fc, {{330, 150}, {620, 196}, {648, 214}, {600, 220}, {330, 176}});
          p.poly(b, {{590, 214}, {640, 268}, {650, 266}, {632, 210}});
          p.poly(0xd8e0ea, {{440, 172}, {520, 100}, {546, 100}, {512, 184}});
        }
        if (k == 2) {
          p.fill(0x2a2a34, 0, 0, 660, 80);
          p.poly(0xb83020, {{250, 70}, {270, 112}, {360, 126}, {420, 168}, {530, 168}, {590, 122}, {636, 108}, {640, 70}});
          p.poly(0x1a2a3a, {{376, 126}, {428, 160}, {520, 160}, {566, 124}});
          for (float x : {340.f, 566.f}) {
            p.disc(0x0a0a0c, x, 70, 32);
            p.disc(0x9aa0a8, x, 70, 19);
          }
          p.fill(0xffe9a8, 630, 92, 14, 10);
        }
        if (k == 3) {
          for (int i = 0; i < 26; i++) {
            float x = i * 26.f, h = r.r(40, 150);
            p.fill(0x24327a, x, 0, 24, h);
            for (int j = 0; j < 8; j++) p.fill(0xffe9a8, x + 4 + (j % 2) * 9, 8 + (j / 2) * h * .22f, 5, 6, .7f);
          }
          p.disc(0xd8a888, 540, 150, 40, 52);
          p.fill(0x1c1c22, 478, 0, 124, 96);
          p.poly(0xf4f0e4, {{520, 96}, {560, 96}, {540, 40}});
          p.disc(0x3a2a1a, 540, 188, 42, 24);
        }
        if (k == 4) {
          p.disc(0xf0c010, 520, 140, 120);
          p.disc(0xfff6a0, 520, 140, 104);
          for (int i = 0; i < 9; i++) {
            float q = i * TAU / 9;
            p.line(0xf5e04a, 520, 140, 520 + cosf(q) * 100, 140 + sinf(q) * 100, 7);
          }
          for (int i = 0; i < 20; i++) p.ring(0xffffff, r.r(20, 640), r.r(10, 290), r.r(5, 14), 3);
        }
        if (k == 5) {
          p.disc(0x24262c, 520, 150, 112);
          p.disc(0xf4f0ea, 520, 150, 94);
          for (int i = 0; i < 12; i++) {
            float q = i * TAU / 12;
            p.line(0x24262c, 520 + cosf(q) * 78, 150 + sinf(q) * 78, 520 + cosf(q) * 88, 150 + sinf(q) * 88, i % 3 ? 3.f : 7.f);
          }
          p.line(0x24262c, 520, 150, 470, 190, 7);
          p.line(0x24262c, 520, 150, 570, 206, 5);
          p.line(0xc21d1d, 520, 150, 526, 80, 2.5f);
        }
        float tx = k == 2 ? 330 : 210;
        p.text(big[k][0], k == 5 ? F_COPPER : k == 4 ? F_BRUSH : F_IMPACT, k == 4 ? 150 : 96, tx, k == 2 ? 236 : 200, a, k == 2 ? 600 : 380);
        p.text(big[k][1], F_COND, 34, k == 2 ? 130 : 210, k == 2 ? 178 : 116, k == 4 ? a : b, k == 2 ? 230 : 380);
        p.text(big[k][2], F_MARK, 26, k == 2 ? 160 : 210, k == 2 ? 28 : 74, a, 360);
      });
  }
  // Shops that suit a trade list, dealt without repeats: the same order for a block every time, different next door.
  static int dealShop(const char *trades, int &hand, int salt) {
    const auto &f = fascias();
    int n = (int)f.size();
    for (int k = 0; k < n * 2; k++) {
      int i = (hand + salt * 29) % n;
      hand += 37;
      if (strchr(trades, f[i].trade)) return i;
    }
    return 0;  // 37 shares no factor with the list length
  }
  // ---- the street: kerbs, paint on the road, corner posts and everything that stands on the sidewalk ----
  bool farView = false;  // building the version seen from more than 150 m away
  // Flat polygon at height y with an optional kerb wall down to the road.
  void padPoly(const Poly &p, float y, Finish top, Finish side, float drop) {
    MB m = mb();
    m.st = top;
    bool cc = polyArea(p) > 0;
    uint32_t i0 = 0;
    for (size_t i = 0; i < p.size(); i++) {
      vec2 q = p[cc ? p.size() - 1 - i : i];
      uint32_t v = m.vert({q.x, y, q.y}, {0, 1, 0}, {q.x, q.y});
      if (!i) i0 = v;
    }
    for (uint32_t i = 1; i + 1 < p.size(); i++) m.tri(i0, i0 + i, i0 + i + 1);
    if (drop > 0) {
      m.st = side;
      for (size_t i = 0; i < p.size(); i++) {
        vec2 a = p[i], b = p[(i + 1) % p.size()];
        if (cc) std::swap(a, b);
        m.quad({a.x, y - drop, a.y}, {b.x, y - drop, b.y}, {b.x, y, b.y}, {a.x, y, a.y});
      }
    }
  }

  // The outline of a pad with its corners named, wound so that walking along it keeps the block on the left hand and the road on the right (normal n points at
  // the road).
  struct Side {
    vec2 a, b, d, n;
    float L, walk;
    int av, st;
    bool bway;
  };  // av or st: which avenue or street it faces, -1 if none
  static Poly wound(Poly p) {
    if (polyArea(p) > 0) std::reverse(p.begin(), p.end());
    return p;
  }
  static Poly tidy(const Poly &p) {
    Poly r;
    for (vec2 q : p)
      if (r.empty() || len(q - r.back()) > .05f) r.push_back(q);
    while (r.size() > 1 && len(r[0] - r.back()) < .05f) r.pop_back();
    return r;
  }
  static std::vector<Side> sides(const Poly &pad) {
    std::vector<Side> o;
    Poly p = wound(tidy(pad));
    for (size_t i = 0; i < p.size(); i++) {
      Side s;
      s.a = p[i];
      s.b = p[(i + 1) % p.size()];
      s.L = len(s.b - s.a);
      s.d = norm(s.b - s.a);
      s.n = {-s.d.y, s.d.x};
      s.av = s.st = -1;
      s.bway = false;
      vec2 m = (s.a + s.b) * .5f + s.n * 12.f;
      if (fabsf(s.n.x) > .995f) {
        s.walk = WALK_AV;
        s.av = (int)clampf(roundf((m.x - AV_X0) / AV_P), 0, AV_N - 1);
      } else if (fabsf(s.n.y) > .995f) {
        s.walk = WALK_ST;
        s.st = (int)clampf(roundf(47 - m.y / ST_P), ST_LO, ST_HI);
      } else {
        s.walk = BWAY_WALK;
        s.bway = true;
      }
      o.push_back(s);
    }
    return o;
  }
  static float walkDepth(vec2 n) { return fabsf(n.x) > .995f ? WALK_AV : fabsf(n.y) > .995f ? WALK_ST : BWAY_WALK; }

  // ---- corner posts and signals ----
  // Every signalled junction gets a mast arm on the far right corner for its avenue and street traffic, and one on the opposite corner when either road is
  // two-way. Otherwise two short poles repeat the signal.
  using SignalHead = KitSignalHead;  // p: middle of the housing (red .3 above it, green .3 below), n: the way it faces, phase: whose light it shows, walk: a WALK sign, for people going the
      // same way as that phase, post: foot of its pole
  struct Corner {
    int node;
    vec2 v, e0, e1;
    vec3 p;
    int sx, sz, kind;
    float yaw;
  };  // v: kerb corner, e0 e1: the ways along its two kerbs. kind: 0 plain, 1 mast arm, 2 mast arm mirrored, 3 short pole, 4 lamp with street names
  static std::vector<Corner> corners(const Block &b) {
    std::vector<Corner> o;
    for (auto &pad : b.pad) {
      auto s = sides(pad);
      for (size_t i = 0; i < s.size(); i++) {
        const Side &q = s[(i + s.size() - 1) % s.size()], &r = s[i];
        Corner c;
        c.v = r.a;
        c.e0 = q.d * -1.f;
        c.e1 = r.d;
        c.node = -1;
        float bd = 34;
        for (int k = 0; k < (int)gMap.node.size(); k++) {
          const Junction &j = gMap.node[k];
          if (j.p.x < SHORE_W) continue;
          float d = len(vec2{j.p.x, j.p.z} - c.v);
          if (d < bd) {
            bd = d;
            c.node = k;
          }
        }
        if (c.node < 0) continue;
        const Junction &j = gMap.node[c.node];
        c.sx = c.v.x > j.p.x ? 1 : -1;
        c.sz = c.v.y > j.p.z ? 1 : -1;
        float ang = dot(c.e0, c.e1), k = 1.35f * (ang > .3f ? 1.8f : 1);
        vec2 m = c.v + (c.e0 + c.e1) * k;
        c.p = {m.x, CURB, m.y};
        c.kind = 0;
        c.yaw = 0;
        bool dup = false;
        for (auto &a : o)
          if (a.node == c.node && a.sx == c.sx && a.sz == c.sz) {
            dup = true;
            if (bd < len(vec2{j.p.x, j.p.z} - a.v)) a = c;
          }
        if (!dup) o.push_back(c);
      }
    }
    for (auto &c : o) {
      const Junction &j = gMap.node[c.node];
      if (!j.signal) continue;
      int ax = 0, az = 0;
      bool two[2] = {false, false};
      for (int l : j.in) {
        vec3 d;
        gMap.at(l, gMap.lane[l].len, &d);
        if (gMap.lane[l].phase == 0) {
          int k = d.z > 0 ? 1 : -1;
          if (az && az != k) two[0] = true;
          if (!az) az = k;
        } else {
          int k = d.x > 0 ? 1 : -1;
          if (ax && ax != k) two[1] = true;
          if (!ax) ax = k;
        }
      }
      if (two[0]) az = -1;
      if (two[1]) ax = 1;
      if (!ax) ax = 1;
      if (!az) az = 1;
      bool far0 = c.sx == ax && c.sz == az, opp = c.sx == -ax && c.sz == -az;
      float arm = c.sx > 0 ? PI : 0;  // the arm reaches out over the avenue
      if (far0 || (opp && (two[0] || two[1]))) {
        c.yaw = arm;
        c.kind = (c.sx > 0) == (c.sz > 0) ? 1 : 2;
      } else if (opp)
        c.kind = 4;
      else if (!two[0] && !two[1]) {
        c.kind = 3;
        c.yaw = c.sx == ax ? (ax > 0 ? PI : 0) : (az > 0 ? -PI / 2 : PI / 2);
      } else
        c.kind = c.sx == ax ? 4 : 0;
    }
    return o;
  }
  // Lamp housings on the corner posts of a junction. The traffic system lights them.
  static void signalHeads(int node, std::vector<SignalHead> &out) {
    out.clear();
    const Junction &j = gMap.node[node];
    bool in[4] = {false, false, false, false};
    for (int l : j.in) {
      vec3 d;
      gMap.at(l, gMap.lane[l].len, &d);
      if (gMap.lane[l].phase == 0)
        in[d.z > 0] = true;
      else
        in[2 + (d.x > 0)] = true;
    }  // traffic heading -z, +z, -x, +x
    auto add = [&](const Corner &c, vec3 at, float face, bool walk, bool arm = false) {
      mat4 X = mAt(c.p, c.yaw);
      vec3 n = norm(flat(xdir(X, yawDir(face))));
      int ph = fabsf(n.z) > .7f ? 0 : 1;
      bool live = ph == 0 ? in[n.z < 0] : in[2 + (n.x < 0)];
      if (live || walk || arm) out.push_back({xform(X, at), n, ph, walk, c.p});
    };
    std::vector<int> seen;
    for (int dz = -1; dz <= 0; dz++)
      for (int dx = -1; dx <= 0; dx++) {
        const Block *b = gMap.blockAt(j.p.x + 20 + dx * 40, j.p.z + 20 + dz * 40);
        if (!b) continue;
        if (std::find(seen.begin(), seen.end(), b->id) != seen.end()) continue;
        seen.push_back(b->id);
        for (auto &c : corners(*b)) {
          if (c.node != node) continue;
          if (c.kind == 1 || c.kind == 2) {
            float s = c.kind == 1 ? PI / 2 : -PI / 2, z = c.kind == 1 ? .2f : -.2f;
            add(c, {6.1f, 5.05f, z}, s, false, true);
            add(c, {3.3f, 5.05f, z}, s, false, true);
            add(c, {.24f, 3.55f, 0}, 0, false);
            add(c, {0, 2.55f, z}, s, true);
          }
          if (c.kind == 3) {
            add(c, {.2f, 3.0f, 0}, 0, false);
            add(c, {.2f, 2.2f, 0}, 0, true);
          }
        }
      }
  }
  static void housing(MB &m, vec3 c, float yaw, bool walk) {  // yellow three-lamp signal, or a WALK box, facing yaw
    mat4 X = m.X;
    m.X = X * mAt(c, yaw);
    if (walk) {
      m.st = S(0xd8a010, M_PLAIN, .5f);
      m.box({-.06f, 0, 0}, {.09f, .17f, .17f});
      m.st = S(0x101214, M_PLAIN, .4f);
      m.box({.032f, 0, 0}, {.004f, .145f, .145f}, 1);
      m.X = X;
      return;
    }
    m.st = S(0xd8a010, M_PLAIN, .5f);
    m.box({-.09f, 0, 0}, {.10f, .47f, .17f});
    for (int i = -1; i <= 1; i++) {
      m.st = S(0x141618, M_PLAIN, .4f);
      m.cyl({.01f, i * .3f, 0}, {.02f, i * .3f, 0}, .12f, .12f, 12);
      m.st = S(0xb88808, M_PLAIN, .5f);
      for (int k = 0; k < 6; k++) {
        float a = PI * k / 6 - .1f, e = PI * (k + 1) / 6 + .1f;
        vec3 p{.01f, i * .3f + sinf(a) * .13f, cosf(a) * .13f}, q{.01f, i * .3f + sinf(e) * .13f, cosf(e) * .13f};
        m.quad(q, p, p + vec3{.17f, -.02f, 0}, q + vec3{.17f, -.02f, 0});
      }
    }
    m.X = X;
  }
  void mastArm(bool mirror) {  // pole with an arm over the avenue along +x; the heads look toward +z, or -z when mirrored
    MB m = mb();
    float s = mirror ? -1.f : 1.f;
    m.st = S(0x4a5250, M_METAL, .55f, 0, .3f);
    m.cyl({0, 0, 0}, {0, .55f, 0}, .17f, .15f, 12);
    m.cyl({0, .55f, 0}, {0, 6.3f, 0}, .10f, .075f, 10);
    m.ball({0, 6.3f, 0}, {.09f, .09f, .09f}, 8, 5);
    std::vector<vec3> arm;
    for (int i = 0; i <= 6; i++) {
      float t = i / 6.f;
      arm.push_back({t * 6.4f, 5.35f + .42f * sinf(t * PI * .55f), 0});
    }
    for (int i = 0; i < 6; i++) m.cyl(arm[i], arm[i + 1], .05f - i * .003f, .047f - i * .003f, 7, false);
    for (float x : {2.2f, 4.6f}) m.cyl({0, 6.2f, 0}, {x, 5.62f, 0}, .008f, .008f, 4, false);
    for (float x : {3.3f, 6.1f}) {
      m.st = S(0x4a5250, M_METAL, .55f, 0, .3f);
      m.cyl({x, 5.5f, s * .1f}, {x, 5.72f, 0}, .022f, .022f, 5, false);
      housing(m, {x, 5.05f, s * .2f}, s * PI / 2, false);
    }
    housing(m, {.24f, 3.55f, 0}, 0, false);
    housing(m, {0, 2.55f, s * .2f}, s * PI / 2, true);
    solid(SOL_CYL, {0, 0, 0}, {.13f, 0, .13f}, 0, 0, 6.2f, 6.2f, SF_METAL, true);
  }
  void shortSignal() {
    MB m = mb();
    m.st = S(0x4a5250, M_METAL, .55f, 0, .3f);
    m.cyl({0, 0, 0}, {0, .4f, 0}, .14f, .12f, 12);
    m.cyl({0, .4f, 0}, {0, 3.6f, 0}, .06f, .055f, 9);
    m.ball({0, 3.62f, 0}, {.07f, .07f, .07f}, 8, 5);
    housing(m, {.2f, 3.0f, 0}, 0, false);
    housing(m, {.2f, 2.2f, 0}, 0, true);
    m.st = S(0x9aa0a2, M_METAL, .5f, 0, .5f);
    m.box({.05f, 1.1f, .1f}, {.05f, .09f, .04f});
    solid(SOL_CYL, {0, 0, 0}, {.09f, 0, .09f}, 0, 0, 3.6f, 3.6f, SF_METAL, true);
  }
  // Heavy cast lamp standard at a corner with the street names on it. Not a prop: its signs are its own, and it stops a car.
  void cornerLamp(const Corner &c) {
    MB m = mb();
    m.X = mAt(c.p);
    Finish ir = S(0x3f4745, M_METAL, .55f, 0, .3f);
    m.st = ir;
    m.cyl({0, 0, 0}, {0, .18f, 0}, .26f, .24f, 8);
    m.cyl({0, .18f, 0}, {0, 1.0f, 0}, .19f, .13f, 8);
    m.cyl({0, 1.0f, 0}, {0, 8.4f, 0}, .10f, .065f, 10);
    vec2 out = norm((c.e0 + c.e1) * -1.f);
    vec3 o3{out.x, 0, out.y}, tip = vec3{0, 9.0f, 0} + o3 * 2.1f;
    m.cyl({0, 8.3f, 0}, tip, .04f, .032f, 7, false);
    m.roundBox(tip + o3 * .3f - vec3{0, .03f, 0}, {.32f, .08f, .32f}, .05f);
    m.st = S(0xffd9a0, M_GLOW, .5f, .5f);
    m.box(tip + o3 * .3f - vec3{0, .12f, 0}, {.22f, .02f, .22f});
    const Junction &j = gMap.node[c.node];
    int st = (int)roundf(47 - j.p.z / ST_P), av = (int)roundf((j.p.x - AV_X0) / AV_P);
    bool bw = fabsf(j.p.x - avX(clampi(av, 0, AV_N - 1))) > 3 || av < 0 || av >= AV_N;
    vec4 a = bw ? tBwayName : tAvName[av];
    vec3 ad = (bw ? vec3{BWAY_D.x, 0, BWAY_D.y} : vec3{0, 0, 1}) * (float)c.sz;
    auto blade = [&](float y, vec3 d, vec4 uv) {
      vec3 n = cross(d, vec3{0, 1, 0});
      m.st = S(0x0d5c36, M_PLAIN, .5f);
      vec3 p = d * .12f + vec3{0, y, 0};
      for (float s : {1.f, -1.f}) {
        vec3 q = p + n * (.012f * s) + (s < 0 ? d * .95f : vec3{});
        decal(m, q, d * (.95f * s), {0, .20f, 0}, uv);
      }
    };
    blade(3.15f, {c.sx * 1.f, 0, 0}, tStName[clampi(st, ST_LO, ST_HI)]);
    blade(3.42f, ad, a);
    for (int l : j.out)
      if (gMap.lane[l].phase == 1 && gMap.road[gMap.lane[l].road].back.empty()) {
        vec3 d;
        gMap.at(l, 0, &d);
        for (float q : {1.f, -1.f}) {
          vec3 n{0, 0, q}, r{q, 0, 0};
          decal(m, vec3{0, 2.62f, 0} + n * .11f - r * .45f, r * .9f, {0, .28f, 0}, dot(r, d) > 0 ? tOneWay : tOneWayL);
        }
        break;
      }
    solid(SOL_CYL, c.p, {.15f, 0, .15f}, 0, 0, 8, 8, SF_METAL, true);
  }
  static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

  // ---- what stands where along the kerbs. Pure data, so the traffic system can ask for the legal parking spaces of any block ----
  using Spot = KitSpot;  // a parking space: centre of the car on the road, heading. want: 0 anything, 1 a cab stand, 2 trucks loading, 3 a parking lot stall
  using Item = KitItem;
  using Cut = KitCut;  // stretch of kerb lowered for a crossing or a driveway
  static bool stationAt(int av, int n) {
    return ((av == A8 || av == A7) && (n == 34 || n == 42 || n == 50 || n == 59)) || (av == A8 && n == 50) ||
           (av == A6 && (n == 34 || n == 42 || n == 47 || n == 57)) || (av == ALEX && (n == 33 || n == 42 || n == 51 || n == 59)) || (av == A5 && n == 53);
  }
  // ---- the plan: which building stands on which lot. Pure data from the block number, shared by the near and far versions ----
  using Use = KitUse;
  using Face = KitFace;  // a wall against a neighbour, over the back yards, on a side street, on an avenue or Broadway
  using Tier = KitTier;  // one stack of floors; heights above the sidewalk
  using Lot = KitLot;  // G: height of the ground floor, F: of the others, H: roof. style: M_FACADE style or M_CURTAIN tint. main: the avenue is its front

  static float centre(float x, float z) {
    float a = (x - 790) / 430, b = (z + 130) / 620;
    return expf(-a * a - b * b);
  }  // 1 in the middle of the business district, 0 by the rivers
  static int useOf(char c) {
    const char *k = "TWLPAHOSMGBRCKQYF";
    const char *q = strchr(k, c);
    return q ? (int)(q - k) : 0;
  }  // plan letters in the order of Use
  // The mix along an avenue (a) or in the middle of a block (i).
  static const char *avenueMix(int a, int n) {
    switch (a) {
      case A12:
      case A11:
        return n > 53 ? "YYAGTPKR" : "YYGYTTKLRYF";
      case A10:
        return "TTTTRTAGTB";
      case A9:
        return "TTTTTTTRPBT";
      case A8:
        return n < 41 ? "LLHLTRBL" : n > 50 ? "THPAOTRB" : "TTRHOTTGH";
      case A7:
        return n < 41 ? "LLLLHLOB" : "HOSHOBTR";
      case A6:
        return n < 41 ? "LLOOLRB" : "SSSSOSH";
      case A5:
        return "OOOOBOPOR";
      case AMAD:
        return "OOOOSHOB";
      case APARK:
        return n > 45 ? "SSSSOSH" : "OOPOSPH";
      case ALEX:
        return "HOSPOHTB";
      case A3:
        return "SSASTASR";
      case A2:
        return "TTATTPTBT";
      default:
        return "AAPATSA";
    }
  }
  static const char *middleMix(int i, int n) {
    float x = avX(i) + 88;
    if (n >= ST_HI) return "WWPWAWPW";
    switch (districtAt({x, 0, stZ(n) - 38})) {
      case DS_PIERS:
      case DS_HELLS:
        return i == A12 ? "YYGTYKYL" : i == A11 ? "TTYGTYKTF" : i == A10 ? "TTTWTTTGKTWC" : "TTTWTTWGLTKF";
      case DS_GARMENT:
        return "LLLLLLGLHLKLC";
      case DS_THEATER:
        return "MMHTWTWMGOHTC";
      case DS_MIDTOWN:
        return "OOHWOSGOQWOLC";
      case DS_TURTLE:
        return "WWWPWAWWTGF";
      case DS_UPPER:
        return "WWPWAWPW";
      default:
        return i == A3 || i >= A2 ? "TWTWAWTPGF" : "OPWWHAGSOQC";
    }
  }
  static std::vector<uint8_t> faces(const Poly &q, const std::vector<Side> &yard) {  // which kind of wall each edge is, by the building line it lies on
    std::vector<uint8_t> f;
    for (size_t i = 0; i < q.size(); i++) {
      vec2 a = q[i], b = q[(i + 1) % q.size()], m = (a + b) * .5f, d = norm(b - a), n{-d.y, d.x};
      uint8_t k = fabsf(n.y) > .995f ? FC_REAR : FC_PARTY;
      for (auto &s : yard)
        if (dot(n, s.n) > .999f && fabsf(dot(m - s.a, s.n)) < .08f) k = s.st >= 0 && !s.bway ? FC_STREET : FC_AVENUE;
      f.push_back(k);
    }
    return f;
  }
  static Lot makeLot(const Poly &raw, int use, const std::vector<Side> &yard, Rng &r) {
    Lot o;
    o.p = wound(tidy(raw));
    o.face = faces(o.p, yard);
    o.use = use;
    o.seed = r.i(60);
    o.style = 0;
    o.corner = false;
    o.main = false;
    int fr = 0;
    for (auto f : o.face) {
      if (f >= FC_STREET) fr++;
      o.main |= f == FC_AVENUE;
    }
    o.corner = fr > 1;
    vec2 c{0, 0};
    for (vec2 q : o.p) c = c + q * (1.f / o.p.size());
    float k = centre(c.x, c.y), A = fabsf(polyArea(o.p));
    auto pick = [&](std::initializer_list<unsigned> l) { return *(l.begin() + r.i((int)l.size())); };
    o.G = 4.3f;
    o.F = 3.4f;
    o.mat = M_FACADE;
    o.wall = 0x8a4a36;
    o.trim = 0xa89c88;
    o.floors = 1;
    float setK = 0;
    bool plaza = false;
    switch (use) {
      case US_TENEMENT:
        o.floors = 3 + r.i(3);
        if (o.main) o.floors = 4 + r.i(2);
        o.style = r.chance(.25f) ? 7 : 0;
        o.wall = pick({0x7a3c2e, 0x8a4a36, 0x6e3a30, 0x9a5a40, 0xa8765a, 0xb89a78, 0x5c3630, 0xc0ae94, 0x8c5a48, 0x94867a, 0x7c4a3a});
        o.trim = pick({0xc8b8a0, 0x4a3a34, 0x2f5a4a, 0xa89c88, 0xd8ccb4, 0x6a2a24});
        break;
      case US_BROWNSTONE:
        o.floors = 2 + r.i(3);
        o.G = 4.1f;
        o.style = 7;
        o.wall = pick({0x6a4434, 0x5c3a2e, 0x7a5040, 0x8a6a58, 0xb8a890, 0x6e4238, 0x9a8878});
        o.trim = pick({0x5a3a2e, 0x8a6a58, 0xb0a08c, 0x3a2a24});
        break;
      case US_LOFT:
        o.floors = 6 + r.i(7) + (o.main ? 3 : 0) + (int)(k * 6);
        o.G = 5;
        o.style = 6;
        o.wall = pick({0x8a6a50, 0xa08468, 0x7a5040, 0x9c9080, 0xb0a288, 0x8c7460, 0x6e5a4c, 0xc0b298});
        o.trim = pick({0xb8ac98, 0x9a8c78, 0xc8bca4});
        setK = o.floors > 10 ? 4 : 0;
        break;
      case US_PREWAR:
        o.floors = 8 + r.i(7) + (int)(k * 3);
        o.style = r.chance(.5f) ? 1 : 7;
        o.wall = o.style == 1 ? pick({0xc0b49c, 0xa88e74, 0x9a9890, 0xd0c8b6}) : pick({0x7a4636, 0x8a5844, 0x6a4238, 0x946450});
        o.trim = 0xc4b8a0;
        o.G = 4.6f;
        setK = o.floors > 11 && A > 420 ? 3 : 0;
        break;
      case US_POSTWAR:
        o.floors = 14 + r.i(14) + (int)(k * 6);
        if (A < 380) o.floors = std::min(o.floors, 14);
        o.style = 2;
        o.wall = pick({0xd4d0c4, 0xb2b6b2, 0xb8a890, 0xa87a62, 0xcac6bc});
        o.trim = 0xd8d4cc;
        o.G = 4.4f;
        plaza = r.chance(.3f) && A > 800;
        break;
      case US_HOTEL:
        o.floors = 9 + r.i(9) + (int)(k * 14);
        o.style = pick({1, 1, 3, 4, 7});
        o.wall = o.style == 7 ? pick({0x7a4636, 0x8a5844}) : pick({0xb8ac94, 0xcfc9ba, 0x9c8474, 0x8e8c86});
        o.trim = 0xc8bca4;
        o.G = 5.2f;
        setK = o.floors > 13 && A > 420 ? 3.5f : 0;
        break;
      case US_OFFICE:
        o.floors = 11 + r.i(9) + (int)(k * 24);
        if (A < 420) o.floors = std::min(o.floors, 16);
        o.style = pick({1, 3, 3, 1, 4, 7});
        o.wall = o.style == 7 ? pick({0x7a4636, 0x84604c}) : pick({0xb4a890, 0x9ea09c, 0x8a7c6a, 0xd2cdbf, 0x9c7c68, 0xc9b68e});
        o.trim = 0xc0b49c;
        o.G = 5.4f;
        setK = o.floors > 12 && A > 420 ? 4 : 0;
        break;
      case US_SLAB:
        o.floors = 14 + r.i(10) + (int)(k * 22);
        if (A < 520) o.floors = std::min(o.floors, 20);
        o.G = 6;
        if (r.chance(.72f)) {
          o.mat = M_CURTAIN;
          o.F = 3.9f;
          o.style = pick({0, 1, 2, 3, 4, 5, 3, 2});
          o.wall = pick({0x6a7478, 0x4a4038, 0x9aa2a6, 0x2a2c30});
        } else {
          o.style = r.chance(.5f) ? 5 : 4;
          o.wall = pick({0xb0aca2, 0x9a968c, 0xc0bcb2, 0x8c8478});
        }
        o.trim = 0xa8a8a4;
        plaza = A > 900 && r.chance(.6f);
        break;
      case US_THEATRE:
        o.floors = 3;
        o.G = 5;
        o.style = 1;
        o.wall = pick({0xb8a888, 0xa8907a, 0x8a5844, 0xc4b498});
        o.trim = 0xd0c4a8;
        break;
      case US_GARAGE:
        o.floors = 3 + r.i(5);
        o.G = 4.6f;
        o.style = 4;
        o.wall = pick({0xa8a49a, 0x9a8a78, 0xb0a890});
        o.trim = 0x8c8880;
        break;
      case US_BANK:
        o.floors = 2 + r.i(2);
        o.G = 6;
        o.style = 1;
        o.wall = pick({0xc8c0ac, 0xb8b0a0, 0xd0c8b4});
        o.trim = 0xd8d0bc;
        break;
      case US_RETAIL:
        o.floors = r.i(2);
        o.style = 5;
        o.wall = pick({0xb0a898, 0x8c7a68, 0xc8c0b0, 0x6e6a66});
        o.trim = 0xb8b0a0;
        break;
      case US_SHED:
        o.floors = r.i(3);
        o.G = 5.2f;
        o.style = 6;
        o.wall = pick({0x8a5a44, 0x9a8a74, 0x7a7068, 0xa87a5a, 0x6e4a3c});
        o.trim = 0x9a9080;
        break;
      case US_FIRE:
        o.floors = 2;
        o.G = 4.8f;
        o.style = 7;
        o.wall = 0x8a3a2c;
        o.trim = 0xd0c4ac;
        break;
      case US_SITE:
        o.floors = 7 + r.i(9);
        o.style = 4;
        o.wall = 0x9a948a;
        break;
      default:
        o.floors = -1;
        break;
    }
    if (use == US_PARKING || use == US_POCKET) {
      o.G = o.H = 0;
      return o;
    }
    o.H = o.G + o.floors * o.F + (o.mat == M_CURTAIN ? .3f : .15f);
    if (use == US_RETAIL && !o.floors) o.H = o.G + .6f;
    if (use == US_SITE) {
      o.H = o.G + o.floors * o.F;
      return o;
    }
    auto addTier = [&](const Poly &p, float y0, float y1) {
      Tier t;
      t.p = wound(tidy(p));
      t.y0 = y0;
      t.y1 = y1;
      for (size_t i = 0; i < t.p.size(); i++) {
        vec2 d = norm(t.p[(i + 1) % t.p.size()] - t.p[i]);
        uint8_t f = FC_PARTY;
        for (size_t j = 0; j < o.p.size(); j++)
          if (dot(d, norm(o.p[(j + 1) % o.p.size()] - o.p[j])) > .999f) f = o.face[j];
        t.face.push_back(f);
      }
      o.tier.push_back(t);
    };
    auto cutBack = [&](float front, float side) {
      return insetPoly(o.p, [&](vec2 n) {
        float d = side;
        for (size_t j = 0; j < o.p.size(); j++) {
          vec2 e = norm(o.p[(j + 1) % o.p.size()] - o.p[j]);
          if (dot(n, {-e.y, e.x}) > .999f) d = o.face[j] >= FC_STREET ? front : o.face[j] == FC_REAR ? front * .8f : side;
        }
        return d;
      });
    };
    auto fy = [&](int f) { return o.G + f * o.F; };
    auto fits = [&](const Poly &p, float a) {
      if (p.size() < 3 || p.size() > 6 || fabsf(polyArea(p)) < a) return false;
      vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
      for (vec2 q : p) {
        lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
        hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
      }
      return hi.x - lo.x > 9 && hi.y - lo.y > 9;
    };
    if (plaza) {
      Poly t = cutBack(7.5f, 2.5f);
      if (fits(t, 380)) {
        addTier(t, 0, o.H);
        return o;
      }
    }                // a slab standing back on its plaza
    if (setK > 0) {  // wedding cake: the higher, the further back
      int f1 = std::min(o.floors - 2, 7 + r.i(5)), f2 = f1 + std::max(2, (int)((o.floors - f1) * r.r(.35f, .6f)));
      Poly a = cutBack(setK, r.chance(.6f) ? 0 : setK * .6f), b = cutBack(setK * 2 + 1, setK * .9f), c = cutBack(setK * 3.2f + 1, setK * 1.8f);
      addTier(o.p, 0, fits(a, 150) ? fy(f1) : o.H);
      if (fits(a, 150)) {
        bool more = fits(b, 150) && f2 < o.floors - 1;
        addTier(a, fy(f1), more ? fy(f2) : o.H);
        if (more) {
          int f3 = f2 + (o.floors - f2) * 2 / 3;
          bool top = fits(c, 150) && o.floors - f3 > 2 && f3 > f2 + 1;
          addTier(b, fy(f2), top ? fy(f3) : o.H);
          if (top) addTier(c, fy(f3), o.H);
        }
      }
      return o;
    }
    addTier(o.p, 0, o.H);
    return o;
  }
  static float usual(int use) {
    static const float w[] = {7.6f, 6.4f, 19, 22, 30, 24, 28, 38, 27, 20, 18, 14, 30, 22, 17, 24, 10};
    return w[use];
  }  // usual width of a lot on the street
  static std::vector<Lot> plan(const Block &b) {
    if (b.special == BK_SKATE) return skateLots(b.n);
    if (b.special != BK_CITY) return {};
    std::vector<Lot> out;
    Rng r(b.id * 97 + 11);
    int count[32] = {};
    auto once = [&](int u, int alt) {
      int lim = u == US_THEATRE ? 4 : u == US_GARAGE || u == US_BANK || u == US_FIRE || (u >= US_SITE && u != US_SHED) ? 1 : 99;
      return count[u]++ < lim ? u : alt;
    };
    for (auto &pad : b.pad) {
      Poly in = wound(tidy(insetPoly(pad, walkDepth)));
      if (in.size() < 3 || fabsf(polyArea(in)) < 40) continue;
      auto yard = sides(in);
      vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
      for (vec2 q : in) {
        lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
        hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
      }
      float dz = hi.y - lo.y, W = fabsf(polyArea(in)) / dz;
      int alt = b.i <= A9 || b.i >= A2 ? US_TENEMENT : b.n < 41 ? US_LOFT : US_OFFICE;
      auto put = [&](const Poly &p, int u) {
        if (p.size() < 3 || fabsf(polyArea(p)) < 24) return;
        if (fabsf(polyArea(p)) < 90 && u != US_TENEMENT && u != US_BROWNSTONE) u = US_RETAIL;
        out.push_back(makeLot(p, u, yard, r));
      };
      auto west = std::max_element(yard.begin(), yard.end(), [](const Side &p, const Side &q) { return -p.n.x * p.L < -q.n.x * q.L; }),
           east = std::max_element(yard.begin(), yard.end(), [](const Side &p, const Side &q) { return p.n.x * p.L < q.n.x * q.L; });
      // Cuts one end of the pad off as a row of lots facing the avenue and returns what is left.
      auto endRow = [&](const Poly &from, const Side &s, float deep, const char *mix) {
        vec2 q = s.a - s.n * deep;
        Poly strip = clipPoly(from, q, s.n), rest = clipPoly(from, q, s.n * -1.f);
        int u = once(useOf(mix[r.i((int)strlen(mix))]), alt);
        float z0 = std::min(s.a.y, s.b.y), z1 = std::max(s.a.y, s.b.y);
        if (z1 - z0 < 14) {
          put(strip, u);
          return rest;
        }
        std::vector<float> cut;
        std::vector<int> use = {u};
        float z = z0;
        bool whole = (u == US_SLAB || u == US_POSTWAR) && r.chance(.75f);
        while (!whole) {
          float w = usual(use.back()) * r.r(.8f, 1.2f);
          if (use.back() == US_TENEMENT) w = r.r(6.8f, 8.6f);
          if (z + w > z1 - 7) break;
          z += w;
          cut.push_back(z);
          use.push_back(once(r.chance(use.back() == US_TENEMENT ? .72f : .25f) ? use.back() : useOf(mix[r.i((int)strlen(mix))]), alt));
        }
        float a = lo.y - 9;
        for (size_t k = 0; k < use.size(); k++) {
          float e = k < cut.size() ? cut[k] : hi.y + 9;
          put(clipPoly(clipPoly(strip, {0, a}, {0, 1}), {0, e}, {0, -1}), use[k]);
          a = e;
        }
        return rest;
      };
      const char *mw = west->av >= 0 ? avenueMix(west->av, b.n)
                       : b.n < 41    ? "LLLOLB"
                                     : "HOSROHBT",
                 *me = east->av >= 0 ? avenueMix(east->av, b.n)
                       : b.n < 41    ? "LLLOLB"
                                     : "HOSROHBT",
                 *mm = middleMix(b.i, b.n);
      if (W < 16) {
        put(in, US_RETAIL);
        continue;
      }
      if (W < 44) {
        float zc = lerp(lo.y, hi.y, r.r(.42f, .58f));
        put(clipPoly(in, {0, zc}, {0, -1}), once(useOf(mw[r.i((int)strlen(mw))]), alt));
        put(clipPoly(in, {0, zc}, {0, 1}), once(useOf(me[r.i((int)strlen(me))]), alt));
        continue;
      }
      auto deepOf = [&](const char *m) { return strchr(m, 'S') && W > 100 ? r.r(34, 42) : strchr(m, 'O') ? r.r(27, 33) : r.r(23, 27); };
      float dw = std::min(deepOf(mw), W * .42f), de = std::min(deepOf(me), W * .42f);
      Poly mid = endRow(endRow(in, *west, dw, mw), *east, de, me);
      if (mid.size() < 3) continue;
      // the middle: two rows back to back, with a through lot now and then
      float xa = -1e9f, xb = 1e9f;
      for (vec2 q : mid) {
        if (q.x < (lo.x + hi.x) * .5f)
          xa = std::max(xa, q.x);
        else
          xb = std::min(xb, q.x);
      }
      const float zn = lerp(lo.y, hi.y, .5f);
      float x = -1e9f, at = xa;
      int nm = (int)strlen(mm);
      const bool low = strchr(mm, 'W') || strchr(mm, 'Y');
      auto slice = [&](const Poly &p, float a, float e) { return clipPoly(clipPoly(p, {a, 0}, {1, 0}), {e, 0}, {-1, 0}); };
      while (x < xb) {
        int u = useOf(mm[r.i(nm)]);
        bool through =
            (u == US_SLAB || u == US_OFFICE || u == US_HOTEL || u == US_POSTWAR || u == US_THEATRE || u == US_SITE) && r.chance(u == US_THEATRE ? .4f : .55f);
        float w = through ? usual(u) * r.r(.9f, 1.25f) : r.r(30, 48), e = at + w;
        if (xb - e < 20) e = 1e9f;
        if (through) {
          u = once(u, alt);
          put(slice(mid, x, e), u);
        } else
          for (int side = 0; side < 2; side++) {
            float deep = low ? r.r(15.5f, 18.5f) : r.r(20, 24);
            Poly row = clipPoly(slice(mid, x, e), {0, side ? hi.y - deep : lo.y + deep}, {0, side ? 1.f : -1.f});
            float p = x, q = at, end = std::min(e, xb);
            int v = useOf(mm[r.i(nm)]);
            for (int guard = 0; guard < 12; guard++) {
              v = once(v, alt);
              float lw = usual(v) * r.r(.88f, 1.15f), t = q + lw;
              if (v == US_TENEMENT || v == US_BROWNSTONE) t = q + r.r(6, 8);
              if (end - t < 6) t = e;
              Poly lot = slice(row, p, t);
              if (v == US_TENEMENT || v == US_BROWNSTONE || r.chance(.6f))
                put(lot, v);
              else {
                Poly dp = clipPoly(slice(mid, p, t), {0, side ? zn + .6f : zn - .6f}, {0, side ? 1.f : -1.f});
                put(dp, v);
              }
              if (t >= e) break;
              p = q = t;
              if (!r.chance(v == US_TENEMENT || v == US_BROWNSTONE ? .78f : .3f)) v = useOf(mm[r.i(nm)]);
            }
          }
        x = at = e;
      }
    }
    expose(out);
    return out;
  }
  static void expose(std::vector<Lot> &out) {  // walls that no neighbour covers look over a yard and get windows
    for (auto &l : out)
      for (size_t i = 0; i < l.p.size(); i++)
        if (l.face[i] == FC_PARTY) {
          vec2 a = l.p[i], d = norm(l.p[(i + 1) % l.p.size()] - a), m = (a + l.p[(i + 1) % l.p.size()]) * .5f + vec2{-d.y, d.x} * .8f;
          bool hid = false;
          for (auto &q : out)
            if (&q != &l && q.H > 0 && inside(q.p, m)) hid = true;
          if (!hid) {
            l.face[i] = FC_REAR;
            for (auto &t : l.tier)
              for (size_t k = 0; k < t.p.size(); k++)
                if (dot(norm(t.p[(k + 1) % t.p.size()] - t.p[k]), d) > .999f) t.face[k] = FC_REAR;
          }
        }
  }
  static bool inside(const Poly &p, vec2 q) {
    for (size_t i = 0; i < p.size(); i++) {
      vec2 e = p[(i + 1) % p.size()] - p[i], v = q - p[i];
      if (e.x * v.y - e.y * v.x > 0) return false;
    }
    return p.size() > 2;
  }  // for outlines wound the way lots are

  // ---- the ground floor, cut into modules along each street front ----
  enum ModKind { MD_WALL, MD_SHOP, MD_OLD, MD_DOOR, MD_STOOP, MD_LOBBY, MD_APT, MD_HOTEL, MD_DOCK, MD_THEATRE, MD_GARAGE, MD_BANK, MD_GATE, MD_FIRE };
  struct Module {
    int kind;
    float x, w;
    int art;
  };                                                                                    // art: which sign, show, hotel...
  static bool drives(int k) { return k == MD_GARAGE || k == MD_GATE || k == MD_FIRE; }  // needs a lowered kerb
  static const char *tradesAt(vec2 c, bool ave) {                                       // what is sold around here
    int av = (int)clampf(roundf((c.x - AV_X0) / AV_P), 0, AV_N - 1), d = districtAt({c.x, 0, c.y});
    if (d == DS_GARMENT) return ave && av == A8 ? "dpfsvemy" : "ffffodym";
    if (d == DS_THEATER) return ave ? "ssterydvpxc" : "rrbbtyr";
    if (d == DS_MIDTOWN) return av == A5 || av == AMAD ? "qqqcjhx" : "yydoxqqjcr";
    if (av == A8) return "svdpebtsy";
    if (av == A9 || av == A10) return "gdprbbrlnxm";
    if (av <= A11) return "dbm";
    if (av >= A2) return "bbrrdnlyxmp";
    return ave ? "ydoxrnjhec" : "rrybl";
  }
  static std::vector<Module> modules(const Lot &l, size_t e, int salt) {
    std::vector<Module> o;
    vec2 a = l.p[e], c = l.p[(e + 1) % l.p.size()];
    const float w = len(c - a);
    bool ave = l.face[e] == FC_AVENUE;
    Rng r(l.seed * 131 + salt * 7 + (int)e * 17 + (int)(a.x * 3 + a.y));
    vec2 mid = (a + c) * .5f;
    const char *tr = tradesAt(mid, ave);
    int hand = r.i(89);
    float x = 0;
    auto put = [&](int k, float mw, int art = 0) {
      o.push_back({k, x, mw, art});
      x += mw;
    };
    auto deep = [&](float x0, float x1) {
      vec2 d = norm(c - a), n{-d.y, d.x};
      return inside(l.p, a + d * (x0 + .1f) - n * 4.f) && inside(l.p, a + d * (x1 - .1f) - n * 4.f);
    };  // room for a modelled interior
    auto shopsTo = [&](float end, float pitch, const char *t) {
      float W = end - x;
      if (W < 2.6f) {
        if (W > .05f) put(MD_WALL, W);
        return;
      }
      int n = std::max(1, (int)roundf(W / pitch));
      float q = W / n;
      for (int i = 0; i < n; i++) {
        static const char *old = "dopevcolxoxmnodyhjnqxgf";
        int k = r.i(23);
        if (q > 5.4f && q < 9.5f && r.chance(.26f) && strchr(t, old[k]) && deep(x, x + q))
          put(MD_OLD, q, k);
        else
          put(MD_SHOP, q, dealShop(t, hand, salt));
      }
    };
    auto wallTo = [&](float end) {
      if (end - x > .05f) put(MD_WALL, end - x);
    };
    if (w < 1.2f) {
      put(MD_WALL, w);
      return o;
    }
    // on a side street the shops of a corner building stop a few metres round the corner
    bool cornerSide = l.corner && !ave && l.main, first = cornerSide && l.face[(e + l.p.size() - 1) % l.p.size()] == FC_AVENUE;
    if (cornerSide && w > 12 && l.use != US_THEATRE && l.use != US_BANK && l.use != US_RETAIL && l.use != US_SLAB) {
      float sw = std::min(w * .35f, r.r(5, 7));
      int extra = l.use == US_LOFT || (l.use == US_OFFICE && r.chance(.6f)) ? (r.chance(.5f) ? MD_DOCK : MD_GATE)
                  : l.use == US_PREWAR || l.use == US_POSTWAR               ? MD_APT
                  : l.use == US_GARAGE                                      ? MD_GARAGE
                  : l.use == US_HOTEL                                       ? MD_LOBBY
                                                                            : MD_DOOR;
      float ew = extra == MD_DOOR ? 1.8f : extra == MD_APT ? 5 : extra == MD_GATE ? 5 : 7;
      ew = std::min(ew, w - sw - 1);
      if (first) {
        shopsTo(sw, 6, tr);
        wallTo(lerp(sw, w - ew, r.r(.4f, 1)));
        put(extra, ew);
        wallTo(w);
      } else {
        wallTo(lerp(0, w - sw - ew, r.r(0, .6f)));
        put(extra, ew);
        wallTo(w - sw);
        shopsTo(w, 6, tr);
      }
      return o;
    }
    switch (l.use) {
      case US_TENEMENT:
        if (ave || r.chance(.30f)) {
          bool lf = r.chance(.5f);
          if (lf) put(MD_DOOR, 1.7f);
          shopsTo(lf ? w : w - 1.7f, 6.4f, tr);
          if (!lf) put(MD_DOOR, w - x);
        } else if (w > 6.6f && w < 9.5f && r.chance(.55f))
          put(MD_STOOP, w);
        else {
          float q = r.r(.2f, .6f) * (w - 2);
          wallTo(q);
          put(MD_DOOR, 1.8f);
          wallTo(w);
        }
        break;
      case US_BROWNSTONE:
        if (w > 5.6f && w < 9.5f && r.chance(.74f))
          put(MD_STOOP, w);
        else if (r.chance(.5f))
          put(MD_SHOP, w, dealShop("rbynl", hand, salt));
        else {
          wallTo(w * .3f);
          put(MD_DOOR, 1.8f);
          wallTo(w);
        }
        break;
      case US_LOFT: {
        float dk = w > 13 && !ave ? 7 : 0, lb = w > 10 ? 3.4f : 0;
        if (dk > 0 && r.chance(.5f)) {
          put(r.chance(.6f) ? MD_DOCK : MD_GATE, dk);
          dk = 0;
        }
        shopsTo(x + (w - x - dk - lb) * .5f, 6, tr);
        if (lb > 0) put(MD_LOBBY, lb, r.i(6));
        shopsTo(w - dk, 6, tr);
        if (dk > 0) put(r.chance(.6f) ? MD_DOCK : MD_GATE, dk);
      } break;
      case US_PREWAR:
      case US_POSTWAR: {
        float lb = std::min(w, l.use == US_PREWAR ? 5.f : 8.f);
        if (ave && l.corner)
          shopsTo(w, 6.6f, tr);
        else if (ave) {
          shopsTo((w - lb) * .5f, 6.6f, tr);
          put(MD_APT, lb, r.i(6));
          shopsTo(w, 6.6f, tr);
        } else {
          wallTo((w - lb) * .5f);
          put(MD_APT, lb, r.i(6));
          wallTo(w);
        }
      } break;
      case US_HOTEL: {
        float lb = std::min(w, 9.5f);
        int k = (l.seed + salt) % 6;
        shopsTo((w - lb) * .5f, 7, "rbytr");
        put(MD_HOTEL, lb, k);
        shopsTo(w, 7, "rbsyr");
      } break;
      case US_OFFICE: {
        float lb = std::min(w, w > 24 ? 9.f : 6.f);
        if (ave)
          shopsTo((w - lb) * .5f, 7.2f, tr);
        else
          wallTo((w - lb) * (r.chance(.5f) ? .5f : .2f));
        put(MD_LOBBY, lb, r.i(6));
        if (ave)
          shopsTo(w, 7.2f, tr);
        else if (w - x > 8) {
          wallTo(w - 6);
          put(r.chance(.5f) ? MD_GATE : MD_DOCK, 6);
        } else
          wallTo(w);
      } break;
      case US_SLAB: {
        int n = std::max(1, (int)roundf(w / 9));
        for (int i = 0; i < n; i++) put(MD_LOBBY, w / n, i == n / 2 ? r.i(6) : -1);
      } break;
      case US_THEATRE:
        if (w < 11)
          shopsTo(w, 6, "t");
        else {
          float tw = std::min(w, 20.f);
          wallTo((w - tw) * .5f);
          put(MD_THEATRE, tw, (l.seed + salt) % 8);
          wallTo(w);
        }
        break;
      case US_GARAGE: {
        float g = std::min(w, 8.f);
        bool lf = r.chance(.5f);
        if (!lf) wallTo(w - g);
        put(MD_GARAGE, g);
        wallTo(w);
      } break;
      case US_BANK:
        put(MD_BANK, w);
        break;
      case US_FIRE:
        put(MD_FIRE, w);
        break;
      case US_SHED: {
        int n = std::max(1, (int)(w / 6));
        for (int i = 0; i < n; i++) put(r.chance(.8f) ? MD_GATE : MD_WALL, w / n, i ? 0 : 1);
      } break;
      default:
        shopsTo(w, 7.5f, ave ? tr : "rdmyl");
        break;
    }
    return o;
  }
  // ---- building it: walls, ground floors, roofs. farView keeps the outline, colours and signs and drops the rest ----
  static vec3 alongOf(const MB &m) { return {m.X.m[0], 0, m.X.m[2]}; }
  void hold(const MB &m, vec3 lo, vec3 hi, int surf, bool thin = true) {
    if (farView) return;
    vec3 c = xform(m.X, (lo + hi) * .5f), r = alongOf(m);
    float y = m.X.m[13];
    solid(SOL_BOX, c, {(hi.x - lo.x) * .5f, 0, (hi.z - lo.z) * .5f}, atan2f(r.z, r.x), y + lo.y, y + hi.y, y + hi.y, surf, thin);
  }  // a solid box given in wall space
  void edgeRail(const MB &m, vec3 a, vec3 b, int surf, const char *name) {
    if (!farView) rail({xform(m.X, a), xform(m.X, b)}, surf, name);
  }
  static void flatWall(MB &m, float x0, float x1, float y0, float y1, float z = 0) {
    if (x1 - x0 > .01f && y1 - y0 > .01f) m.quad({x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z});
  }
  static Finish wallOf(const Lot &l, float shade = 1) {
    return S(rgb(l.wall) * shade, l.mat == M_CURTAIN || (l.style >= 1 && l.style <= 5) ? M_STONE : M_BRICK, .9f, 0, .5f);
  }
  // The upper floors: one quad whose shader draws the windows, scaled so that a whole number of bays fits.
  static void windows(MB &m, const Lot &l, float W, float x0, float x1, float y0, float y1, float z = 0) {
    float bay = l.mat == M_CURTAIN ? 1.6f : 3.2f, k = std::max(1.f, roundf(W / bay)) * bay / W, u = l.seed * 64.f, v = 2 * l.F - l.G;
    m.st = S(l.wall, l.mat, .9f, 0, l.style / 8.f);
    m.quadUV({x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z}, {u + x0 * k, y0 + v, u + x1 * k, y1 + v});
  }

  // ---- ground floor modules, each x0..x0+w wide and G high ----
  void shopLite(MB &m, float x0, float w, float G, int k, unsigned trim, int seed) {
    const Fascia &s = fascias()[k];
    Rng r(seed);
    const float gt = 2.85f, sg = 3.0f, sh = .84f, st = sg + sh + .06f;
    static const char *kinds = "dprbygsvefchxojlntqm";
    static const uint8_t neon[] = {0, 2, 8, 8, 8, 0, 11, 4, 6, 22, 11, 16, 0, 8, 17, 7, 12, 8, 11, 8},
                         room[] = {0,  2, 8, 8,  2, 2,  11, 4,  3, 10, 11,
                                   10, 0, 9, 13, 7, 12, 13, 11, 10};  // per trade: the neon word, and the interior M_SHOPWIN draws (0 4 10 11 shelves, 2 8
                                                                      // food, 3 screens, 7 washers, 9 13 desks, 12 barber)
    const int tr = (int)(strchr(kinds, s.trade) - kinds);
    float sw = std::min(w - .5f, sh * 8), u0 = (float)r.i(4),
          u = (room[tr] + 14 * (s.trade == 'b'                      ? 3
                                : strchr("rpyg", s.trade) && u0 > 2 ? s.trade == 'r'
                                                                    : u0)) *
                  25.2f +
              r.r(2.7f, 12);  // the same trade comes in four kinds: a bar has bottles, a restaurant tables or a kitchen
    if (farView) {
      m.st = S(0xffffff, M_SHOPWIN, .1f);
      m.quadUV({x0 + .3f, 0, -.04f}, {x0 + w - .3f, 0, -.04f}, {x0 + w - .3f, sg, -.04f}, {x0 + .3f, sg, -.04f}, {u, 0, u + w - .6f, sg});
      m.st = S({.8f, .8f, .8f}, M_SIGN, .5f, .05f, 1);
      m.quadUV({x0 + .1f, sg, .1f}, {x0 + w - .1f, sg, .1f}, {x0 + w - .1f, st, .1f}, {x0 + .1f, st, .1f}, tFascia[k]);
      return;
    }
    const float a = x0 + .28f, b = x0 + w - .28f, bh = s.trade == 'q' || s.trade == 'y' ? .25f : r.chance(.5f) ? .5f : .7f, dw = 1.1f;
    bool shut = strchr("fjlmo", s.trade) && r.chance(.3f);
    float dx = r.chance(.6f) ? (r.chance(.5f) ? a + .1f : b - dw - .1f) : (a + b - dw) * .5f;
    Finish pil = S(trim, M_STONE, .8f, 0, .5f), dark = S(0x1c1f20, M_PLAIN, .5f),
           met = S(s.look == 1 || s.trade == 'q' ? 0x8a7444 : 0xa8acae, M_METAL, .35f, 0, .8f);
    m.st = pil;
    for (float q : {x0, b}) m.bbox({q, 0, -.3f}, {q + .28f, sg, .08f}, 16 | 4 | 8);
    m.st = S(rgb(s.bg) * .82f, M_PLAIN, .55f);
    m.bbox({x0 + .05f, sg, -.3f}, {x0 + w - .05f, st, .15f}, 16);
    m.st = pil;
    flatWall(m, x0, x0 + w, st, G);
    float c = x0 + w * .5f;
    m.st = S({.82f, .82f, .82f}, M_SIGN, .5f, .05f, 1);
    m.quadUV({c - sw * .5f, sg + .03f, .156f}, {c + sw * .5f, sg + .03f, .156f}, {c + sw * .5f, sg + .03f + sw / 8, .156f},
             {c - sw * .5f, sg + .03f + sw / 8, .156f}, tFascia[k]);
    if (shut) {
      rollGate(m, a, 0, b - a, gt - .3f, tGate, r.chance(.7f) ? r.i(8) : -1);
      return;
    }
    m.st = S(0xffffff, M_SHOPWIN, .1f);
    auto pane = [&](float p, float q, float y0, float z) { m.quadUV({p, y0, z}, {q, y0, z}, {q, gt, z}, {p, gt, z}, {u + p - a, y0, u + q - a, gt}); };
    if (dx - a > .2f) pane(a, dx, bh, -.12f);
    if (b - dx - dw > .2f) pane(dx + dw, b, bh, -.12f);
    pane(dx + .1f, dx + dw - .1f, .15f, -.75f);
    m.st = S(rgb(s.trim) * .8f, M_PLAIN, .5f);
    m.bbox({a, 0, -.2f}, {dx, bh, -.02f}, 16 | 4);
    m.bbox({dx + dw, 0, -.2f}, {b, bh, -.02f}, 16 | 4);
    m.st = dark;
    m.bbox({a, gt, -.2f}, {b, sg, .02f}, 16 | 8 | 3);
    m.quad({dx, .012f, -.02f}, {dx + dw, .012f, -.02f}, {dx + dw, .012f, -.8f}, {dx, .012f, -.8f});
    m.st = pil;
    m.quad({dx, 0, -.02f}, {dx, 0, -.75f}, {dx, gt, -.75f}, {dx, gt, -.02f});
    m.quad({dx + dw, 0, -.75f}, {dx + dw, 0, -.02f}, {dx + dw, gt, -.02f}, {dx + dw, gt, -.75f});
    m.quad({dx, gt, -.78f}, {dx + dw, gt, -.78f}, {dx + dw, gt, -.02f}, {dx, gt, -.02f});
    m.st = met;
    for (float q : {dx + .06f, dx + dw - .06f}) m.bbox({q - .05f, 0, -.78f}, {q + .05f, gt, -.70f}, 16 | 12);
    m.bbox({dx, 2.2f, -.78f}, {dx + dw, 2.27f, -.70f}, 19);
    m.bbox({dx + dw - .26f, .95f, -.70f}, {dx + dw - .22f, 1.35f, -.65f}, 16);
    auto bars = [&](float p, float q) {
      if (q - p < .3f) return;
      int n = std::max(1, (int)roundf((q - p) / 1.9f));
      for (int i = 0; i <= n; i++) {
        float t = lerp(p, q, (float)i / n);
        m.bbox({t - .03f, bh, -.13f}, {t + .03f, gt, -.04f}, 28);
      }
      m.bbox({p, bh, -.13f}, {q, bh + .05f, -.02f}, 23);
    };
    bars(a, dx);
    bars(dx + dw, b);
    for (int i = r.i(3); i < 4; i++) {
      float q = r.r(a + .1f, b - .7f);
      if (q > dx - .62f && q < dx + dw) continue;
      decal(m, {q, r.r(bh + .1f, 1.7f), -.112f}, {.52f, 0, 0}, {0, .72f, 0}, tPosters[r.i(12)]);
    }
    if (strchr("rbyp", s.trade)) decal(m, {dx > c ? dx - .6f : dx + dw + .1f, 1.1f, -.10f}, {.5f, 0, 0}, {0, .42f, 0}, tMenuBoard);
    if (r.chance(.45f)) {
      float q = dx > c ? a + .3f : b - 1.6f;
      decal(m, {q, 2.1f, -.105f}, {1.2f, 0, 0}, {0, .46f, 0}, tNeon[s.trade == 'n' && strstr(s.name, "NAIL") ? 18 : neon[tr]], .30f);
    }
    if (strchr("dgrylnc", s.trade) && r.chance(.62f)) {  // awning, striped or plain with a scalloped edge
      bool stripe = r.chance(.4f);
      int n = stripe ? std::max(5, (int)(w / .55f)) : std::max(3, (int)(w / 1.6f));
      float d = r.r(.9f, 1.3f);
      for (int i = 0; i < n; i++) {
        float p = lerp(a, b, (float)i / n), q = lerp(a, b, (i + 1.f) / n), y = 2.42f;
        m.st = S(stripe && !(i & 1) ? rgb(0xd8d2c4) : rgb(s.trade == 'r' || s.look == 5 ? s.trim : s.bg) * .9f, M_CLOTH, .9f);
        m.quad({p, y, d}, {q, y, d}, {q, sg - .02f, .1f}, {p, sg - .02f, .1f});
        m.quad({p, y - .16f, d}, {q, y - .16f, d}, {q, y, d}, {p, y, d});
      }
      m.st = met;
      for (float q : {a + .08f, b - .08f}) m.cyl({q, 2.4f, d - .02f}, {q, 2.75f, .02f}, .013f, .013f, 4, false);
    } else
      for (float q : {.28f, .72f}) {
        float t = x0 + w * q;
        m.st = dark;
        m.bbox({t - .012f, st + .08f, 0}, {t + .012f, st + .105f, .5f}, 16);
        m.st = S(0xffd9a0, M_GLOW, .5f, .16f);
        m.box({t, st + .06f, .5f}, {.09f, .025f, .07f});
      }
    if (r.chance(.22f)) {
      m.st = S(0x5a5e60, M_METAL, .5f, 0, .4f);
      m.quad({a + .3f, .012f, .35f}, {a + 1.7f, .012f, .35f}, {a + 1.7f, .012f, 1.5f}, {a + .3f, .012f, 1.5f});
      m.bbox({a + .98f, .012f, .35f}, {a + 1.02f, .03f, 1.5f}, 20);
    }  // cellar doors in the sidewalk
  }
  // Plain street level: stone or brick with a few barred windows.
  void groundWall(MB &m, float x0, float w, const Lot &l, int seed) {
    Rng r(seed);
    m.st = wallOf(l);
    if (farView) return;
    flatWall(m, x0, x0 + w, 0, l.G);
    bool stone = l.style >= 1 && l.style <= 5;
    m.st = S(rgb(stone ? l.trim : l.wall) * .8f, M_STONE, .8f, 0, 1);
    m.bbox({x0, 0, 0}, {x0 + w, .7f, .06f}, 16 | 4);
    int n = (int)(w / 3.2f);
    for (int i = 0; i < n; i++) {
      float c = x0 + (i + .5f) * w / n, ww = stone ? 1.7f : 1.2f, y = 1.35f, h = stone ? 2.2f : 1.75f;
      if (r.chance(.12f)) continue;
      if (r.chance(.14f)) {
        steelDoor(m, c - .5f, 0);
        continue;
      }
      m.st = S(l.trim, M_STONE, .8f, 0, 1);
      m.bbox({c - ww * .5f - .1f, y - .1f, 0}, {c + ww * .5f + .1f, y, .1f}, 16);
      m.bbox({c - ww * .5f - .12f, y + h, 0}, {c + ww * .5f + .12f, y + h + .2f, .07f}, 16);
      m.st = S(0xffffff, M_WINDOW, .1f);
      float u = r.i(60) * 3.1f + .8f;
      m.quadUV({c - ww * .5f, y, .025f}, {c + ww * .5f, y, .025f}, {c + ww * .5f, y + h, .025f}, {c - ww * .5f, y + h, .025f}, {u, .9f, u + ww, .9f + h});
      decal(m, {c - ww * .5f, y, .06f}, {ww, 0, 0}, {0, h * .55f, 0}, tRail);
    }
    if (r.chance(.4f)) {
      float q = r.r(x0 + .5f, x0 + w - .5f);
      m.st = S(0x7a2a1c, M_METAL, .5f);
      m.cyl({q, 0, .16f}, {q, .55f, .16f}, .05f, .05f, 7, false);
      for (float s : {-.1f, .1f}) m.cyl({q, .55f, .16f}, {q + s, .68f, .28f}, .045f, .055f, 8);
    }  // standpipe
  }
  void tenementDoor(MB &m, float x0, float w, const Lot &l, int seed) {
    m.st = wallOf(l);
    if (farView) return;
    Rng r(seed);
    float c = x0 + w * .5f, d = .52f, t = 2.5f;
    flatWall(m, x0, c - d, 0, l.G);
    flatWall(m, c + d, x0 + w, 0, l.G);
    flatWall(m, c - d, c + d, t, l.G);
    m.st = S(l.trim, M_STONE, .8f, 0, 1);
    for (float q : {c - d - .2f, c + d}) m.bbox({q, 0, -.3f}, {q + .2f, t, .1f}, 16);
    m.bbox({c - d - .28f, t, -.3f}, {c + d + .28f, t + .34f, .2f}, 16);
    m.st = S(0x9a948a, M_STONE, .8f);
    m.bbox({c - d, 0, -.3f}, {c + d, .14f, .28f}, 16 | 4);
    static const unsigned dc[] = {0x5a1c18, 0x1c3a2c, 0x2a2420, 0x1c2c4a, 0x6a4a2c};
    m.st = S(dc[r.i(5)], M_CARPAINT, .35f);
    m.bbox({c - d, .14f, -.34f}, {c + d, 2.1f, -.28f}, 16);
    m.st = S(0x9ab0b4, M_PLAIN, .06f);
    m.bbox({c - .28f, 1.05f, -.28f}, {c + .28f, 1.9f, -.272f}, 16);
    m.st = S(0xffd9a0, M_GLOW, .5f, .10f);
    m.bbox({c - d, 2.12f, -.3f}, {c + d, t, -.29f}, 16);
    m.st = S(0xb8a060, M_METAL, .3f, 0, .8f);
    m.bbox({c + d + .03f, 1.2f, .1f}, {c + d + .17f, 1.55f, .12f}, 16);
    m.ball({c + .4f, 1.05f, -.24f}, {.03f, .03f, .03f}, 6, 4);
  }
  // Glass lobby with a lit marble hall behind it. art: street number over the door, or -1 for a bay without one.
  void lobby(MB &m, float x0, float w, const Lot &l, int art) {
    const float top = l.G - 1.0f, d = 5.5f;
    Finish pier = S(l.trim, M_STONE, .5f, 0, 1);
    if (farView) {
      m.st = S(0x6a5c48, M_PLAIN, .2f, .03f);
      flatWall(m, x0 + .4f, x0 + w - .4f, 0, top, .02f);
      return;
    }
    m.st = pier;
    for (float q : {x0, x0 + w - .45f}) m.bbox({q, 0, -.6f}, {q + .45f, top, .06f}, 16 | 12);
    m.bbox({x0, top, -.6f}, {x0 + w, l.G, .1f}, 16 | 8);
    float a = x0 + .45f, b = x0 + w - .45f, c = (a + b) * .5f;
    vec3 mar = lerp(rgb(l.trim), rgb(0xd8c8a8), .5f);
    static const unsigned core[] = {0x4a3028, 0x2c3a34, 0x6a5038, 0x3a3436, 0x7a6248, 0x26282c};
    const int look = (l.seed + (int)l.floors) % 6;
    vec3 cw = rgb(core[look]);
    auto wall = [&](vec3 A, vec3 B, vec3 c0, float e) {
      m.st = S(c0, M_STONE, .3f, e, 1);
      m.quad(A, B, B + vec3{0, top, 0}, A + vec3{0, top, 0});
    };
    wall({a, 0, -d}, {b, 0, -d}, cw, .035f);
    wall({a, 0, -d}, {a, 0, -.1f}, mar * .85f, .045f);
    wall({b, 0, -.1f}, {b, 0, -d}, mar * .85f, .045f);
    m.st = S(look % 2 ? 0x8a8078 : 0x4c443e, M_STONE, .12f, .03f, 1);
    m.quad({a, .02f, -.1f}, {b, .02f, -.1f}, {b, .02f, -d}, {a, .02f, -d});
    m.st = S(0xe0d2b4, M_PLAIN, .6f, .085f);
    m.quad({a, top, -d}, {b, top, -d}, {b, top, -.1f}, {a, top, -.1f});
    m.st = S(0xffe2b4, M_GLOW, .5f, .4f);
    if (look < 3)
      for (float z : {-1.4f, -3.6f}) m.box({c, top - .03f, z}, {(b - a) * .38f, .02f, .07f}, 8);
    else
      for (int i = 0, k = std::max(2, (int)((b - a) / 1.3f)); i < k; i++)
        for (float z : {-1.2f, -3.f, -4.7f}) m.box({lerp(a, b, (i + .5f) / k), top - .02f, z}, {.09f, .02f, .09f}, 8);
    int nl = std::max(1, (int)((b - a) / 2.1f));
    for (int i = 0; i < nl; i++) {
      float q = lerp(a, b, (i + .5f) / nl);
      m.st = S(0xb09a6c, M_METAL, .3f, .02f, .9f);
      m.bbox({q - .66f, 0, -d}, {q + .66f, 2.42f, -d + .05f}, 16 | 4);
      m.st = S(0x8c9092, M_METAL, .25f, .035f, .9f);
      m.bbox({q - .55f, 0, -d + .05f}, {q - .01f, 2.3f, -d + .07f}, 16 | 4);
      m.bbox({q + .01f, 0, -d + .05f}, {q + .55f, 2.3f, -d + .07f}, 16 | 4);
      m.st = S(i % 2 ? 0xff5030 : 0xffd080, M_GLOW, .4f, .12f);
      m.box({q, 2.62f, -d + .03f}, {.13f, .035f, .02f}, 16);
    }
    if (top > 3.6f) {
      m.st = S(0xb09a6c, M_METAL, .35f, .02f, .9f);
      m.bbox({a, 2.95f, -d}, {b, 3.0f, -d + .04f}, 16 | 3);
      static const unsigned art_[] = {0xb0442c, 0x2a5a7a, 0xc8a03c, 0x3a6a4a};
      m.st = S(art_[l.seed % 4], M_PLAIN, .8f, .05f);
      m.quad({a + .03f, 1.2f, -d + 1.1f}, {a + .03f, 1.2f, -1.5f}, {a + .03f, 2.7f, -1.5f}, {a + .03f, 2.7f, -d + 1.1f});
      m.st = S(art_[(l.seed + 1) % 4], M_PLAIN, .8f, .05f);
      m.quad({a + .04f, 1.5f, -d + 1.9f}, {a + .04f, 1.4f, -2.2f}, {a + .04f, 2.4f, -2.6f}, {a + .04f, 2.5f, -d + 1.4f});
    }
    if (art >= 0 && w > 4.5f) {
      float e = std::min(b - .2f, c + 3.4f);
      m.st = S(cw * 1.3f, M_STONE, .25f, .03f, 1);
      m.bbox({c + 1.2f, 0, -3.5f}, {e, 1.08f, -2.8f}, 4);
      m.st = S(0xb09a6c, M_METAL, .3f, .02f, .9f);
      m.bbox({c + 1.15f, 1.08f, -3.55f}, {e + .05f, 1.13f, -2.75f});
      m.st = S(0x18243a, M_CLOTH, .9f, .015f);
      m.box({(c + 1.2f + e) * .5f, 1.28f, -3.95f}, {.23f, .30f, .13f}, 4);
      m.st = S(0x9a6a4c, M_SKIN, .7f, .02f);
      m.ball({(c + 1.2f + e) * .5f, 1.74f, -3.95f}, {.10f, .13f, .11f}, 10, 7);
    }
    if (w > 4.5f) {
      Rng pr(l.seed);
      float q = art >= 0 ? a + .75f : lerp(a, b, .3f + .4f * pr.f());
      m.st = S(0x6a6258, M_STONE, .6f, .03f, 1);
      m.cyl({q, 0, -1.1f}, {q, .55f, -1.1f}, .2f, .27f, 10);
      foliage(m, {q, 1.15f, -1.1f}, {.38f, .65f, .38f}, 34, pr, .14f);
    }
    MB pane(&glass);
    pane.X = m.X;
    pane.st = S(0x7c8c90, M_PANE, .06f);
    pane.quad({a, 0, -.12f}, {b, 0, -.12f}, {b, top, -.12f}, {a, top, -.12f});
    m.st = S(l.mat == M_CURTAIN && l.style == 3 ? 0x202226 : 0x8a8e90, M_METAL, .35f, 0, .8f);
    int n = std::max(1, (int)roundf((b - a) / 1.7f));
    for (int i = 1; i < n; i++) {
      float q = lerp(a, b, (float)i / n);
      m.bbox({q - .035f, 0, -.18f}, {q + .035f, top, -.06f}, 16 | 12);
    }
    m.bbox({a, 2.6f, -.17f}, {b, 2.68f, -.07f}, 19);
    if (art >= 0) {
      m.st = S(0x9a8248, M_METAL, .3f, 0, .9f);
      m.cyl({c, 0, -.2f}, {c, .06f, -.2f}, 1.05f, 1.05f, 16);
      m.cyl({c, 2.35f, -.2f}, {c, 2.6f, -.2f}, 1.05f, 1.05f, 16);
      for (int i = 0; i < 4; i++) {
        float q = PI / 4 + i * PI / 2;
        vec3 v{cosf(q) * 1.0f, 0, sinf(q) * 1.0f};
        m.bbox({c + v.x - .03f, .06f, -.2f + v.z - .03f}, {c + v.x + .03f, 2.35f, -.2f + v.z + .03f}, 12);
      }
      for (float q : {.4f, 1.97f})
        pane.quad({c - cosf(q) * .95f, .06f, -.2f - sinf(q) * .95f}, {c + cosf(q) * .95f, .06f, -.2f + sinf(q) * .95f},
                  {c + cosf(q) * .95f, 2.35f, -.2f + sinf(q) * .95f}, {c - cosf(q) * .95f, 2.35f, -.2f - sinf(q) * .95f});
      hold(m, {c - .8f, 0, 0}, {c + .8f, 2.6f, .75f}, SF_METAL);
      m.st = S(0x4a4c4c, M_METAL, .4f, 0, .6f);
      m.bbox({c - 2, top - .5f, 0}, {c + 2, top - .28f, 1.7f}, 16);
      decal(m, {c - 1.0f, top + .3f, .115f}, {2.0f, 0, 0}, {0, .41f, 0}, tNumber[art % 6], .03f);
      m.st = S(0xffe8c0, M_GLOW, .5f, .35f);
      m.box({c, top - .51f, .9f}, {1.4f, .01f, .2f}, 8);
    }
  }
  // Apartment house door with its canopy out to the kerb.
  void canopyDoor(MB &m, float x0, float w, const Lot &l, int seed, float walk) {
    Rng r(seed);
    static const unsigned cc[] = {0x1c4a34, 0x14284a, 0x6a1420, 0x24262a, 0x7a6a3a};
    unsigned col = cc[r.i(5)];
    float c = x0 + w * .5f, L = walk - .9f, hw = 1.15f, y = 2.75f;
    if (farView) {
      m.st = S(col, M_CLOTH, .9f);
      m.quad({c - hw, y + .4f, L}, {c + hw, y + .4f, L}, {c + hw, y + .4f, 0}, {c - hw, y + .4f, 0});
      return;
    }
    lobby(m, x0, w, l, -1);
    m.st = S(col, M_CLOTH, .9f);
    const int N = 6;
    for (int i = 0; i < N; i++) {
      float a = PI * i / N, b = PI * (i + 1) / N;
      auto p = [&](float q, float z) { return vec3{c - cosf(q) * hw, y + sinf(q) * .62f, z}; };
      m.quad(p(a, L), p(b, L), p(b, 0), p(a, 0));
      uint32_t t = m.vert({c, y, L}, {0, 0, 1}, {0, 0});
      m.vert(p(a, L), {0, 0, 1}, {0, 0});
      m.vert(p(b, L), {0, 0, 1}, {0, 0});
      m.tri(t, t + 1, t + 2);
    }
    for (float s : {-hw, hw}) m.quad({c + s, y - .25f, 0}, {c + s, y - .25f, L}, {c + s, y, L}, {c + s, y, 0});
    decal(m, {c - .62f, y + .06f, L + .01f}, {1.24f, 0, 0}, {0, .25f, 0}, tNumber[r.i(6)], .02f);
    m.st = S(0xb09858, M_METAL, .3f, 0, .9f);
    for (float s : {-hw + .05f, hw - .05f}) {
      m.cyl({c + s, 0, L - .08f}, {c + s, y, L - .08f}, .03f, .03f, 8, false);
      hold(m, {c + s - .04f, 0, L - .12f}, {c + s + .04f, y, L - .04f}, SF_METAL);
    }
    m.st = S(0x5a1a20, M_CLOTH, .95f);
    m.quad({c - .8f, .015f, L}, {c + .8f, .015f, L}, {c + .8f, .015f, 0}, {c - .8f, .015f, 0});
    if (!farView) {
      vec3 rdir = xdir(m.X, {1, 0, 0});
      float fyaw = atan2f(rdir.z, rdir.x);
      for (float s : {-1.55f, 1.55f}) prop(PR_BOX_PLANTER, xform(m.X, {c + s, 0, .45f}), fyaw);
    }
  }
  void flagpole(MB &m, float x, float y, int k) {
    m.st = S(0xb8a060, M_METAL, .3f, 0, .8f);
    vec3 a{x, y, .1f}, b{x, y + 1.6f, 1.9f};
    m.cyl(a, b, .03f, .02f, 6, false);
    static const unsigned f[] = {0xb3141b, 0x1f3f9a, 0xf4f0e4};
    m.st = S(f[k % 3], M_CLOTH, .9f);
    patch(m, 4, 2, [&](float u, float v) {
      vec3 p = lerp(a, b, .35f + .62f * v);
      return p + vec3{.05f * sinf(u * 5 + v * 2), -u * 1.35f, .03f * sinf(u * 6)};
    });
  }
  void hotelDoor(MB &m, float x0, float w, const Lot &l, int k) {
    lobby(m, x0, w, l, farView ? -1 : k);
    const Inn &h = inns()[k];
    float c = x0 + w * .5f, hw = std::min(w * .42f, 3.3f), y = l.G - 1.45f, d = 2.9f;
    m.st = S(rgb(h.bg) * .8f, M_METAL, .4f, 0, .4f);
    m.bbox({c - hw, y, .05f}, {c + hw, y + .95f, d}, 16);
    float sh = std::min(.84f, hw * .24f);
    decal(m, {c - hw + .1f, y + .06f, d + .01f}, {hw * 2 - .2f, 0, 0}, {0, sh, 0}, tInn[k], .16f);
    float bw = .95f, bh = 5.0f, bx = x0 + .7f;
    if (farView) {
      decal(m, {bx, l.G + 1.2f, .3f + bw}, {0, 0, -bw}, {0, bh, 0}, tInnUp[k], .2f);
      return;
    }
    for (float s : {-1.f, 1.f})
      decal(m, {c + s * (hw + .01f), y + .28f, s < 0 ? .15f : d - .1f}, {0, 0, (s < 0 ? 1 : -1) * (d - .25f)}, {0, .36f, 0}, tInn[k], .16f);
    m.st = S(0xffe8b0, M_GLOW, .5f, .5f);
    for (int i = 0; i < 5; i++)
      for (int j = 0; j < 3; j++) m.box({c + hw * (-.8f + .4f * i), y - .01f, .6f + j * .85f}, {.09f, .015f, .09f}, 8);
    m.st = S(0xc8a850, M_METAL, .25f, 0, .9f);
    for (float yy : {y - .02f, y + .93f}) m.bbox({c - hw - .02f, yy, .05f}, {c + hw + .02f, yy + .05f, d + .02f}, 16);
    for (float s : {-.6f, .6f}) flagpole(m, c + s * hw, l.G + .3f, s > 0 ? 1 : 0);
    bladeSign(m, bx, l.G + 1.2f, bw, bh, tInnUp[k], inns()[k].bg);
    m.st = S(0x7a1a20, M_CLOTH, .95f);
    m.quad({c - 1.1f, .015f, 3.6f}, {c + 1.1f, .015f, 3.6f}, {c + 1.1f, .015f, .1f}, {c - 1.1f, .015f, .1f});
  }
  // Loading platform on the sidewalk: a chest-high ledge with a steel lip.
  void dock(MB &m, float x0, float w, const Lot &l, int seed) {
    m.st = wallOf(l);
    if (farView) return;
    Rng r(seed);
    const float h = .82f, d = 1.35f;
    flatWall(m, x0, x0 + w, 0, l.G);
    int n = w > 6.4f ? 2 : 1;
    float gw = std::min(3.f, (w - 1.6f) / n - .3f), a = x0 + .3f, b = x0 + w - 1.3f;
    for (int i = 0; i < n; i++) rollGate(m, a + .2f + i * (gw + .3f), h, gw, 2.7f, r.chance(.5f) ? tGate : tDock, r.chance(.5f) ? r.i(8) : -1);
    decal(m, {a + .1f, 3.98f, .06f}, {3.5f, 0, 0}, {0, .6f, 0}, tFreight);
    m.st = S(0x8c867c, M_STONE, .9f, 0, .5f);
    m.bbox({a, 0, 0}, {b, h - .06f, d}, 16 | 4);
    m.st = S(0x6a6e70, M_METAL, .4f, 0, .7f);
    m.bbox({a - .02f, h - .1f, 0}, {b + .02f, h, d + .02f}, 16);
    m.st = S(0x17181a, M_PLAIN, .9f);
    for (int i = 0; i <= n * 2; i++) {
      float q = lerp(a + .3f, b - .3f, i / (n * 2.f));
      m.bbox({q - .12f, .25f, d}, {q + .12f, .7f, d + .09f}, 16);
    }
    hold(m, {a, 0, 0}, {b, h, d}, SF_CONCRETE);
    edgeRail(m, {a, h, d}, {b, h, d}, SF_METAL, "Loading Dock");
    for (int i = 0; i < 4; i++) {
      float y = h * (4 - i) / 5, q = b + i * .24f;
      m.st = S(0x8c867c, M_STONE, .9f, 0, .5f);
      m.bbox({q, 0, 0}, {q + .24f, y, d}, 16 | 4);
      hold(m, {q, 0, 0}, {q + .24f, y, d}, SF_CONCRETE);
    }
    if (r.chance(.6f)) {
      m.st = S(0x8a6238, M_WOOD, .8f);
      for (int i = 0; i < 1 + r.i(3); i++) m.box({b - .8f, h + .07f + i * .14f, .6f}, {.5f, .06f, .45f});
      for (int i = 0; i < 1 + r.i(3); i++) {
        m.st = S(rgb(0xa88458) * r.r(.8f, 1.1f), M_PLAIN, .9f);
        m.box({a + .4f + i * .6f, h + .2f, .4f}, {.25f, .2f, .2f}, 4);
      }
    }
  }
  void gates(MB &m, float x0, float w, const Lot &l, int seed, bool sign) {
    m.st = wallOf(l);
    if (farView) return;
    Rng r(seed);
    flatWall(m, x0, x0 + w, 0, l.G);
    float gw = std::min(w - 1.4f, 4.2f), a = x0 + (w - gw) * .4f, gh = 3.5f;
    if (r.chance(.7f))
      rollGate(m, a, 0, gw, gh, tGate, r.chance(.7f) ? r.i(8) : -1);
    else {
      m.st = S(0x0c0d0e, M_PLAIN, .9f);
      m.quad({a, .02f, -5}, {a + gw, .02f, -5}, {a + gw, gh, -5}, {a, gh, -5});
      decal(m, {a, gh - .9f, .05f}, {gw, 0, 0}, {0, .9f, 0}, tGate);
      m.st = S(0x6a6e70, M_METAL, .5f);
      m.bbox({a - .1f, gh, 0}, {a + gw + .1f, gh + .35f, .35f}, 16);
      m.st = S(0x2a2c2e, M_STONE, .9f, 0, .5f);
      flatWall(m, a, a + gw, 0, gh - .9f, .004f);
    }
    if (!farView)
      for (float q : {a - .3f, a + gw + .3f}) prop(PR_BOLLARD, xform(m.X, {q, 0, .4f}));
    if (sign && w > 5) decal(m, {x0 + .3f, l.G - .85f, .08f}, {w - .6f, 0, 0}, {0, (w - .6f) / 8.9f, 0}, tAutoBody);
    if (a + gw + 1.4f < x0 + w) steelDoor(m, a + gw + .35f, 0);
  }
  bool bayOpen = false;  // the garage being drawn can be driven into; the others have their shutter down
  static constexpr float BAY_D = 9, BAY_H = 4.4f, BAY_UP = 2.0f;
  void garageDoor(MB &m, float x0, float w, const Lot &l) {
    m.st = wallOf(l);
    float a = x0 + .8f, b = x0 + w - .8f, h = 3.1f;
    if (!farView) {
      flatWall(m, x0, a, 0, l.G);
      flatWall(m, b, x0 + w, 0, l.G);
      flatWall(m, a, b, h, l.G);
      if (bayOpen) {
        m.st = S(0x4a4844, M_STONE, .9f, .02f, .5f);
        const float D = BAY_D, H = BAY_H;
        m.quad({a, 0, 0}, {a, 0, -D}, {a, H, -D}, {a, H, 0});
        m.quad({b, 0, -D}, {b, 0, 0}, {b, H, 0}, {b, H, -D});
        m.quad({a, H, -D}, {b, H, -D}, {b, H, 0}, {a, H, 0});
        m.quad({b, h, -.02f}, {a, h, -.02f}, {a, H, -.02f}, {b, H, -.02f});
        m.quad({a, 0, -D}, {b, 0, -D}, {b, H, -D}, {a, H, -D});
        m.quad({a, .01f, 0}, {b, .01f, 0}, {b, BAY_UP, -D}, {a, BAY_UP, -D});
        m.st = S(0x8a2a20, M_METAL, .5f);
        m.bbox({(a + b) * .5f - .5f, BAY_UP, -D}, {(a + b) * .5f + .5f, BAY_UP + 2.1f, -D + .05f}, 16);
        m.st = S(0xffe8b0, M_GLOW, .5f, .35f);
        for (float z : {-1.5f, -4.5f, -7.5f}) m.box({(a + b) * .5f, H - .04f, z}, {.8f, .03f, .08f});
      } else {
        m.st = S(0x5a6064, M_METAL, .55f, 0, .3f);
        flatWall(m, a, b, 0, h, -.2f);
        for (float y = .14f; y < h; y += .28f) m.bbox({a, y, -.2f}, {b, y + .06f, -.14f}, 19);
        m.st = S(0x4a4844, M_STONE, .9f, 0, .5f);
        m.quad({a, 0, 0}, {a, 0, -.2f}, {a, h, -.2f}, {a, h, 0});
        m.quad({b, 0, -.2f}, {b, 0, 0}, {b, h, 0}, {b, h, -.2f});
        m.quad({a, h, -.2f}, {b, h, -.2f}, {b, h, 0}, {a, h, 0});
      }
      for (float q : {a + .15f, b - .15f}) prop(PR_BOLLARD, xform(m.X, {q, 0, .2f}));
      m.st = S(0xe0b020, M_PLAIN, .6f);
      m.bbox({a, h, 0}, {b, h + .22f, .12f}, 16);
      m.st = S(0x17181a, M_PLAIN, .6f);
      for (int i = 0; i < 6; i++) {
        float e = lerp(a, b, i / 6.f);
        m.quad({e, h, .124f}, {e + .4f, h, .124f}, {e + .6f, h + .22f, .124f}, {e + .2f, h + .22f, .124f});
      }
      m.st = S(0x24282a, M_METAL, .5f);
      m.bbox({x0 + .02f, 1.0f, 0}, {x0 + .74f, 1.42f, .05f}, 16);
      decal(m, {x0 + .03f, 1.01f, .055f}, {.70f, 0, 0}, {0, .40f, 0}, tRates);
    } else {
      m.st = S(0x101112, M_PLAIN, .9f);
      flatWall(m, a, b, 0, h, .02f);
    }
    const bool red = l.seed & 1;
    const vec4 up = red ? tGarage : tPark;
    float bw = red ? .95f : 1.2f;
    if (farView)
      decal(m, {x0 + .5f, l.G + .4f, .3f + bw}, {0, 0, -bw}, {0, 4.8f, 0}, up, .2f);
    else
      bladeSign(m, x0 + .5f, l.G + .4f, bw, 4.8f, up, 0x24282a);
  }
  void theatre(MB &m, float x0, float w, const Lot &l, int k) {
    const Show &s = shows()[k];
    float c = x0 + w * .5f, hw = std::min(w * .36f, 5.2f), y = 3.6f, d = 3.3f, sh = std::min(2.6f, hw * .56f);
    if (!farView) {
      m.st = wallOf(l);
      flatWall(m, x0, c - hw, 0, l.G);
      flatWall(m, c + hw, x0 + w, 0, l.G);
      flatWall(m, c - hw, c + hw, 2.9f, l.G);
      int n = (int)(hw * 2 / 1.25f);
      m.st = S(0xffe0a8, M_PLAIN, .5f, .30f);
      m.quad({c - hw, 0, -.5f}, {c + hw, 0, -.5f}, {c + hw, 2.9f, -.5f}, {c - hw, 2.9f, -.5f});
      for (int i = 0; i < n; i++) {
        float a = lerp(c - hw, c + hw, (float)i / n), b = lerp(c - hw, c + hw, (i + 1.f) / n);
        m.st = S(0x9a7a34, M_METAL, .3f, .03f, .9f);
        for (float q : {a, b - .07f}) m.bbox({q, 0, -.45f}, {q + .07f, 2.9f, -.35f}, 28);
        m.bbox({a, 2.25f, -.45f}, {b, 2.4f, -.35f}, 19);
        m.bbox({a, 0, -.45f}, {b, .3f, -.36f}, 23);
        m.bbox({(a + b) * .5f - .02f, .95f, -.35f}, {(a + b) * .5f + .02f, 1.35f, -.29f}, 16);
      }
      for (float q : {-1.f, 1.f})
        for (int i = 0; i < 2; i++) {
          float e = c + q * (hw + .5f + i * 1.25f) - (q < 0 ? .95f : 0);
          if (e < x0 || e + .95f > x0 + w) continue;
          m.st = S(0x9a7a34, M_METAL, .3f, 0, .9f);
          m.bbox({e - .06f, 1.0f, 0}, {e + 1.01f, 2.55f, .07f}, 16);
          decal(m, {e, 1.06f, .075f}, {.95f, 0, 0}, {0, 1.42f, 0}, tHouse[(k + i * 3 + (q > 0)) % 8], .10f);
        }
      m.st = S(l.trim, M_STONE, .7f, 0, 1);
      for (float q : {c - hw - .45f, c + hw + .05f}) m.bbox({q, 0, 0}, {q + .4f, l.G, .16f}, 16 | 4);
      if (w > 17)
        for (float q : {x0 + .1f, x0 + w - .7f}) {
          m.bbox({q, 0, 0}, {q + .6f, l.H - .5f, .28f}, 16 | 4);
          m.bbox({q - .1f, l.H - .5f, 0}, {q + .7f, l.H - .1f, .42f}, 16);
        }
      for (float q : {-1.f, 1.f}) {
        float e = c + q * (hw * .62f + 1), bw_ = 2.1f;
        if (l.H < 13 || fabsf(e - c) + bw_ > w * .5f - .8f) continue;
        m.st = S(0x9a7a34, M_METAL, .35f, 0, .9f);
        m.bbox({e - bw_, 7.4f, 0}, {e + bw_, 11.8f, .09f}, 16);
        decal(m, {e - bw_ + .12f, 7.52f, .1f}, {bw_ * 2 - .24f, 0, 0}, {0, 4.16f, 0}, tShow[k], .05f);
      }
    }
    m.st = S(rgb(s.hot) * .7f, M_METAL, .4f, 0, .3f);
    m.bbox({c - hw, y, .05f}, {c + hw, y + sh, d}, 16);
    decal(m, {c - hw + .05f, y + .03f, d + .01f}, {hw * 2 - .1f, 0, 0}, {0, sh - .06f, 0}, tShow[k], .24f);
    for (float q : {-1.f, 1.f})
      decal(m, {c + q * (hw + .01f), y + .15f, q < 0 ? .1f : d - .05f}, {0, 0, (q < 0 ? 1 : -1) * (d - .15f)}, {0, sh - .3f, 0}, tShow[k], .24f);
    float bh = 6.6f, bw = 1.25f;
    if (farView) {
      decal(m, {c, y + sh + .3f, .3f + bw}, {0, 0, -bw}, {0, bh, 0}, tHouse[k], .25f);
      return;
    }
    bladeSign(m, c, y + sh + .3f, bw, bh, tHouse[k], s.hot);
    m.st = S(0xffe9b0, M_GLOW, .5f, .55f);
    int nb = (int)(hw * 2 / .28f), ns = (int)(d / .28f);
    for (float yy : {y - .03f, y + sh + .03f}) {
      for (int i = 0; i <= nb; i++) m.box({lerp(c - hw, c + hw, (float)i / nb), yy, d + .02f}, {.045f, .045f, .045f}, 16 | 3 | (yy < y ? 8 : 4));
      for (int i = 0; i < ns; i++)
        for (float q : {-1.f, 1.f})
          m.box({c + q * (hw + .02f), yy, lerp(.15f, d, (float)i / ns)}, {.045f, .045f, .045f}, 48 | (q < 0 ? 2 : 1) | (yy < y ? 8 : 4));
    }
    for (int i = 0; i < 6; i++)
      for (int j = 0; j < 4; j++) m.box({lerp(c - hw, c + hw, (i + .5f) / 6), y - .012f, lerp(.3f, d, (j + .5f) / 4)}, {.10f, .012f, .10f}, 8);
    m.st = S(0x2a2c30, M_METAL, .5f);
    for (float q : {-.8f, .8f}) m.cyl({c + q * hw, y + sh, d - .3f}, {c + q * hw, y + sh + 2.6f, .02f}, .025f, .025f, 5, false);
    m.st = S(0x7a1a20, M_CLOTH, .95f);
    m.quad({c - hw * .7f, .015f, d}, {c + hw * .7f, .015f, d}, {c + hw * .7f, .015f, -.3f}, {c - hw * .7f, .015f, -.3f});
  }
  void bank(MB &m, float x0, float w, const Lot &l) {
    float fr = l.G - 1.3f;
    if (farView) {
      m.st = S(0x3a3a38, M_PLAIN, .1f);
      flatWall(m, x0 + 1, x0 + w - 1, .6f, fr - .3f, .02f);
      if (w > 7) decal(m, {x0 + w * .5f - 3, l.G - 1.05f, .04f}, {6, 0, 0}, {0, .9f, 0}, tBank);
      return;
    }
    m.st = wallOf(l);
    int n = std::max(1, (int)roundf(w / 4.2f));
    float q = w / n;
    flatWall(m, x0, x0 + w, fr, l.G);
    m.st = S(l.trim, M_STONE, .7f, 0, 1);
    m.bbox({x0, 0, -.2f}, {x0 + w, .55f, .22f}, 16 | 4);
    m.bbox({x0, fr, 0}, {x0 + w, fr + .18f, .34f}, 16);
    m.bbox({x0 - .05f, l.G - .12f, 0}, {x0 + w + .05f, l.G + .12f, .5f}, 16);
    for (int i = 0; i <= n; i++) {
      float c = clampf(x0 + i * q, x0 + .34f, x0 + w - .34f);
      m.st = S(l.trim, M_STONE, .7f, 0, 1);
      m.cyl({c, .7f, .06f}, {c, fr - .3f, .06f}, .33f, .28f, 14, false);
      m.bbox({c - .4f, .55f, -.2f}, {c + .4f, .72f, .44f}, 16);
      m.bbox({c - .42f, fr - .32f, -.2f}, {c + .42f, fr, .46f}, 16);
    }
    for (int i = 0; i < n; i++) {
      float a = x0 + i * q + .34f, b = x0 + (i + 1) * q - .34f;
      bool door = i == n / 2;
      m.st = wallOf(l, .9f);
      m.quad({a, .5f, -.35f}, {b, .5f, -.35f}, {b, fr, -.35f}, {a, fr, -.35f});
      float c = (a + b) * .5f, ww = std::min(1.25f, (b - a) * .4f);
      if (door) {
        m.st = S(0x6a5428, M_METAL, .35f, 0, .8f);
        m.bbox({c - ww, 0, -.35f}, {c + ww, 3.0f, .24f}, 16);
        m.st = S(0x1c1e20, M_PLAIN, .06f);
        for (float s : {-1.f, 1.f}) m.bbox({c + s * ww * .48f - ww * .4f, .25f, .24f}, {c + s * ww * .48f + ww * .4f, 2.4f, .25f}, 16);
        hold(m, {c - ww, 0, 0}, {c + ww, 3, .24f}, SF_METAL);
      } else {
        m.st = S(0x5a4a28, M_METAL, .4f, 0, .7f);
        m.bbox({c - ww, .75f, -.35f}, {c + ww, fr - .5f, -.28f}, 16);
        m.st = S(0x1c2224, M_PLAIN, .05f, .012f);
        m.quad({c - ww + .1f, .85f, -.27f}, {c + ww - .1f, .85f, -.27f}, {c + ww - .1f, fr - .6f, -.27f}, {c - ww + .1f, fr - .6f, -.27f});
        m.st = S(0x8a7444, M_METAL, .35f, 0, .9f);
        for (int k = 1; k < 4; k++) m.bbox({c - ww + k * ww * .5f - .02f, .85f, -.27f}, {c - ww + k * ww * .5f + .02f, fr - .6f, -.24f}, 28);
        for (int k = 1; k < 4; k++) m.bbox({c - ww, lerp(.85f, fr - .6f, k * .25f) - .02f, -.27f}, {c + ww, lerp(.85f, fr - .6f, k * .25f) + .02f, -.24f}, 19);
      }
    }
    if (w > 6.4f) decal(m, {x0 + w * .5f - 3, l.G - 1.05f, .02f}, {6, 0, 0}, {0, .9f, 0}, tBank, .04f);
    hold(m, {x0, 0, 0}, {x0 + w, .55f, .22f}, SF_CONCRETE);
  }
  void fireHouse(MB &m, float x0, float w, const Lot &l) {
    m.st = wallOf(l);
    if (!farView) flatWall(m, x0, x0 + w, 0, l.G);
    float c = x0 + w * .5f, hw = std::min(2.1f, w * .4f);
    m.st = S(0xb3141b, M_CARPAINT, .35f);
    m.bbox({c - hw, 0, 0}, {c + hw, 3.6f, .05f}, 16);
    if (farView) return;
    m.st = S(0x9ab0b4, M_PLAIN, .06f);
    for (int i = 0; i < 4; i++) m.bbox({c - hw + .2f + i * hw * .48f, 2.0f, .05f}, {c - hw + .2f + i * hw * .48f + hw * .36f, 2.6f, .06f}, 16);
    m.st = S(0x7a0c12, M_CARPAINT, .4f);
    for (int i = 1; i < 6; i++) m.bbox({c - hw, i * .6f, .05f}, {c + hw, i * .6f + .02f, .06f}, 16);
    m.st = S(l.trim, M_STONE, .8f, 0, 1);
    for (float s : {-hw - .4f, hw}) m.bbox({c + s, 0, 0}, {c + s + .4f, 3.8f, .16f}, 16);
    m.bbox({c - hw - .4f, 3.8f, 0}, {c + hw + .4f, 4.6f, .2f}, 16);
    decal(m, {c - hw, 3.86f, .21f}, {hw * 2, 0, 0}, {0, hw * 2 / 5.83f, 0}, tFireHouse);
    flagpole(m, c, 4.9f, 0);
  }

  void module(MB &m, const Lot &l, const Module &q, int seed, float walk) {
    switch (q.kind) {
      case MD_SHOP:
        shopLite(m, q.x, q.w, l.G, q.art, l.trim, seed);
        break;
      case MD_OLD:
        if (farView) {
          m.st = S(0xffffff, M_SHOPWIN, .1f);
          float u = q.art * 25.2f + 2.7f;
          m.quadUV({q.x + .3f, 0, -.04f}, {q.x + q.w - .3f, 0, -.04f}, {q.x + q.w - .3f, 3.05f, -.04f}, {q.x + .3f, 3.05f, -.04f}, {u, 0, u + q.w, 3});
          m.st = S({.8f, .8f, .8f}, M_SIGN, .5f, .05f, 1);
          m.quadUV({q.x + .1f, 3.05f, .1f}, {q.x + q.w - .1f, 3.05f, .1f}, {q.x + q.w - .1f, 3.95f, .1f}, {q.x + .1f, 3.95f, .1f}, tShop[q.art]);
        } else {
          Rng rg(seed);
          storefront(m, q.x, q.w, q.art, l.G, l.trim, rg, rg.chance(.12f));
        }
        break;
      case MD_DOOR:
        tenementDoor(m, q.x, q.w, l, seed);
        break;
      case MD_STOOP:
        if (!farView) {
          BStyle b{l.wall, l.trim, M_BRICK, 3, 2, 0, false, false};
          Rng rg(seed);
          stoop(m, {m.X.m[12], m.X.m[13], m.X.m[14]}, q.x, q.w, l.G, b, rg);
        }
        break;
      case MD_LOBBY:
        lobby(m, q.x, q.w, l, q.art);
        break;
      case MD_APT:
        canopyDoor(m, q.x, q.w, l, seed, walk);
        break;
      case MD_HOTEL:
        hotelDoor(m, q.x, q.w, l, q.art);
        break;
      case MD_DOCK:
        dock(m, q.x, q.w, l, seed);
        break;
      case MD_THEATRE:
        theatre(m, q.x, q.w, l, q.art);
        break;
      case MD_GARAGE:
        garageDoor(m, q.x, q.w, l);
        break;
      case MD_BANK:
        bank(m, q.x, q.w, l);
        break;
      case MD_GATE:
        gates(m, q.x, q.w, l, seed, q.art == 1);
        break;
      case MD_FIRE:
        fireHouse(m, q.x, q.w, l);
        break;
      default:
        groundWall(m, q.x, q.w, l, seed);
        break;
    }
  }
  // ---- upper floors, roofs and lots without a building ----
  // Fire escape with cut-out railings and gratings: cheap enough for every tenement.
  void escapeLite(MB &m, float x, float w, float base, int floors, float F, int seed) {
    const float D = 1.0f;
    Rng r(seed);
    auto iron = [&] { m.st = S(0xffffff, M_SIGN, .6f); };
    auto grate = [&](vec3 a, vec3 b, vec3 c, vec3 d, float len2) {
      iron();
      vec4 u = tGrate;
      u.z = lerp(u.x, u.z, std::min(1.f, len2 / 3.2f));
      m.quadUV(a, b, c, d, u);
    };
    for (int f = 0; f < floors; f++) {
      float y = base + f * F + .62f;
      if (farView) {
        iron();
        m.quadUV({x, y, D}, {x + w, y, D}, {x + w, y + .95f, D}, {x, y + .95f, D}, tRail);
        continue;
      }
      grate({x, y, D}, {x + w, y, D}, {x + w, y, .02f}, {x, y, .02f}, w);
      iron();
      vec4 e = tRail;
      e.z = lerp(e.x, e.z, .42f);
      m.quadUV({x, y, D}, {x + w, y, D}, {x + w, y + .95f, D}, {x, y + .95f, D}, tRail);
      m.quadUV({x, y, 0}, {x, y, D}, {x, y + .95f, D}, {x, y + .95f, 0}, e);
      m.quadUV({x + w, y, D}, {x + w, y, 0}, {x + w, y + .95f, 0}, {x + w, y + .95f, D}, e);
      m.st = S(0x1d2322, M_METAL, .6f, 0, .15f);
      m.bbox({x, y - .09f, D - .02f}, {x + w, y, D + .03f}, 16 | 3);
      for (float s : {x + .05f, x + w - .05f}) {
        m.cyl({s, y - .05f, D}, {s, y - .85f, .02f}, .018f, .018f, 4, false);
        m.bbox({s - .02f, y - .08f, 0}, {s + .02f, y - .01f, D}, 48);
      }
      if (f + 1 < floors) {
        bool fl = f & 1;
        vec3 a{fl ? x + w - .3f : x + .3f, y, .55f}, b{fl ? x + .7f : x + w - .7f, y + F, .55f};
        for (float s : {-.24f, .24f}) m.cyl(a + vec3{0, 0, s}, b + vec3{0, 0, s}, .028f, .028f, 4, false);
        vec3 k{0, 0, .22f};
        grate(a - k, a + k, b + k, b - k, 1.0f);
      } else {
        for (float s : {.25f, .6f}) m.cyl({x + w * .5f + s, y, .1f}, {x + w * .5f + s, y + F + .8f, .1f}, .018f, .018f, 4, false);
        for (int i = 1; i < 11; i++) m.cyl({x + w * .5f + .25f, y + i * .37f, .1f}, {x + w * .5f + .6f, y + i * .37f, .1f}, .012f, .012f, 3, false);
      }
      if (r.chance(.25f)) {
        m.st = S(0xa8583a, M_PLAIN, .8f);
        float p = x + r.r(.4f, w - .6f);
        m.cyl({p, y, .8f}, {p, y + .22f, .8f}, .08f, .11f, 7);
        foliage(m, {p, y + .4f, .8f}, {.16f, .2f, .14f}, 9, r, .12f, .2f);
      }
    }
    if (farView) return;
    m.st = S(0x1d2322, M_METAL, .6f, 0, .15f);
    float y = base + .62f;
    for (float s : {.3f, .7f}) m.cyl({x + s, y - 1.7f, D - .1f}, {x + s, y + .9f, D - .1f}, .02f, .02f, 4, false);
    for (int i = 0; i < 7; i++) m.cyl({x + .3f, y - 1.6f + i * .36f, D - .1f}, {x + .7f, y - 1.6f + i * .36f, D - .1f}, .013f, .013f, 3, false);
  }
  void waterTankFar(vec3 p, float s) {
    MB m = mb();
    m.X = mAt(p);
    m.st = S(0x2a2c2c, M_METAL, .7f);
    for (float x : {-1.2f, 1.2f})
      for (float z : {-1.2f, 1.2f})
        m.quad({x * s - .13f, 0, z * s - x * .1f}, {x * s + .13f, 0, z * s + x * .1f}, {x * s + .1f, 3.5f * s, z * s + x * .1f},
               {x * s - .1f, 3.5f * s, z * s - x * .1f});
    m.quad({-1.3f * s, 3.2f * s, 1.3f * s}, {1.3f * s, 3.2f * s, 1.3f * s}, {1.3f * s, 3.2f * s, -1.3f * s}, {-1.3f * s, 3.2f * s, -1.3f * s});
    m.st = S(0x6a4a34, M_WOOD, .9f);
    m.cyl({0, 3.5f * s, 0}, {0, 6.6f * s, 0}, 1.65f * s, 1.55f * s, 6, false);
    m.st = S(0x3c3834, M_ROOF);
    m.cyl({0, 6.6f * s, 0}, {0, 7.9f * s, 0}, 1.75f * s, .05f, 6, false);
  }
  // Tar, parapet and what stands on it. top: the last tier, which carries the machinery.
  void roof(const Lot &l, const Tier &t, bool top) {
    Rng r(l.seed * 7 + (int)(t.y1 * 3));
    static const unsigned tar[] = {0x3c3a38, 0x4a4744, 0x5e5850, 0x8a8a86, 0x55504a};
    unsigned rc = tar[(l.seed + (int)t.y0) % 5];
    float y = CURB + t.y1, ph = l.use == US_GARAGE ? 1.1f : l.H < 9 ? .6f : .85f;
    padPoly(t.p, y, S(rc, M_ROOF, .9f), Finish(), 0);
    size_t n = t.p.size();
    bool corn = l.use == US_TENEMENT || l.use == US_BROWNSTONE;
    for (size_t i = 0; i < n; i++) {  // parapet; tenements carry a pressed-metal cornice on the street side
      vec2 a = t.p[i], b = t.p[(i + 1) % n];
      float w = len(b - a);
      if (w < .2f) continue;
      vec3 rr{(b.x - a.x) / w, 0, (b.y - a.y) / w}, nn = cross(rr, vec3{0, 1, 0});
      MB m = facade({a.x, y, a.y}, rr, nn);
      bool front = t.face[i] >= FC_STREET;
      if (farView && t.face[i] == FC_PARTY) continue;
      m.st = front ? S(rgb(corn ? l.wall : l.trim) * .95f, corn ? M_BRICK : M_STONE, .9f, 0, .5f) : wallOf(l, .86f);
      flatWall(m, 0, w, 0, ph);
      if (farView) {
        if (corn && front) {
          m.st = S(l.trim, M_PLAIN, .7f);
          m.quad({0, -.1f, .02f}, {w, -.1f, .02f}, {w, .45f, .6f}, {0, .45f, .6f});
        }
        continue;
      }
      m.quad({w, 0, -.28f}, {0, 0, -.28f}, {0, ph, -.28f}, {w, ph, -.28f});
      m.st = S(rgb(l.trim) * .9f, M_STONE, .8f, 0, 1);
      m.bbox({0, ph, -.32f}, {w, ph + .08f, .04f}, 3);
      if (!front) continue;
      if (corn) {
        m.st = S(l.trim, M_PLAIN, .7f);
        m.bbox({-.03f, -.25f, 0}, {w + .03f, .1f, .22f}, 16);
        m.bbox({-.08f, .1f, 0}, {w + .08f, .36f, .5f}, 16);
        m.bbox({-.1f, .36f, -.05f}, {w + .1f, .46f, .64f});
        int nd = std::max(3, (int)(w / .8f));
        for (int k = 0; k <= nd; k++) {
          float x = lerp(.12f, w - .12f, (float)k / nd);
          m.bbox({x - .08f, -.2f, .22f}, {x + .08f, .1f, .44f}, 16 | 8);
        }
      } else if (l.mat == M_FACADE && l.style != 4 && l.style != 2) {
        m.bbox({-.05f, -.3f, 0}, {w + .05f, .05f, .3f}, 16);
        m.bbox({-.1f, .05f, 0}, {w + .1f, .22f, .45f}, 16);
      }
    }
    // room for a stair head, tanks and machines
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f}, c{0, 0};
    for (vec2 q : t.p) {
      lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
      hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
      c = c + q * (1.f / n);
    }
    float sx = hi.x - lo.x, sz = hi.y - lo.y;
    if (!top || sx < 5 || sz < 5) return;
    MB m = mb();
    auto on = [&](vec2 q, float pad) {
      for (float a : {-pad, pad})
        for (float b : {-pad, pad})
          if (!inside(t.p, q + vec2{a, b})) return false;
      return true;
    };
    auto box = [&](vec2 q, float hx, float hz, float h, Finish f) {
      m.st = f;
      m.bbox({q.x - hx, y, q.y - hz}, {q.x + hx, y + h, q.y + hz}, 4);
    };
    bool high = l.H > 38;
    float bx = high ? std::min(sx * .28f, 9.f) : 1.5f, bz = high ? std::min(sz * .28f, 7.f) : 1.3f, bh = high ? r.r(4, 7) : 2.6f;
    vec2 bp = high ? c : c + vec2{r.r(-.2f, .2f) * sx, r.r(-.2f, .2f) * sz};
    if (on(bp, std::max(bx, bz) * .8f)) {
      box(bp, bx, bz, bh, l.mat == M_CURTAIN ? S(l.wall, M_CORRUGATE, .7f) : wallOf(l, .92f));
      if (!farView) {
        m.st = S(0x4a4846, M_ROOF, .9f);
        m.quad({bp.x - bx - .1f, y + bh + .02f, bp.y + bz + .1f}, {bp.x + bx + .1f, y + bh + .02f, bp.y + bz + .1f},
               {bp.x + bx + .1f, y + bh + .02f, bp.y - bz - .1f}, {bp.x - bx - .1f, y + bh + .02f, bp.y - bz - .1f});
        m.st = S(0x3a4a48, M_METAL, .6f);
        m.bbox({bp.x - .45f, y, bp.y + bz}, {bp.x + .45f, y + 2.05f, bp.y + bz + .04f}, 16);
        solidBox({bp.x - bx, y, bp.y - bz}, {bp.x + bx, y + bh, bp.y + bz}, SF_BRICK);
      }
    }
    bool tank = l.mat != M_CURTAIN && l.use != US_GARAGE && l.use != US_SHED && l.floors >= 4 && r.chance(l.floors > 7 ? .8f : .42f);
    if (tank) {
      float s = l.floors > 12 ? 1.25f : 1.f;
      vec3 p = high ? vec3{bp.x + bx * .3f, y + bh, bp.y} : vec3{lerp(lo.x, hi.x, r.chance(.5f) ? .27f : .73f), y, lerp(lo.y, hi.y, r.r(.3f, .7f))};
      if (on({p.x, p.z}, 1.7f)) {
        if (farView)
          waterTankFar(p, s);
        else
          prop(PR_WATER_TOWER, p, r.r(0, TAU));
      }
    }
    int nu = farView ? (high ? 2 : sx * sz > 350 ? 3 : 0) : clampi((int)(sx * sz / 90), 1, 7);
    int hvacProps = 0;
    for (int i = 0; i < nu; i++) {
      vec2 q{r.r(lo.x + 2, hi.x - 2), r.r(lo.y + 2, hi.y - 2)};
      float hx = r.r(.6f, high ? 2.6f : 1.2f), hz = r.r(.6f, 1.5f), h = r.r(.7f, high ? 2.6f : 1.4f);
      if (!on(q, std::max(hx, hz)) || (fabsf(q.x - bp.x) < bx + hx + .3f && fabsf(q.y - bp.y) < bz + hz + .3f)) continue;
      if (!farView && hvacProps < 2 && hx < 1.35f && hz < 1.15f) {
        prop(PR_ROOF_HVAC, {q.x, y, q.y}, r.chance(.5f) ? 0.f : PI * .5f);
        hvacProps++;
        continue;
      }
      box(q, hx, hz, h, S(rgb(0x8c8f90) * r.r(.8f, 1.1f), M_METAL, .6f, 0, .3f));
      if (!farView && hx > .8f) {
        m.st = S(0x2a2c2e, M_METAL, .6f);
        m.cyl({q.x, y + h, q.y}, {q.x, y + h + .18f, q.y}, std::min(hx, hz) * .7f, std::min(hx, hz) * .7f, 12);
      }
    }
    if (farView) return;
    if (l.H < 34) {
      for (int i = 0; i < 2; i++) {
        vec2 q{r.r(lo.x + 1.5f, hi.x - 1.5f), r.r(lo.y + 1.5f, hi.y - 1.5f)};
        if (!on(q, 1.1f) || fabsf(q.x - bp.x) < bx + 1.3f) continue;
        box(q, .9f, .6f, .35f, S(0x9aa0a0, M_METAL, .5f, 0, .5f));
        m.st = S(0x6a8086, M_PLAIN, .08f);
        m.quad({q.x - .8f, y + .36f, q.y + .5f}, {q.x + .8f, y + .36f, q.y + .5f}, {q.x + .8f, y + .55f, q.y}, {q.x - .8f, y + .55f, q.y});
        m.quad({q.x + .8f, y + .36f, q.y - .5f}, {q.x - .8f, y + .36f, q.y - .5f}, {q.x - .8f, y + .55f, q.y}, {q.x + .8f, y + .55f, q.y});
      }
    }
    for (int i = 0; i < 3; i++) {
      vec2 q{r.r(lo.x + 1, hi.x - 1), r.r(lo.y + 1, hi.y - 1)};
      if (!on(q, .4f)) continue;
      m.st = S(i ? 0x8a8e90 : 0x6a3426, i ? M_METAL : M_BRICK, .7f, 0, .3f);
      if (i) {
        m.cyl({q.x, y, q.y}, {q.x, y + 1.1f, q.y}, .13f, .13f, 8, false);
        m.cyl({q.x, y + 1.1f, q.y}, {q.x, y + 1.4f, q.y}, .24f, .08f, 8);
      } else
        m.bbox({q.x - .35f, y, q.y - .35f}, {q.x + .35f, y + 1.9f, q.y + .35f}, 4);
    }
    if (r.chance(.5f)) {
      vec2 q{r.r(lo.x + 1, hi.x - 1), r.r(lo.y + 1, hi.y - 1)};
      if (on(q, .5f)) {
        m.st = S(0x44484a, M_METAL, .5f);
        m.cyl({q.x, y, q.y}, {q.x, y + 3, q.y}, .02f, .015f, 4, false);
        for (int i = 0; i < 4; i++)
          m.cyl({q.x - .5f + i * .06f, y + 2.9f - i * .22f, q.y}, {q.x + .5f - i * .06f, y + 2.9f - i * .22f, q.y}, .01f, .01f, 3, false);
      }
    }
  }
  // The one garage door of a building that leads somewhere: the edge it is in and its x range there. -1: none, or the plot is too shallow.
  static int garageBay(const Lot &q, int salt, float &a, float &b) {
    for (size_t i = 0; i < q.p.size(); i++)
      if (q.face[i] >= FC_STREET)
        for (auto &m : modules(q, i, salt))
          if (m.kind == MD_GARAGE) {
            vec2 A = q.p[i], r = norm(q.p[(i + 1) % q.p.size()] - A), n{-r.y, r.x};
            a = m.x + .8f;
            b = m.x + m.w - .8f;
            if (inside(q.p, A + r * a - n * (BAY_D + 1)) && inside(q.p, A + r * b - n * (BAY_D + 1))) return (int)i;
          }
    return -1;
  }
  // The solids of a building with a drive-in bay: everything but the bay, and the ramp in it.
  void carveBay(const Poly &p, int e, float a, float b, float top) {
    vec2 A = p[e], r = norm(p[(e + 1) % p.size()] - A), n{-r.y, r.x}, in = n * -1.f, l = r * -1.f, D = A - n * BAY_D,
         c = A + r * ((a + b) * .5f) - n * (BAY_D * .5f);
    Poly strip = clipPoly(p, D, n), mid = clipPoly(clipPoly(strip, A + r * a, r), A + r * b, l);
    auto put = [&](const Poly &q, float y0) {
      if (q.size() > 2 && fabsf(polyArea(q)) > .05f) solidPoly(q, y0, top, SF_BRICK);
    };
    put(clipPoly(p, D, in), 0);
    put(clipPoly(strip, A + r * a, l), 0);
    put(clipPoly(strip, A + r * b, r), 0);
    put(mid, CURB + BAY_H);
    put(clipPoly(mid, A - n * .3f, n), CURB + 3.1f);
    solid(SOL_WEDGE, {c.x, 0, c.y}, {BAY_D * .5f, 0, (b - a) * .5f}, atan2f(in.y, in.x), 0, CURB, CURB + BAY_UP, SF_CONCRETE);
  }
  void buildRuinedStump(const Lot &l, int salt) {  // jagged demolished masonry stump + climbable rubble mound + bent steel I-beams
    if (l.tier.empty()) return;
    const Tier &t = l.tier[0];
    const size_t n = t.p.size();
    if (n < 3) return;
    Rng r(l.seed * 31 + salt * 13 + 7);
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f}, c{0, 0};
    for (vec2 q : t.p) {
      lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
      hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
      c = c + q * (1.f / n);
    }
    const float span = std::max(4.f, std::min(hi.x - lo.x, hi.y - lo.y));
    const float moundH = clampf(2.6f + l.H * .055f, 2.8f, 6.2f);
    const Finish outW = wallOf(l, .62f);
    const Finish inW = S(0x2c2826, M_BRICK, .95f);
    const Finish capW = S(0x4a4642, M_STONE, .96f, 0, .5f);
    const Finish rubW = S(0x524d47, M_ROCK, .96f);

    // 1. Jagged broken perimeter walls (higher near corners, dipped jagged spans between)
    const float thick = .42f;
    for (size_t i = 0; i < n; i++) {
      vec2 a = t.p[i], b = t.p[(i + 1) % n];
      float w = len(b - a);
      if (w < .2f) continue;
      vec3 rr{(b.x - a.x) / w, 0, (b.y - a.y) / w}, nn = cross(rr, vec3{0, 1, 0});
      MB m = facade({a.x, CURB, a.y}, rr, nn);
      int segs = farView ? 2 : clampi((int)(w / 2.6f), 2, 12);
      float prevH = clampf(3.2f + r.r(-.5f, 2.0f), 1.8f, std::min(6.2f, l.H * .45f));
      for (int s = 0; s < segs; s++) {
        float x0 = w * s / segs, x1 = w * (s + 1) / segs;
        float endBias = (s == segs - 1) ? 1.4f : 0.f;
        float h1 = clampf(1.3f + endBias + r.r(0.f, 2.4f) * (s % 2 ? .55f : 1.0f), 1.1f, std::min(5.8f, l.H * .45f));
        float h0 = prevH;
        prevH = h1;
        // Outer charred masonry face
        m.st = outW;
        uint32_t v0 = m.vert({x0, 0, 0}, {0, 0, 1}, {x0, 0});
        m.vert({x1, 0, 0}, {0, 0, 1}, {x1, 0});
        m.vert({x1, h1, 0}, {0, 0, 1}, {x1, h1});
        m.vert({x0, h0, 0}, {0, 0, 1}, {x0, h0});
        m.tri(v0, v0 + 1, v0 + 2);
        m.tri(v0, v0 + 2, v0 + 3);
        if (!farView) {
          // Inner dark scorched face + jagged broken top cap
          m.st = inW;
          uint32_t vi = m.vert({x1, 0, -thick}, {0, 0, -1}, {x1, 0});
          m.vert({x0, 0, -thick}, {0, 0, -1}, {x0, 0});
          m.vert({x0, h0, -thick}, {0, 0, -1}, {x0, h0});
          m.vert({x1, h1, -thick}, {0, 0, -1}, {x1, h1});
          m.tri(vi, vi + 1, vi + 2);
          m.tri(vi, vi + 2, vi + 3);
          m.st = capW;
          m.quad({x0, h0, 0}, {x1, h1, 0}, {x1, h1, -thick}, {x0, h0, -thick});
        }
      }
    }

    // 2. Faceted interior rubble hill rising from perimeter to jagged center peak
    MB m = mb();
    m.st = rubW;
    vec3 peak{c.x + r.r(-span * .12f, span * .12f), CURB + moundH, c.y + r.r(-span * .12f, span * .12f)};
    for (size_t i = 0; i < n; i++) {
      vec2 a = t.p[i], b = t.p[(i + 1) % n];
      vec2 ma = a + (c - a) * .48f, mb_ = b + (c - b) * .48f;
      float yMidA = CURB + moundH * .58f + r.r(-.3f, .45f), yMidB = CURB + moundH * .58f + r.r(-.3f, .45f);
      vec3 pa{a.x, CURB + .35f, a.y}, pb{b.x, CURB + .35f, b.y};
      vec3 qa{ma.x, yMidA, ma.y}, qb{mb_.x, yMidB, mb_.y};
      m.quad(pa, pb, qb, qa);
      vec3 pn = norm(cross(qb - peak, qa - peak));
      uint32_t k0 = m.vert(qa, pn, {qa.x, qa.z});
      m.vert(qb, pn, {qb.x, qb.z});
      m.vert(peak, pn, {peak.x, peak.z});
      m.tri(k0, k0 + 1, k0 + 2);
    }

    if (!farView) {
      // 3. Fractured concrete floor slabs, tinted masonry chunks & snapped steel I-beams
      int nSlabs = clampi((int)(span * 1.4f), 12, 24);
      for (int i = 0; i < nSlabs; i++) {
        float u = r.r(.14f, .86f), v = r.r(.14f, .86f);
        vec2 p2{lerp(lo.x, hi.x, u), lerp(lo.y, hi.y, v)};
        if (!inside(t.p, p2)) continue;
        float distC = len(p2 - vec2{peak.x, peak.z}) / std::max(3.f, span * .6f);
        float py = CURB + std::max(.35f, moundH * (1.f - distC * .75f)) + r.r(-.25f, .35f);
        m.X = mTrans({p2.x, py, p2.y}) * mQuat(qnorm(qaxis(r.dir(), r.r(.2f, 2.9f))));
        m.st = (i % 3 == 0) ? capW : outW;
        m.box({0, 0, 0}, {r.r(.45f, 1.35f), r.r(.14f, .36f), r.r(.40f, 1.15f)});
      }
      m.X = mat4();
      m.st = S(0x282624, M_METAL, .65f, 0, .55f);
      int nBeams = clampi((int)(span * .7f), 6, 12);
      for (int i = 0; i < nBeams; i++) {
        vec2 p2 = c + (t.p[i % n] - c) * r.r(.15f, .72f);
        vec3 s0{p2.x, CURB + moundH * .35f, p2.y};
        vec3 s1 = s0 + vec3{r.r(-2.2f, 2.2f), r.r(1.8f, 4.8f), r.r(-2.2f, 2.2f)};
        m.cyl(s0, s1, .09f, .07f, 6, false);
      }
      // 4. Low walkable/driveable collision for the ruined stump & central rubble mound
      solidPoly(t.p, 0, CURB + 1.35f, SF_BRICK, true);
      Poly inner = insetPoly(t.p, [&](vec2) { return std::min(3.5f, span * .24f); });
      if (inner.size() >= 3 && fabsf(polyArea(inner)) > 4.f) {
        solidPoly(inner, CURB + 1.2f, CURB + moundH * .72f, SF_BRICK, true);
      }
    }
  }

  void buildBrokenTierCap(const Lot &l, const Tier &t, int salt) {  // jagged broken roof & snapped steel columns after upper setback collapse
    Rng r(l.seed * 19 + salt * 11 + 3);
    const float y = CURB + t.y1;
    padPoly(t.p, y, S(0x3a3734, M_ROCK, .96f), Finish(), 0);
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f}, c{0, 0};
    for (vec2 q : t.p) {
      lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
      hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
      c = c + q * (1.f / t.p.size());
    }
    MB m = mb();
    const Finish outW = wallOf(l, .65f);
    for (size_t i = 0; i < t.p.size(); i++) {
      vec2 a = t.p[i], b = t.p[(i + 1) % t.p.size()];
      float w = len(b - a);
      if (w < .3f) continue;
      vec3 rr{(b.x - a.x) / w, 0, (b.y - a.y) / w}, nn = cross(rr, vec3{0, 1, 0});
      MB fm = facade({a.x, y, a.y}, rr, nn);
      fm.st = outW;
      int segs = farView ? 2 : clampi((int)(w / 3.f), 2, 8);
      for (int s = 0; s < segs; s++) {
        float x0 = w * s / segs, x1 = w * (s + 1) / segs;
        float h0 = r.r(.4f, 2.2f), h1 = r.r(.4f, 2.2f);
        uint32_t k0 = fm.vert({x0, 0, 0}, {0, 0, 1}, {x0, 0});
        fm.vert({x1, 0, 0}, {0, 0, 1}, {x1, 0});
        fm.vert({x1, h1, 0}, {0, 0, 1}, {x1, h1});
        fm.vert({x0, h0, 0}, {0, 0, 1}, {x0, h0});
        fm.tri(k0, k0 + 1, k0 + 2);
        fm.tri(k0, k0 + 2, k0 + 3);
      }
    }
    if (!farView) {
      m.st = S(0x282a2c, M_METAL, .65f, 0, .55f);
      for (int i = 0; i < 8; i++) {
        vec2 p2 = c + (t.p[i % t.p.size()] - c) * r.r(.15f, .65f);
        m.cyl({p2.x, y, p2.y}, {p2.x + r.r(-.9f, .9f), y + r.r(2.0f, 5.2f), p2.y + r.r(-.9f, .9f)}, .11f, .08f, 6, false);
      }
      for (int i = 0; i < 10; i++) {
        vec2 p2{lerp(lo.x, hi.x, r.r(.18f, .82f)), lerp(lo.y, hi.y, r.r(.18f, .82f))};
        if (!inside(t.p, p2)) continue;
        m.X = mTrans({p2.x, y + r.r(.2f, 1.1f), p2.y}) * mQuat(qnorm(qaxis(r.dir(), r.r(.2f, 2.8f))));
        m.st = (i & 1) ? S(0x4c4844, M_STONE, .95f, 0, .5f) : outW;
        m.box({0, 0, 0}, {r.r(.4f, 1.1f), r.r(.14f, .32f), r.r(.35f, .95f)});
      }
      m.X = mat4();
    }
  }

  static bool buildCollapseLot(const Block &b, int lotIdx, int startTier, int endTier, std::vector<CollapseChunkBuild> &outChunks, vec3 &outFootCenter,
                               float &outHeight, float &outRadius, uint32_t &outWallCol, bool &outIsCurtain) {
    outChunks.clear();
    auto lots = plan(b);
    if (lotIdx < 0 || lotIdx >= (int)lots.size()) return false;
    const Lot &l = lots[lotIdx];
    const int nTiers = (endTier > 0 && endTier < (int)l.tier.size()) ? endTier : (int)l.tier.size();
    if (l.tier.empty() || startTier < 0 || startTier >= nTiers) return false;

    const float yLo = CURB + l.tier[startTier].y0;
    const float yHi = CURB + l.tier[nTiers - 1].y1;
    outHeight = yHi - yLo;
    if (outHeight < 2.5f) return false;
    outWallCol = l.wall;
    outIsCurtain = (l.mat == M_CURTAIN);

    vec2 c2{0, 0};
    for (vec2 q : l.tier[startTier].p) c2 = c2 + q * (1.f / l.tier[startTier].p.size());
    float maxR = 4.f;
    for (vec2 q : l.tier[startTier].p) maxR = std::max(maxR, len(q - c2));
    outFootCenter = {c2.x, yLo, c2.y};
    outRadius = maxR;

    const int nBands = outHeight < 15.f ? 2 : 3;
    for (int bi = 0; bi < nBands; bi++) {
      const float by0 = lerp(yLo, yHi, (float)bi / nBands);
      const float by1 = lerp(yLo, yHi, (float)(bi + 1) / nBands);
      Kit tmp;
      tmp.farView = true;  // crisp facade UVs & outline without bloated interior props
      vec2 bandC{0, 0};
      int cCount = 0;
      for (size_t ti = (size_t)startTier; ti < (size_t)nTiers; ti++) {
        const Tier &t = l.tier[ti];
        const float ty0 = CURB + t.y0, ty1 = CURB + t.y1;
        const float cy0 = std::max(ty0, by0), cy1 = std::min(ty1, by1);
        if (cy1 - cy0 < .15f) continue;
        vec2 tc{0, 0};
        for (vec2 q : t.p) tc = tc + q * (1.f / t.p.size());
        bandC = bandC + tc;
        cCount++;
        const size_t n = t.p.size();
        for (size_t i = 0; i < n; i++) {
          vec2 a = t.p[i], bp = t.p[(i + 1) % n];
          float w = len(bp - a);
          if (w < .06f) continue;
          vec3 rr{(bp.x - a.x) / w, 0, (bp.y - a.y) / w}, nn = cross(rr, vec3{0, 1, 0});
          MB m = tmp.facade({a.x, CURB, a.y}, rr, nn);
          if (t.face[i] == FC_PARTY && ti == 0 && l.floors < 9) {
            m.st = wallOf(l, .84f);
            flatWall(m, 0, w, cy0 - CURB, cy1 - CURB);
          } else {
            windows(m, l, w, 0, w, cy0 - CURB, cy1 - CURB);
          }
        }
        // Fractured dark concrete floor-slab cap & underside at band shear joints
        tmp.padPoly(t.p, cy1, bi + 1 == nBands ? S(0x4a4744, M_ROOF, .92f) : S(0x3a3734, M_STONE, .95f, 0, .5f), Finish(), 0);
        // Underside slab + protruding steel girder stubs visible as tiers separate
        if (bi > 0) {
          MB um = tmp.mb();
          um.st = S(0x2e2c2a, M_STONE, .95f, 0, .5f);
          for (size_t i = 1; i + 1 < n; i++) {
            vec3 p0{t.p[0].x, cy0, t.p[0].y}, p1{t.p[i + 1].x, cy0, t.p[i + 1].y}, p2{t.p[i].x, cy0, t.p[i].y};
            uint32_t k0 = um.vert(p0, {0, -1, 0}, {p0.x, p0.z});
            um.vert(p1, {0, -1, 0}, {p1.x, p1.z});
            um.vert(p2, {0, -1, 0}, {p2.x, p2.z});
            um.tri(k0, k0 + 1, k0 + 2);
          }
          um.st = S(0x242628, M_METAL, .65f, 0, .55f);
          for (size_t i = 0; i < std::min<size_t>(4, n); i++) {
            vec2 gp = tc + (t.p[i] - tc) * .62f;
            um.cyl({gp.x, cy0 + .2f, gp.y}, {gp.x, cy0 - 1.35f, gp.y}, .10f, .08f, 5, false);
          }
        }
      }
      if (tmp.mesh.i.empty()) continue;
      if (cCount > 0) bandC = bandC * (1.f / cCount);
      else bandC = c2;
      vec3 pivot{bandC.x, (by0 + by1) * .5f, bandC.y};
      for (auto &v : tmp.mesh.v) v.p -= pivot;
      CollapseChunkBuild cb;
      cb.mesh = std::move(tmp.mesh);
      cb.pivot = pivot;
      cb.y0 = by0;
      cb.y1 = by1;
      outChunks.push_back(std::move(cb));
    }
    return !outChunks.empty();
  }

  void raise(const Lot &l, int salt, int blockId = -1, int lotIdx = -1, int maxTiers = -1) {  // one building
    const size_t nTiers = (maxTiers > 0 && maxTiers < (int)l.tier.size()) ? (size_t)maxTiers : l.tier.size();
    const bool topSheared = nTiers < l.tier.size();
    for (size_t ti = 0; ti < nTiers; ti++) {
      const Tier &t = l.tier[ti];
      size_t n = t.p.size();
      bool ground0 = t.y0 < .1f, set = ground0 && fabsf(polyArea(t.p)) < fabsf(polyArea(l.p)) * .98f;
      Lot q = l;
      q.p = t.p;
      q.face = t.face;
      float by = CURB + t.y0, ba = 0, bb = 0;
      int bay = l.use == US_GARAGE && ground0 && !farView ? garageBay(q, salt, ba, bb) : -1;
      for (size_t i = 0; i < n; i++) {
        vec2 a = t.p[i], b = t.p[(i + 1) % n];
        float w = len(b - a);
        if (w < .06f) continue;
        vec3 r{(b.x - a.x) / w, 0, (b.y - a.y) / w}, nn = cross(r, vec3{0, 1, 0});
        MB m = facade({a.x, CURB, a.y}, r, nn);
        int f = t.face[i];
        bool front = f >= FC_STREET && ground0, small = l.use == US_TENEMENT || l.use == US_BROWNSTONE;
        if (front) {
          if (farView) {
            m.st = wallOf(l);
            flatWall(m, 0, w, 0, l.G);
          }
          auto mods = modules(q, i, salt);
          for (size_t k = 0; k < mods.size(); k++)
            bayOpen = bay == (int)i, module(m, l, mods[k], l.seed * 97 + (int)(i * 13 + k) + salt * 5, set ? 3.f : f == FC_STREET ? WALK_ST : WALK_AV);
          if (l.floors < 1) {
            m.st = wallOf(l);
            flatWall(m, 0, w, l.G, t.y1);
            continue;
          }
          if (!farView) {
            m.st = S(l.trim, M_STONE, .7f, 0, 1);
            m.bbox({0, l.G - .08f, 0}, {w, l.G + .16f, .2f}, 16);
          }
          float y0 = l.G;
          if (!farView && small && w > 3) {  // the floor above the shops is modelled
            int nb = std::max(1, (int)roundf(w / 2.1f));
            float bw = w / nb;
            std::vector<Op> ops;
            for (int k = 0; k < nb; k++) ops.push_back({(k + .5f) * bw - .56f, 1.12f, 0});
            m.st = wallOf(l);
            Rng rg(l.seed + (int)i);
            band(m, 0, w, y0, l.F, .85f, 1.85f, ops, l.trim, 0, rg, l.seed + (int)i);
            y0 += l.F;
          }
          if (y0 < t.y1 - .1f) windows(m, l, small ? w * 3.2f / (w / std::max(1.f, roundf(w / 2.1f))) : w, 0, w, y0, t.y1);
          if (l.use == US_TENEMENT && l.floors >= 3 && w > 5 && (l.seed % 5)) {
            float ew = std::min(w * .55f, 4.2f);
            escapeLite(m, (w - ew) * .5f, ew, l.G, l.floors, l.F, l.seed);
          }
          continue;
        }
        if (f == FC_PARTY && ground0 && (small || l.use == US_LOFT || l.use == US_SHED || l.use == US_RETAIL || l.use == US_FIRE || l.floors < 9)) {
          m.st = wallOf(l, .84f);
          flatWall(m, 0, w, 0, t.y1);
          if (l.use == US_LOFT && w > 12 && l.H > 26) {
            float gw = std::min(w - 2, 17.f);
            decal(m, {(w - gw) * .5f, t.y1 - gw * .42f - 1.2f, .03f}, {gw, 0, 0}, {0, gw * .418f, 0}, tGhost[l.seed % 3]);
          }
          continue;
        }
        windows(m, l, w, 0, w, t.y0, t.y1);
        if (!farView && f == FC_REAR && small && ground0) {
          if (l.seed & 1) escapeLite(m, w * .25f, std::min(3.f, w * .5f), l.G, l.floors, l.F, l.seed + 9);
          downpipe(m, .3f, 0, t.y1);
        }
      }
      if (topSheared && ti + 1 == nTiers)
        buildBrokenTierCap(l, t, salt);
      else
        roof(l, t, ti + 1 == nTiers);
      size_t solBefore = sol.size();
      if (bay >= 0)
        carveBay(t.p, bay, ba, bb, CURB + t.y1);
      else if (!farView)
        solidPoly(t.p, by - (ground0 ? CURB : 0), CURB + t.y1, SF_BRICK);
      if (!farView) {
        const uint8_t bf = (uint8_t)(1 | (l.mat == M_CURTAIN ? 2 : 0));
        for (size_t si = solBefore; si < sol.size(); si++) {
          if (sol[si].surf == SF_BRICK) {
            sol[si].wallCol = l.wall;
            sol[si].wallG = CURB + l.G;
            sol[si].bldFlags = bf;
            sol[si].blockId = (int16_t)blockId;
            sol[si].lotIdx = (int16_t)lotIdx;
            sol[si].tierIdx = (int8_t)ti;
          }
        }
      }
      if (set) {
        padPoly(l.p, CURB + .012f, S(0x9a9288, M_PAVER, .8f), Finish(), 0);
        if (!farView) plazaFurniture(l, t);
      }
    }
    if (topSheared) return;
    if (l.use == US_GARAGE && l.H > 14 && !farView) return;
    if ((l.use == US_LOFT || l.use == US_TENEMENT || l.use == US_RETAIL || l.use == US_SHED) && l.main && l.seed % 7 == 0 && l.H < 45)
      for (size_t i = 0; i < l.p.size(); i++)
        if (l.face[i] == FC_AVENUE && len(l.p[(i + 1) % l.p.size()] - l.p[i]) > 7.5f) {
          vec2 a = l.p[i], b = l.p[(i + 1) % l.p.size()];
          float L = len(b - a);
          if (farView) {
            float w = std::min(L - 1, 13.f);
            hoarding(a, b, CURB + l.H + .2f, w, l.seed % 6);
          } else {
            vec3 r{(b.x - a.x) / L, 0, (b.y - a.y) / L}, n = cross(r, vec3{0, 1, 0});
            vec2 mid = (a + b) * .5f;
            prop(PR_ROOF_BOARD_0 + (l.seed % 6), vec3{mid.x, CURB + l.H + .2f, mid.y} - n * 1.2f, atan2f(r.z, r.x));
          }
          break;
        }
  }
  void hoardingProp(int k) {  // destructible rooftop billboard centered at origin, front facing +z
    MB m = mb();
    const float w = 9.2f, h = w * .4545f, leg = 2.0f, x0 = -w * .5f, x1 = w * .5f;
    decal(m, {x0, leg, .02f}, {w, 0, 0}, {0, h, 0}, tBoards[k % 6], .05f);
    m.st = S(0x2b3032, M_METAL, .6f);
    m.quad({x1, leg, -.06f}, {x0, leg, -.06f}, {x0, leg + h, -.06f}, {x1, leg + h, -.06f});
    m.bbox({x0 - .12f, leg - .12f, -.05f}, {x1 + .12f, leg, .06f});
    m.bbox({x0 - .12f, leg + h, -.05f}, {x1 + .12f, leg + h + .12f, .06f});
    for (float q : {x0 - .12f, x1}) m.bbox({q, leg, -.05f}, {q + .12f, leg + h, .06f});
    for (int i = 0; i < 4; i++) {
      float q = lerp(x0 + .5f, x1 - .5f, i / 3.f);
      m.cyl({q, 0, -.12f}, {q, leg + h, -.12f}, .07f, .07f, 5, false);
      m.cyl({q, 0, -2.0f}, {q, leg + h * .7f, -.12f}, .05f, .05f, 4, false);
      m.st = S(0xffe2b0, M_GLOW, .5f, .2f);
      m.box({q, leg - .3f, .95f}, {.16f, .04f, .06f});
      m.st = S(0x2b3032, M_METAL, .6f);
      m.cyl({q, leg - .1f, 0}, {q, leg - .35f, .95f}, .018f, .018f, 4, false);
    }
    solid(SOL_BOX, {0, 0, 0}, {w * .5f, 0, .45f}, 0, 0, leg + h + .1f, leg + h + .1f, SF_METAL, false);
  }
  void roofHvacProp() {
    MB m = mb();
    m.st = S(0x8a8f92, M_METAL, .55f, 0, .35f);
    m.bbox({-1.05f, 0, -.80f}, {1.05f, 1.18f, .80f}, 4);
    m.st = S(0x26292c, M_METAL, .6f, 0, .5f);
    m.cyl({-.42f, 1.18f, 0}, {-.42f, 1.32f, 0}, .46f, .46f, 10);
    m.cyl({.42f, 1.18f, 0}, {.42f, 1.32f, 0}, .46f, .46f, 10);
    m.bbox({-1.07f, .25f, -.55f}, {-1.04f, .95f, .55f});
    solid(SOL_BOX, {0, 0, 0}, {1.08f, 0, .82f}, 0, 0, 1.32f, 1.32f, SF_METAL, false);
  }
  void hoarding(vec2 a, vec2 b, float y, float w, int k) {  // rooftop billboard over the front of a building
    float L = len(b - a);
    vec3 r{(b.x - a.x) / L, 0, (b.y - a.y) / L}, n = cross(r, vec3{0, 1, 0});
    MB m = facade(vec3{a.x, y, a.y} - n * 1.2f, r, n);
    float x = (L - w) * .5f, h = w * .4545f, leg = 2.2f;
    decal(m, {x, leg, .02f}, {w, 0, 0}, {0, h, 0}, tBoards[k], .05f);
    m.st = S(0x2b3032, M_METAL, .6f);
    m.quad({x + w, leg, -.06f}, {x, leg, -.06f}, {x, leg + h, -.06f}, {x + w, leg + h, -.06f});
    if (farView) return;
    m.bbox({x - .12f, leg - .12f, -.05f}, {x + w + .12f, leg, .06f});
    m.bbox({x - .12f, leg + h, -.05f}, {x + w + .12f, leg + h + .12f, .06f});
    for (float q : {x - .12f, x + w}) m.bbox({q, leg, -.05f}, {q + .12f, leg + h, .06f});
    for (int i = 0; i < 4; i++) {
      float q = lerp(x + .5f, x + w - .5f, i / 3.f);
      m.cyl({q, 0, -.12f}, {q, leg + h, -.12f}, .07f, .07f, 5, false);
      m.cyl({q, 0, -2.4f}, {q, leg + h * .7f, -.12f}, .05f, .05f, 4, false);
      m.st = S(0xffe2b0, M_GLOW, .5f, .2f);
      m.box({q, leg - .3f, 1.0f}, {.16f, .04f, .06f});
      m.st = S(0x2b3032, M_METAL, .6f);
      m.cyl({q, leg - .1f, 0}, {q, leg - .35f, 1.0f}, .018f, .018f, 4, false);
    }
  }

  // ---- open ground: plazas, parking lots, building sites ----
  void granite(vec3 lo, vec3 hi, unsigned c, const char *name) {
    ledge(lo, hi, S(c, M_STONE, .35f, 0, 1), SF_CONCRETE, name, S(rgb(c) * 1.12f, M_STONE, .25f, 0, 1), false);
  }
  void plazaFurniture(const Lot &l, const Tier &t) {  // ledges and planters on the open strip in front of a slab
    Rng r(l.seed * 5 + 3);
    static const unsigned g[] = {0x5a5856, 0x7a6a60, 0x8c8a86, 0x4a4c50};
    unsigned gc = g[l.seed % 4];
    float y = CURB;
    for (size_t i = 0; i < l.p.size(); i++)
      if (l.face[i] >= FC_STREET) {
        vec2 a = l.p[i], b = l.p[(i + 1) % l.p.size()], d = norm(b - a), n{-d.y, d.x};
        float L = len(b - a);
        if (L < 18 || (fabsf(d.x) < .995f && fabsf(d.y) < .995f)) continue;
        (void)t;
        for (float s = 4; s + 7 < L - 3; s += 13) {
          if (fabsf(s + 3.5f - L * .5f) < 5.5f) continue;
          vec2 p = a + d * s - n * 1.6f, q = p + d * 6.5f - n * 1.0f;
          vec3 lo{std::min(p.x, q.x), y, std::min(p.y, q.y)}, hi{std::max(p.x, q.x), y + .48f, std::max(p.y, q.y)};
          int k = r.i(3);
          if (k == 0) {
            planter(lo, {hi.x, hi.y + .08f, hi.z}, "Plaza Planter", l.seed + (int)s);
            vec2 c = (p + q) * .5f;
            prop(PR_TREE_A + r.i(3), {c.x, y + .5f, c.y}, r.r(0, 6));
          } else
            granite(lo, hi, gc, "Granite Ledge");
          if (k == 2) prop(PR_BENCH, {(p.x + q.x) * .5f - n.x * 2.2f, y, (p.y + q.y) * .5f - n.y * 2.2f}, faceTo(n));
        }
        vec2 e = a + d * (L * .5f + 3) - n * 1.2f;
        if (r.chance(.6f)) {
          MB m = mb();
          m.X = mAt({e.x, y, e.y});
          m.st = S(rgb(0xb0aca4) * .9f, M_STONE, .5f, 0, 1);
          m.bbox({-.9f, 0, -.9f}, {.9f, .4f, .9f}, 4);
          m.st = S(l.seed & 1 ? 0xb3301b : 0x8a7a50, M_METAL, .35f, 0, l.seed & 1 ? .1f : .9f);
          for (int k = 0; k < 9; k++) {
            float q = k * .7f, q2 = q + .7f;
            m.cyl({cosf(q) * .55f, .4f + k * .3f, sinf(q) * .55f}, {cosf(q2) * .55f, .4f + (k + 1) * .3f, sinf(q2) * .55f}, .16f, .16f, 8);
          }
          solidBox({e.x - .9f, 0, e.y - .9f}, {e.x + .9f, y + .4f, e.y + .9f}, SF_CONCRETE);
          solid(SOL_CYL, {e.x, 0, e.y}, {.6f, 0, .6f}, 0, 0, y + 3, y + 3, SF_METAL);
        }
      }
  }
  // Pocket park between two buildings: steps up to a terrace with a rail, planters and a water wall. Built for sitting; skated after dark.
  void pocket(const Lot &l) {
    padPoly(l.p, CURB + .012f, S(0x8a7a6c, M_PAVER, .8f), Finish(), 0);
    int e = -1;
    for (size_t i = 0; i < l.p.size(); i++)
      if (l.face[i] >= FC_STREET && e < 0) e = (int)i;
    if (e < 0) return;
    vec2 a = l.p[e], b = l.p[(e + 1) % l.p.size()];
    float w = len(b - a), D = 0;
    vec3 r{(b.x - a.x) / w, 0, (b.y - a.y) / w}, n = cross(r, vec3{0, 1, 0});
    for (vec2 q : l.p) D = std::max(D, dot(vec2{a.x - q.x, a.y - q.y}, vec2{n.x, n.z}));
    if (w < 9 || D < 12) return;
    MB m = facade({a.x, CURB, a.y}, r, n);
    Finish gr = S(0x7c7a78, M_STONE, .4f, 0, 1), cap = S(0x9a9894, M_STONE, .3f, 0, 1);
    const float h = .54f, z0 = -4.6f, zb = -D + .5f;
    float c = w * .5f, sw = std::min(3.f, w * .3f);
    m.st = S(0x9a8c7e, M_PAVER, .8f);
    m.quad({.3f, h, z0 - 1.02f}, {w - .3f, h, z0 - 1.02f}, {w - .3f, h, zb}, {.3f, h, zb});
    hold(m, {.3f, -CURB, zb}, {w - .3f, h, z0 - 1.02f}, SF_CONCRETE);
    m.st = gr;
    flatWall(m, .3f, c - sw, 0, h, z0 - 1.02f);
    flatWall(m, c + sw, w - .3f, 0, h, z0 - 1.02f);
    for (int i = 0; i < 3; i++) {
      float y = h * (i + 1) / 3;
      m.st = cap;
      m.bbox({c - sw, 0, z0 - 1.02f}, {c + sw, y, z0 - i * .34f}, 16 | 4);
      if (i < 2)
        hold(m, {c - sw, -CURB, z0 - 1.02f}, {c + sw, y, z0 - i * .34f}, SF_CONCRETE);
      else
        hold(m, {c - sw, -CURB, z0 - 1.02f}, {c + sw, y, z0 - .68f}, SF_CONCRETE);
    }
    for (float s : {-1.f, 1.f}) {
      float x0 = s < 0 ? .5f : c + sw + .3f, x1 = s < 0 ? c - sw - .3f : w - .5f;
      if (x1 - x0 > 1.2f) {
        m.st = gr;
        m.bbox({x0, 0, z0 - 1.02f}, {x1, .46f, z0 - .1f}, 16 | 4 | 8);
        m.st = cap;
        m.bbox({x0 - .03f, .42f, z0 - 1.02f}, {x1 + .03f, .48f, z0 - .07f}, 16);
        hold(m, {x0, -CURB, z0 - 1.02f}, {x1, .48f, z0 - .1f}, SF_CONCRETE);
        edgeRail(m, {x0, .48f, z0 - .1f}, {x1, .48f, z0 - .1f}, SF_CONCRETE, "Pocket Park Ledge");
        m.st = S(0x4a3424, M_PLAIN, .95f);
      }
    }
    if (!farView) {
      vec3 ra = xform(m.X, {c, h + .72f, z0 - 1.5f}), rb = xform(m.X, {c, .72f, z0 + .55f});
      pipeRail(ra, rb, .03f, S(0xb8bcc0, M_METAL, .25f, 0, .9f), "Three Stair Rail", 1.4f);
    }
    m.st = S(0x5a5c5e, M_STONE, .25f, 0, 1);
    m.bbox({1.2f, h, zb}, {w - 1.2f, h + 4.2f, zb + .5f}, 4);
    hold(m, {1.2f, 0, zb}, {w - 1.2f, h + 4.2f, zb + .5f}, SF_CONCRETE, false);
    m.st = S(0x2c383e, M_STONE, .06f, 0, .5f);
    flatWall(m, 1.6f, w - 1.6f, h + .3f, h + 4.1f, zb + .53f);
    if (!farView)
      for (int i = 0; i < 26; i++) {
        float x = lerp(1.7f, w - 1.9f, fmodf(i * .618f, 1)), y1 = h + 4.1f - fmodf(i * .37f, 1) * .8f;
        m.st = S(i % 3 ? 0xa8bcc4 : 0xd8e4e8, M_PLAIN, .15f, .012f);
        m.quad({x, h + .4f, zb + .54f}, {x + .05f, h + .4f, zb + .54f}, {x + .03f, y1, zb + .54f}, {x + .015f, y1, zb + .54f});
      }
    m.st = gr;
    m.bbox({1.0f, h, zb + .5f}, {w - 1.0f, h + .42f, zb + 2.0f}, 16 | 4);
    hold(m, {1.0f, 0, zb + .5f}, {w - 1.0f, h + .42f, zb + 2.0f}, SF_CONCRETE);
    edgeRail(m, {1.0f, h + .42f, zb + 2.0f}, {w - 1.0f, h + .42f, zb + 2.0f}, SF_CONCRETE, "Fountain Ledge");
    m.st = S(0x9ac0c8, M_WATER, .1f);
    m.quad({1.2f, h + .43f, zb + 1.85f}, {w - 1.2f, h + .43f, zb + 1.85f}, {w - 1.2f, h + .43f, zb + .5f}, {1.2f, h + .43f, zb + .5f});
    if (farView) return;
    Rng rg(l.seed);
    for (float s : {.18f, .82f})
      for (float z = z0 - 4; z > zb + 4; z -= 5) {
        vec3 p = xform(m.X, {w * s, h, z});
        prop(PR_TREE_A + rg.i(3), p, z);
        vec3 q = xform(m.X, {w * (s < .5f ? s + .16f : s - .16f), h, z - 2.2f});
        prop(PR_BENCH, q, faceTo(vec2{r.x, r.z} * (s < .5f ? 1.f : -1.f)));
      }
    vec3 q = xform(m.X, {c + 1.5f, h, z0 - 3});
    prop(PR_TRASH, q);
  }
  void parkingLot(const Lot &l, int salt) {
    padPoly(l.p, CURB + .012f, S(0x46464a, M_ASPHALT, .95f), Finish(), 0);
    int e = -1;
    for (size_t i = 0; i < l.p.size(); i++)
      if (l.face[i] >= FC_STREET && e < 0) e = (int)i;
    if (e < 0) return;
    vec2 a = l.p[e], b = l.p[(e + 1) % l.p.size()];
    float w = len(b - a);
    vec3 r{(b.x - a.x) / w, 0, (b.y - a.y) / w}, n = cross(r, vec3{0, 1, 0});
    MB m = facade({a.x, CURB, a.y}, r, n);
    for (auto &s : stalls(l)) {
      MB q = mb();
      q.X = mAt({s.p.x, CURB, s.p.z}, s.yaw);
      q.st = S(0xd8d4c4, M_PAINT, .7f);
      for (float z : {-1.35f, 1.35f}) q.quad({-2.4f, .02f, z + .05f}, {2.4f, .02f, z + .05f}, {2.4f, .02f, z - .05f}, {-2.4f, .02f, z - .05f});
    }
    if (farView) return;
    float gx = w * .5f;
    for (float s : {0.f, 1.f}) {
      float x0 = s < .5f ? .3f : gx + 3.4f, x1 = s < .5f ? gx - 3.4f : w - .3f;
      if (x1 - x0 < 1) continue;
      fence(xform(m.X, {x0, 0, -.15f}), xform(m.X, {x1, 0, -.15f}), 2.4f);
    }
    vec3 rdir = xdir(m.X, {1, 0, 0});
    float fyaw = atan2f(rdir.z, rdir.x);
    prop(PR_PARKBOOTH, xform(m.X, {gx + 4.3f, 0, -2.0f}), fyaw);
    prop(PR_PARKSIGN, xform(m.X, {gx - 3.6f, 0, -.1f}), fyaw);
    (void)salt;
  }
  static std::vector<Spot> stalls(const Lot &l) {  // two rows of cars nose to the side walls
    std::vector<Spot> o;
    int e = -1;
    for (size_t i = 0; i < l.p.size(); i++)
      if (l.face[i] >= FC_STREET && e < 0) e = (int)i;
    if (e < 0) return o;
    vec2 a = l.p[e], b = l.p[(e + 1) % l.p.size()], d = norm(b - a), n{-d.y, d.x};
    float w = len(b - a), D = 0;
    for (vec2 q : l.p) D = std::max(D, dot(a - q, n));
    for (int s = 0; s < (w < 14 ? 1 : 2); s++)
      for (float z = 6; z < D - 2; z += 2.75f) {
        vec2 q = a + d * (s ? w - 3 : 3) - n * z;
        if (!inside(l.p, q + d * 2.f) || !inside(l.p, q - d * 2.f)) continue;
        float yaw = atan2f(d.y, d.x) + (s ? 0 : PI);
        o.push_back({{q.x, CURB, q.y}, yaw, 3});
      }
    return o;
  }
  // Steel frame going up behind a plywood fence, with a tower crane.
  static Finish yelRail() { return S(0xe0a818, M_METAL, .5f); }
  void site(const Lot &l) {
    padPoly(l.p, CURB + .01f, S(0x7a6a54, M_GRASS, .95f), Finish(), 0);
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
    for (vec2 q : l.p) {
      lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
      hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
    }
    Poly in = wound(insetPoly(l.p, [](vec2) { return 1.6f; }));
    if (in.size() < 3) return;
    MB m = mb();
    int nx = std::max(2, (int)((hi.x - lo.x) / 7)), nz = std::max(2, (int)((hi.y - lo.y) / 7));
    Finish steel = S(0x7a3420, M_METAL, .7f), slabs = S(0x9a948a, M_STONE, .9f, 0, .5f);
    if (!farView) {  // it can be climbed: real floors, real columns, and a steel stair up the blind side
      solidPoly(in, 0, CURB + .02f, SF_CONCRETE);
      for (int f = 1; f < l.floors - 1; f++) solidPoly(in, CURB + l.G + (f - 1) * l.F - .23f, CURB + l.G + (f - 1) * l.F + .02f, SF_CONCRETE);
      for (int i = 0; i <= nx; i++)
        for (int k = 0; k <= nz; k++) {
          vec2 q{lerp(lo.x + 1.9f, hi.x - 1.9f, (float)i / nx), lerp(lo.y + 1.9f, hi.y - 1.9f, (float)k / nz)};
          if (inside(l.p, q)) solidBox({q.x - .16f, 0, q.y - .16f}, {q.x + .16f, CURB + l.H + .6f, q.y + .16f}, SF_METAL, true);
        }
      int se = -1;
      float best = 8.4f;
      vec2 mid{0, 0};
      for (vec2 q : in) mid = mid + q * (1.f / in.size());
      for (size_t e = 0; e < in.size(); e++) {
        vec2 a = in[e], b = in[(e + 1) % in.size()], c = (a + b) * .5f;
        bool blind = true;
        for (size_t i = 0; i < l.p.size(); i++)
          if (l.face[i] >= FC_STREET) {
            vec2 u = l.p[i], w = norm(l.p[(i + 1) % l.p.size()] - u);
            if (fabsf((c.x - u.x) * w.y - (c.y - u.y) * w.x) < 2.4f) blind = false;
          }
        if (blind && len(b - a) > best) {
          best = len(b - a);
          se = (int)e;
        }
      }
      if (se >= 0) {
        vec2 a = in[se], d = norm(in[(se + 1) % in.size()] - a), n{-d.y, d.x};
        if (dot(n, a - mid) < 0) n = n * -1.f;
        float yaw = atan2f(d.y, d.x);
        for (int f = 0; f + 2 < l.floors; f++) {
          float y = CURB + (f ? l.G + (f - 1) * l.F : 0) + .02f, h = f ? l.F : l.G;
          int k = (int)ceilf(h / .28f);
          for (int i = 0; i < k; i++) {
            vec2 q = a + d * (.9f + (i + .5f) * .36f) + n * .72f;
            float t = y + h * (i + 1) / k;
            solid(SOL_BOX, {q.x, 0, q.y}, {.19f, 0, .62f}, yaw, t - .3f, t, t, SF_METAL, true);
            m.st = S(0x6a6e70, M_METAL, .6f, 0, .4f);
            m.X = mAt({q.x, t, q.y}, yaw);
            m.box({0, -.02f, 0}, {.19f, .02f, .6f});
            if (i % 5 == 0) {
              m.st = yelRail();
              m.box({0, .5f, n.x * -d.y + n.y * d.x > 0 ? .6f : -.6f}, {.02f, .5f, .02f});
            }
            m.X = mat4();
          }
          {
            vec2 q = a + d * (1.5f + k * .36f) + n * .72f;
            float t = y + h;
            mat4 X = mAt({q.x, t, q.y}, yaw);
            solid(SOL_BOX, {q.x, 0, q.y}, {.6f, 0, .72f}, yaw, t - .3f, t, t, SF_METAL, true);
            m.st = S(0x6a6e70, M_METAL, .6f, 0, .4f);
            m.X = X;
            m.box({0, -.05f, 0}, {.6f, .05f, .72f});
            m.st = yelRail();
            for (float o : {-.6f, .6f}) m.box({.58f, .5f, o}, {.025f, .5f, .025f});
            for (float o : {.5f, 1.f}) m.box({.58f, o, 0}, {.025f, .025f, .6f});
            m.X = mat4();
            vec2 g = q + d * .58f;
            solid(SOL_BOX, {g.x, 0, g.y}, {.04f, 0, .66f}, yaw, t, t + 1.02f, t + 1.02f, SF_METAL, true);
          }
          vec2 u = a + d * .9f + n * 1.32f, w = a + d * (.9f + k * .36f) + n * 1.32f;
          m.st = yelRail();
          strut(m, {u.x, y + 1, u.y}, {w.x, y + h + 1, w.y}, .05f, .05f);
          m.st = S(0x6a6e70, M_METAL, .6f, 0, .4f);
          for (float o : {.12f, 1.32f}) {
            vec2 g = a + n * o + d * .9f, j = a + n * o + d * (.9f + k * .36f);
            strut(m, {g.x, y - .1f, g.y}, {j.x, y + h - .1f, j.y}, .05f, .2f);
          }
        }
      }
    }
    for (int f = 0; f <= l.floors; f++) {
      float y = CURB + (f ? l.G + (f - 1) * l.F : 0);
      bool open = f > l.floors - 2;
      if (!open || f == 0) {
        padPoly(in, y + .02f, slabs, slabs, f ? .25f : 0);
        if (f && !farView) {
          m.st = slabs;
          vec3 dn{0, -1, 0};
          uint32_t k0 = 0;
          for (size_t i = 0; i < in.size(); i++) {
            uint32_t v = m.vert({in[i].x, y - .23f, in[i].y}, dn, in[i]);
            if (!i) k0 = v;
            if (i > 1) {
              vec2 p = in[1] - in[0], q = in[2] - in[0];
              if (p.x * q.y - p.y * q.x > 0)
                m.tri(k0, v - 1, v);
              else
                m.tri(k0, v, v - 1);
            }
          }
        }
      }
      if (f == l.floors) break;
      float y1 = CURB + l.G + f * l.F;
      for (int i = 0; i <= nx; i++)
        for (int k = 0; k <= nz; k++) {
          vec2 q{lerp(lo.x + 1.9f, hi.x - 1.9f, (float)i / nx), lerp(lo.y + 1.9f, hi.y - 1.9f, (float)k / nz)};
          if (!inside(l.p, q)) continue;
          if (farView) {
            if (f || (i % nx && k % nz)) continue;
            y1 = CURB + l.H;
          }
          m.st = steel;
          m.bbox({q.x - .16f, y, q.y - .16f}, {q.x + .16f, y1 + (open ? .6f : 0), q.y + .16f}, 12 | (farView ? 18 : 0));
          if (open && i < nx && !farView) m.bbox({q.x, y1 - .3f, q.y - .1f}, {lerp(lo.x + 1.9f, hi.x - 1.9f, (i + 1.f) / nx), y1, q.y + .1f}, 3);
        }
      if (f > 2 && f < l.floors - 1 && (!farView || f > l.floors - 5))
        for (size_t e = 0; e < in.size(); e++) {
          vec2 a = in[e], b = in[(e + 1) % in.size()];
          MB q = mb();
          q.st = S(f % 2 ? 0xf07820 : 0x3a78c0, M_CLOTH, .9f);
          if ((f + e) % 3) q.quad({a.x, y, a.y}, {b.x, y, b.y}, {b.x, y + 1.3f, b.y}, {a.x, y + 1.3f, a.y});
        }
    }
    for (size_t i = 0; i < l.p.size(); i++)
      if (l.face[i] >= FC_STREET) {
        vec2 a = l.p[i], b = l.p[(i + 1) % l.p.size()];
        float w = len(b - a);
        vec3 r{(b.x - a.x) / w, 0, (b.y - a.y) / w};
        MB q = facade({a.x, CURB, a.y}, r, cross(r, vec3{0, 1, 0}));
        q.st = S(0x2f5a8a, M_PLY, .8f);
        const float g0 = w * .5f - .9f, g1 = w * .5f + .9f;
        if (farView) {
          q.bbox({0, 0, -.06f}, {w, 2.5f, 0});
          continue;
        }
        tileRun(PR_HOARDING, xform(q.X, {0, 0, -.03f}), xform(q.X, {g0, 0, -.03f}), 3.0f);
        tileRun(PR_HOARDING, xform(q.X, {g1, 0, -.03f}), xform(q.X, {w, 0, -.03f}), 3.0f);
        q.bbox({g0 - .08f, 2.5f, -.1f}, {g1 + .08f, 2.72f, .04f}); /* the workers' gate */
      }
    // the crane: lattice mast, slewing jib, counterweight, hook
    float H = l.H + 22, yaw = l.seed * .7f;
    vec2 c{lerp(lo.x, hi.x, .5f) + 3, lerp(lo.y, hi.y, .5f)};
    m.X = mAt({c.x, 0, c.y});
    Finish yel = yelRail();
    m.st = yel;
    const float s = .85f;
    if (!farView) solidBox({c.x - s, 0, c.y - s}, {c.x + s, H, c.y + s}, SF_METAL);
    for (float x : {-s, s})
      for (float z : {-s, s}) m.bbox({x - .09f, 0, z - .09f}, {x + .09f, H, z + .09f}, 12);
    float st = farView ? 12.f : 2.4f;
    for (float y = l.H * .7f; y + st < H; y += st)
      for (int k = 0; k < 4; k++) {
        bool q = k & 1, o = k & 2;
        float e = o ? s : -s;
        auto P = [&](float t, float yy) { return q ? vec3{t, yy, e} : vec3{e, yy, t}; };
        m.quad(P(-s, y), P(-s, y + .16f), P(s, y + st + .16f), P(s, y + st));
        if (!farView) m.quad(P(s, y), P(s, y + .16f), P(-s, y + st + .16f), P(-s, y + st));
      }
    m.X = mAt({c.x, H, c.y}, yaw);
    m.st = yel;
    m.bbox({-1.2f, 0, -1.2f}, {1.2f, .7f, 1.2f});
    const float J = 38;
    for (float z : {-.6f, .6f}) m.bbox({-13, .8f, z - .08f}, {J, .96f, z + .08f}, 3);
    m.bbox({0, 2.0f, -.08f}, {J - 1, 2.16f, .08f}, 3);
    st = farView ? 9 : 2;
    for (float x = 0; x + st < J; x += st)
      for (float z : {-.6f, .6f}) {
        m.quad({x, .9f, z}, {x + .12f, .9f, z}, {x + st * .5f + .12f, 2.1f, 0}, {x + st * .5f, 2.1f, 0});
        m.quad({x + st, .9f, z}, {x + st + .12f, .9f, z}, {x + st * .5f + .12f, 2.1f, 0}, {x + st * .5f, 2.1f, 0});
      }
    m.bbox({-.35f, .7f, -.35f}, {.35f, 6.5f, .35f}, 12);
    m.quad({0, 6.4f, 0}, {.1f, 6.5f, 0}, {J * .7f, 2.2f, 0}, {J * .7f, 2.1f, 0});
    m.quad({0, 6.4f, 0}, {.1f, 6.5f, 0}, {-12, 1.1f, 0}, {-12, 1, 0});
    m.st = S(0x8a867e, M_STONE, .9f, 0, .5f);
    m.bbox({-13, -1.2f, -.9f}, {-10, .8f, .9f});
    m.st = S(0xe8e4dc, M_PLAIN, .5f);
    m.bbox({.6f, -1.3f, .8f}, {2.2f, .7f, 2.0f});
    if (!farView) {
      m.st = S(0x2a2c2e, M_METAL, .6f);
      m.cyl({24, .8f, 0}, {24, -14, 0}, .02f, .02f, 4, false);
      m.box({24, -14.3f, 0}, {.2f, .35f, .2f});
      m.st = steel;
      m.bbox({22, -16.4f, -.15f}, {26, -16.1f, .15f});
      m.quad({24, -14.6f, 0}, {24.05f, -14.6f, 0}, {25.6f, -16.1f, 0}, {25.5f, -16.1f, 0});
      m.quad({24, -14.6f, 0}, {24.05f, -14.6f, 0}, {22.5f, -16.1f, 0}, {22.4f, -16.1f, 0});
    }
    if (farView) return;
    m.st = S(0xff3020, M_GLOW, .5f, .5f);
    m.ball({0, 6.7f, 0}, {.15f, .15f, .15f}, 6, 4);
    m.ball({J, 1.3f, 0}, {.15f, .15f, .15f}, 6, 4);
  }
  // ---- the layout of every sidewalk: driveways, stops, posts, trees, parking ----
  enum { IT_SUBWAY = PR_COUNT, IT_VENT, IT_STEAM };
  using Street = KitStreet;                                                               // cut: one list per side, pads in order
  static float yawTo(vec2 f) { return atan2f(f.y, f.x); }                                 // yaw whose +x looks along f
  static float faceTo(vec2 f) { return atan2f(f.x, -f.y); }                               // yaw whose -z looks along f: benches and shelters
  static bool ramp57(const Side &s, float x) { return s.st == 57 && x < avX(A10) + 12; }  // the bridge approach runs over this stretch
  static Street furnish(const Block &b, const std::vector<Lot> &lots) {
    Street o;
    Rng r(b.id * 53 + 29);
    const bool city = b.special == BK_CITY || b.special == BK_SKATE;
    int ds = districtAt({(b.x0 + b.x1) * .5f, 0, (b.z0 + b.z1) * .5f});
    bool green = ds == DS_HELLS || ds == DS_TURTLE || ds == DS_UPPER || ds == DS_EAST;
    int steam = 0;
    for (auto &pad : b.pad) {
      auto ss = sides(pad);
      for (auto &s : ss) {
        const bool own = city && !(b.special == BK_SKATE && s.st == 47);
        std::vector<Cut> cut;
        std::vector<vec2> busy, kerb, roof;
        const float L = s.L;
        auto at = [&](float d, float in) {
          vec2 p = s.a + s.d * d - s.n * in;
          return vec3{p.x, CURB, p.y};
        };
        auto open = [&](const std::vector<vec2> &v, float a, float e) {
          for (vec2 q : v)
            if (a < q.y && e > q.x) return false;
          return true;
        };
        auto tall = [](int k) { return (k >= PR_TREE_A && k <= PR_TREE_C) || k == PR_SHELTER || k == PR_NEWSSTAND || k == PR_CART || k == PR_HOTDOG; };
        auto put = [&](int k, float d, float in, float yaw, float half) {
          if (d - half < 2.2f || d + half > L - 2.2f || !open(busy, d - half, d + half) || (tall(k) && !open(roof, d - half - .8f, d + half + .8f)))
            return false;
          o.item.push_back({k, at(d, in), yaw});
          busy.push_back({d - half, d + half});
          return true;
        };
        if (L > 9)
          for (float d : {2.9f, L - 2.9f}) cut.push_back({d - .8f, d + .8f});
        bool shut = ramp57(s, (s.a.x + s.b.x) * .5f) || (b.i == A10 && b.special == BK_SKATE && s.st == 47);
        busy.push_back({0, 4.2f});
        busy.push_back({L - 4.2f, L});
        kerb.push_back({0, 6.5f});
        kerb.push_back({L - 6.5f, L});
        const bool ave = s.av >= 0 || s.bway;
        float ny = yawTo(s.n), in = yawTo(s.n * -1.f);
        if (own)
          for (auto &l : lots)
            for (size_t e = 0; e < l.p.size(); e++)
              if (l.face[e] >= FC_STREET) {  // what the buildings need at the kerb
                vec2 a = l.p[e], c = l.p[(e + 1) % l.p.size()];
                if (dot(norm(c - a), s.d) < .999f || fabsf(dot(a - s.a, s.n) + s.walk) > .2f) continue;
                float s0 = dot(a - s.a, s.d);
                auto need = [&](float m, float half) {
                  if (m - half > 5 && m + half < L - 5 && !shut) {
                    cut.push_back({m - half, m + half});
                    busy.push_back({m - half - .5f, m + half + .5f});
                    kerb.push_back({m - half - 1, m + half + 1});
                  }
                };
                if (l.use == US_PARKING) {
                  need(s0 + len(c - a) * .5f, 3);
                  continue;
                }
                if (l.use == US_POCKET) continue;
                auto shed = [&] {
                  float w = len(c - a);
                  int n = (int)(w / 3);
                  roof.push_back({s0, s0 + w});
                  for (int k = 0; k < n; k++) o.item.push_back({PR_SHED, at(s0 + (w - n * 3) * .5f + 1.5f + k * 3, s.walk), ny});
                };
                if (l.use == US_SITE) {
                  shed();
                  continue;
                }
                if (l.tier.empty() || fabsf(polyArea(l.tier[0].p)) < fabsf(polyArea(l.p)) * .98f) continue;
                for (auto &m : modules(l, e, b.id)) {
                  float c0 = s0 + m.x + m.w * .5f;
                  if (drives(m.kind))
                    need(m.kind == MD_GATE ? s0 + m.x + (m.w - std::min(m.w - 1.4f, 4.2f)) * .4f + std::min(m.w - 1.4f, 4.2f) * .5f : c0,
                         m.kind == MD_GARAGE ? 3.2f : 2.3f);
                  if (m.kind == MD_APT) busy.push_back({c0 - 2.2f, c0 + 2.2f});
                  if (m.kind == MD_HOTEL || m.kind == MD_THEATRE) {
                    busy.push_back({c0 - 4, c0 + 4});
                    if (!shut && c0 > 12 && c0 < L - 12) {
                      vec2 p = s.a + s.d * c0 + s.n * 1.15f;
                      o.spot.push_back({{p.x, 0, p.y}, 0, 1});
                      kerb.push_back({c0 - 6, c0 + 6});
                      busy.push_back({c0 - 5, c0 + 5});
                    }
                  }
                  if (m.kind == MD_DOCK && c0 > 12 && c0 < L - 12 && !shut) {
                    vec2 p = s.a + s.d * c0 + s.n * 1.3f;
                    o.spot.push_back({{p.x, 0, p.y}, 0, 2});
                    kerb.push_back({c0 - 5, c0 + 5});
                    busy.push_back({c0 - 4.5f, c0 + 4.5f});
                  }
                }
                if (l.floors > 4 && len(c - a) > 11 && l.seed % 11 == 0 && l.use != US_THEATRE && l.use != US_HOTEL && l.use != US_SLAB) {
                  auto ms = modules(l, e, b.id);
                  if (std::none_of(ms.begin(), ms.end(), [&](auto &m) { return drives(m.kind); })) shed();
                }  // a sidewalk shed, but never with its posts in a driveway
              }
        if (s.st == 57 && shut) {
          o.cut.push_back(cut);
          continue;
        }
        bool right = s.av >= 0 && avDir(s.av) != 0 ? (avDir(s.av) > 0) == (s.n.x < 0) : true;
        float first = s.av >= 0 && avDir(s.av) > 0 ? 1 : 0;  // on the right of one-way traffic; buses stop just past the corner
        if (own && L > 40) {
          for (int e = 0; e < 2 && s.av >= 0; e++) {
            int n = (e == 0) == (s.d.y > 0) ? b.n + 1 : b.n;
            if (stationAt(s.av, n) && (s.n.x < 0) == (n & 1)) {
              float d = e ? L - 9.4f : 9.4f;
              o.item.push_back({IT_SUBWAY, at(d, .55f), yawTo(s.d) + (e ? 0 : PI)});
              busy.push_back({d - 3.4f, d + 3.4f});
              for (int k = 0; k < 3; k++) {
                float v = e ? L - 18.f - k * 3.4f : 18.f + k * 3.4f;
                o.item.push_back({IT_VENT, at(v, 1.7f), yawTo(s.d)});
              }
            }
          }
          if (s.av >= 0 && s.av != A12 && s.av != A11 && s.av != APARK && right && (b.n % 2 == 0 || s.av == A5)) {
            float d = first > 0 ? L - 13.5f : 13.5f;
            if (s.av >= 0 && put(PR_SHELTER, d, 1.35f, faceTo(s.n), 3)) kerb.push_back({d - 11, d + 11});
          }
          float h = L * (r.chance(.5f) ? .36f : .63f);
          for (int k = 0; k < 6; k++)
            if (put(PR_HYDRANT, h, .55f, ny, .7f)) {
              kerb.push_back({h - 3.6f, h + 3.6f});
              break;
            } else
              h += 1.7f;
          for (float d = 15; d < L - 9; d += ave ? 26 : 31)
            for (int k = 0; k < 5; k++)
              if (put(PR_LAMP, d + k * 1.3f, .5f, ny, .5f)) break;
          for (int k = 0; k < 2; k++)
            if (r.chance(ave ? .8f : .45f)) put(PR_TRASH, k ? L - 5.2f : 5.2f, .7f, 0, .5f);
          if (ave) {
            float d = r.chance(.5f) ? 6.6f : L - 9.2f;
            int n = 3 + r.i(3);
            if (open(busy, d - .4f, d + n * .56f))
              for (int k = 0; k < n; k++) put(newsKind(r.i(4)), d + k * .56f, .55f, in, .27f);
            if (r.chance(.4f)) put(PR_MAILBOX, L * .5f - 8 + r.r(-4, 4), .6f, in, .5f);
            if (r.chance(.7f)) {
              float p = L * r.r(.3f, .7f);
              if (put(PR_PHONE, p, .7f, in, .45f) && r.chance(.5f)) put(PR_PHONE, p + .95f, .7f, in, .45f);
            }
          }
          bool mid = ds == DS_MIDTOWN || ds == DS_THEATER || ds == DS_EAST || ds == DS_GARMENT;
          if (mid && s.av >= A8 && s.av <= ALEX) {
            if (r.chance(.30f)) put(PR_NEWSSTAND, r.chance(.5f) ? 12.f : L - 12.f, 1.15f, in, 2.2f);
            for (int k = 0; k < 2; k++)
              if (r.chance(.32f)) put(r.chance(.5f) ? PR_HOTDOG : PR_CART, k ? L - 7.6f : 7.6f, 1.0f, faceTo(s.n), 1.3f);
          }
          if ((s.av == A9 || s.av == A2 || ds == DS_TURTLE) && r.chance(.3f)) put(PR_BIKERACK, L * r.r(.25f, .75f), .9f, ny + PI / 2, 1.4f);
          if (mid && ave && r.chance(.35f))
            for (int k = 0; k < 4; k++) put(PR_PLANTER, L * .5f + (k - 1.5f) * 2.6f, .75f, r.r(0, 6), .6f);
          float td = green ? 9.5f : ds == DS_MIDTOWN ? 13.f : 17.f;
          if (s.av == A7 || s.av == A8 || s.bway || (ds == DS_GARMENT && !ave)) td = 26;
          for (float d = r.r(6, 10); d < L - 6; d += td * r.r(.85f, 1.2f))
            if (r.chance(.88f)) put(PR_TREE_A + r.i(3), d, 1.0f, r.r(0, 6), .85f);
          if (!ave && !shut)
            for (int k = 0; k < 4; k++)
              if (r.chance(green ? .55f : .4f)) put(PR_GARBAGE, r.r(8, L - 8), .75f, yawTo(s.d) + (r.chance(.5f) ? PI : 0), 1.0f);
          for (float d = r.r(9, 14); d < L - 8; d += ave ? 38 : 24) put(PR_SIGNPOST, d, .45f, yawTo(s.d), .25f);
          if (own && s.st != 57)
            for (auto &l : lots)
              if (l.tier.size() && l.seed % 4 == 1 && (l.use == US_TENEMENT || l.use == US_RETAIL))
                for (size_t e = 0; e < l.p.size(); e++) {
                  vec2 a = l.p[e], c = l.p[(e + 1) % l.p.size()];
                  if (dot(norm(c - a), s.d) < .999f || fabsf(dot(a - s.a, s.n) + s.walk) > .2f) continue;
                  auto ms = modules(l, e, b.id);
                  for (auto &q : ms)
                    if (q.kind == MD_SHOP || q.kind == MD_OLD) {
                      float d = dot(a - s.a, s.d) + q.x + q.w - .7f;
                      if (d > 5 && d < L - 5) o.item.push_back({PR_AFRAME, at(d, s.walk - .95f), yawTo(s.d) + r.r(-.2f, .2f)});
                      break;
                    }
                }
        }
        // parking: a car every 6.2 m where nothing forbids it
        float hw = s.av >= 0 ? avHW(s.av) : s.bway ? BWAY_HW : stHW(clampi(s.st, ST_LO, ST_HI));
        bool park = !shut && s.av != A12 && (ave || hw < 8) && L > 24 && (s.st < 0 || (s.st > ST_LO && s.st < ST_HI));
        vec2 way = s.d * -1.f;
        if (s.av >= 0 && avDir(s.av)) way = {0, (float)-avDir(s.av)};
        if (s.st >= 0 && stDir(s.st)) way = {(float)stDir(s.st), 0};
        if (s.bway) way = BWAY_D;
        float wy = yawTo(way);
        for (auto &q : o.spot)
          if (q.yaw == 0 && q.want) q.yaw = wy != 0 ? wy : 1e-5f;
        if (park && own && !ave && !steam && r.chance(.12f)) {
          float d = L * r.r(.3f, .7f);
          if (open(kerb, d - 1, d + 1)) {
            steam = 1;
            o.item.push_back({IT_STEAM, at(d, -1.1f), 0});
            kerb.push_back({d - .6f, d + .6f});
          }
        }
        if (park) {
          int n = 0;
          for (float d = 9.6f; d < L - 9.4f; d += 6.1f) {
            if (!open(kerb, d - 2.6f, d + 2.6f)) continue;
            vec2 p = s.a + s.d * d + s.n * 1.15f;
            o.spot.push_back({{p.x, 0, p.y}, wy, 0});
            if (own && ave && !(n++ & 1)) put(PR_METER, d + 2.9f, .4f, wy, .15f);
          }
        }

        o.cut.push_back(cut);
      }
    }
    for (auto &l : lots)
      if (l.use == US_PARKING)
        for (auto &q : stalls(l)) o.spot.push_back(q);
    return o;
  }
  static int newsKind(int k) { return k & 3 ? PR_NEWS2 + (k & 3) - 1 : PR_NEWSBOX; }
  // Legal parking spaces of a block, clear of hydrants, crossings, bus stops and driveways. Position is the middle of the car at road level.
  static void kerbSpots(const Block &b, std::vector<Spot> &out) {
    out = furnish(b, plan(b)).spot;
    out.erase(std::remove_if(out.begin(), out.end(), [](const Spot &q) { return inPark(q.p.x, q.p.z); }), out.end());
    if (b.special == BK_SKATE)
      for (auto &q : skateCars())
        if ((q.p.z < 0) == (b.n == 47)) out.push_back(q);
    out.erase(std::remove_if(out.begin(), out.end(), [](const Spot &q) { return q.p.x > 246 && q.p.x < 266 && fabsf(q.p.z - 1027.5f) < 11; }), out.end());
  }  // nobody parks at the foot of the post office steps: somebody might come down them

  // ---- pavement ----
  // Sidewalk slab with rounded corners, a granite kerb and lowered stretches. The solids follow: ramps really are ramps.
  void pavement(const Poly &pad, const std::vector<std::vector<Cut>> &cuts, size_t first, bool solidToo) {
    const Finish top = S(0xb4aca0, M_SIDEWALK, .9f), kerb = S(0xa09a92, M_STONE, .8f, 0, 1);
    if (farView) {
      padPoly(pad, CURB, top, kerb, CURB);
      return;
    }
    auto ss = sides(pad);
    size_t n = ss.size();
    const float rim = 1.2f, ks = .16f;
    Poly in = wound(insetPoly(pad, [&](vec2) { return rim; }));
    if (in.size() < 3) {
      padPoly(pad, CURB, top, kerb, CURB);
      if (solidToo) solidPoly(pad, 0, CURB, SF_CONCRETE);
      return;
    }
    padPoly(in, CURB, top, Finish(), 0);
    if (solidToo) solidPoly(in, 0, CURB, SF_CONCRETE, true);
    MB m = mb();
    auto P = [&](vec2 q, float y) { return vec3{q.x, y, q.y}; };
    std::vector<float> cut0(n), cut1(n);
    struct Arc {
      vec2 c;
      float r, a0, a1;
    };
    std::vector<Arc> arc(n);
    for (size_t i = 0; i < n; i++) {  // corner i sits between side i-1 and side i
      const Side &p = ss[(i + n - 1) % n], &q = ss[i];
      float turn = acosf(clampf(dot(p.d, q.d), -1, 1)), rr = 2.0f, t = rr * tanf(turn * .5f), cap = std::min(p.L, q.L) * .3f;
      if (t > std::min(cap, 3.2f)) {
        t = std::min(cap, 3.2f);
        rr = t / tanf(turn * .5f);
      }
      vec2 c = q.a + q.d * t - q.n * rr;
      arc[i] = {c, rr, atan2f(p.n.y, p.n.x), 0};
      arc[i].a1 = arc[i].a0 - turn;
      cut1[(i + n - 1) % n] = t;
      cut0[i] = t;
      int k = std::max(2, (int)(turn / .26f));
      vec2 hub = in.size() == n ? q.a - (q.n + p.n) * (rim / (1 + dot(p.n, q.n))) : c;
      for (int j = 0; j < k; j++) {
        float a = lerp(arc[i].a0, arc[i].a1, (float)j / k), e = lerp(arc[i].a0, arc[i].a1, (j + 1.f) / k);
        vec2 u{cosf(a), sinf(a)}, v{cosf(e), sinf(e)};
        vec2 A = c + u * rr, B = c + v * rr, A1 = c + u * (rr - ks), B1 = c + v * (rr - ks);
        m.st = kerb;
        m.quad(P(A, 0), P(B, 0), P(B, CURB), P(A, CURB));
        m.quad(P(A, CURB), P(B, CURB), P(B1, CURB), P(A1, CURB));
        m.st = top;
        uint32_t w = m.vert(P(A1, CURB), {0, 1, 0}, A1);
        m.vert(P(B1, CURB), {0, 1, 0}, B1);
        m.vert(P(hub, CURB), {0, 1, 0}, hub);
        m.tri(w, w + 1, w + 2);
        if (j == 0) {
          vec2 z = p.b - p.d * t - p.n * rim;
          w = m.vert(P(A1, CURB), {0, 1, 0}, A1);
          m.vert(P(hub, CURB), {0, 1, 0}, hub);
          m.vert(P(z, CURB), {0, 1, 0}, z);
          m.tri(w, w + 1, w + 2);
        }
        if (j == k - 1) {
          vec2 z = q.a + q.d * t - q.n * rim;
          w = m.vert(P(B1, CURB), {0, 1, 0}, B1);
          m.vert(P(z, CURB), {0, 1, 0}, z);
          m.vert(P(hub, CURB), {0, 1, 0}, hub);
          m.tri(w, w + 1, w + 2);
        }
      }
      if (solidToo) solid(SOL_CYL, {c.x, 0, c.y}, {rr, 0, rr}, 0, 0, CURB, CURB, SF_CONCRETE, true);
    }
    for (size_t i = 0; i < n; i++) {
      const Side &s = ss[i];
      std::vector<Cut> c = first + i < cuts.size() ? cuts[first + i] : std::vector<Cut>();
      std::sort(c.begin(), c.end(), [](Cut a, Cut b) { return a.s0 < b.s0; });
      float at = cut0[i], end = s.L - cut1[i], yaw = yawTo(s.d);
      auto Q = [&](float d, float inn) { return s.a + s.d * d - s.n * inn; };
      auto level = [&](float a, float b) {
        if (b - a < .02f) return;
        m.st = kerb;
        m.quad(P(Q(a, 0), 0), P(Q(b, 0), 0), P(Q(b, 0), CURB), P(Q(a, 0), CURB));
        m.quad(P(Q(a, 0), CURB), P(Q(b, 0), CURB), P(Q(b, ks), CURB), P(Q(a, ks), CURB));
        m.st = top;
        m.quad(P(Q(a, ks), CURB), P(Q(b, ks), CURB), P(Q(b, rim), CURB), P(Q(a, rim), CURB));
        if (solidToo) {
          vec2 k = Q((a + b) * .5f, rim * .5f);
          solid(SOL_BOX, {k.x, 0, k.y}, {(b - a) * .5f, 0, rim * .5f + .01f}, yaw, 0, CURB, CURB, SF_CONCRETE, true);
        }
      };
      for (auto &q : c) {
        float a = std::max(q.s0, at), b = std::min(q.s1, end);
        if (b - a < .5f) continue;
        level(at, a);
        const float lo = .015f, fl = .28f;
        m.st = S(0xa49c90, M_SIDEWALK, .9f);
        m.quad(P(Q(a + fl, 0), lo), P(Q(b - fl, 0), lo), P(Q(b, rim), CURB), P(Q(a, rim), CURB));
        m.st = top;
        for (int k = 0; k < 2; k++) {
          vec2 e = Q(k ? b : a, 0), f = Q(k ? b - fl : a + fl, 0), g = Q(k ? b : a, rim);
          uint32_t w = m.vert(P(e, CURB), {0, 1, 0}, e);
          m.vert(P(f, lo), {0, 1, 0}, f);
          m.vert(P(g, CURB), {0, 1, 0}, g);
          m.tri(w, w + 1, w + 2);
          m.st = kerb;
          w = m.vert(P(e, 0), P(s.n, 0), {0, 0});
          m.vert(P(f, lo), P(s.n, 0), {.3f, 0});
          m.vert(P(e, CURB), P(s.n, 0), {0, .14f});
          m.tri(w, w + 1, w + 2);
          m.st = top;
        }
        if (solidToo) {
          vec2 k = Q((a + b) * .5f, rim * .5f);
          solid(SOL_WEDGE, {k.x, 0, k.y}, {rim * .5f + .01f, 0, (b - a) * .5f}, yawTo(s.n * -1.f), 0, lo, CURB, SF_CONCRETE, true);
        }
        at = b;
      }
      level(at, end);
    }
  }
  void walks(const Block &b, bool solidToo) {
    Street st;
    if (!farView) st = furnish(b, {});
    size_t k = 0;
    for (auto &p : b.pad) {
      pavement(p, st.cut, k, solidToo);
      k += sides(p).size();
    }
  }

  // ---- the roadway: asphalt and everything painted on it ----
  void roads(float x0, float x1, float z0, float z1) {
    MB m = mb();
    m.st = S(0x3a3a3c, M_ASPHALT, .9f);
    m.quad({x0, 0, z1}, {x1, 0, z1}, {x1, 0, z0}, {x0, 0, z0});
    const float y = farView ? .045f : .012f;
    Finish white = S(0xd8d6cc, M_PAINT, .7f), yellow = S(0xd8a828, M_PAINT, .7f);
    auto mine = [&](vec3 p) { return p.x >= x0 && p.x < x1 && p.z >= z0 && p.z < z1; };
    m.st = white;
    auto bar = [&](vec3 c, vec3 d, float hl, float hw) {
      if (!mine(c)) return;
      vec3 n{-d.z * hw, 0, d.x * hw}, e = d * hl;
      c.y = y;
      m.quad(c - e + n, c + e + n, c + e - n, c - e - n);
    };  // a painted rectangle along d
    auto stencil = [&](vec3 c, vec3 d, float w, float h, vec4 uv, bool half) {
      if (!mine(c) || farView) return;
      vec3 r{-d.z, 0, d.x};
      c.y = y + .002f;
      m.st = S(half ? vec3{.75f, .75f, .72f} : vec3{.85f, .85f, .82f}, M_SIGN, .8f);
      m.quadUV(c - r * (w * .5f) - d * (h * .5f), c + r * (w * .5f) - d * (h * .5f), c + r * (w * .5f) + d * (h * .5f), c - r * (w * .5f) + d * (h * .5f), uv);
      m.st = white;
    };
    for (size_t id = 0; id < gMap.road.size(); id++) {
      const Road &q = gMap.road[id];
      if (q.kind == RK_BRIDGE || q.kind == RK_JERSEY) continue;
      vec3 a = q.p[0], b = q.p.back();
      if (std::max(a.x, b.x) < x0 - 20 || std::min(a.x, b.x) > x1 + 20 || std::max(a.z, b.z) < z0 - 20 || std::min(a.z, b.z) > z1 + 20) continue;
      vec3 d = b - a;
      float L = len(d);
      d = d / L;
      vec3 r{-d.z, 0, d.x};
      bool two = !q.back.empty(), ave = q.kind == RK_AVENUE;
      int av = ave ? (int)roundf((a.x - AV_X0) / AV_P) : -1;
      Rng rg((int)id * 31 + 7);
      auto edge = [&](int nd) {
        const Junction &j = gMap.node[nd];
        return std::min(fabsf(d.x) > .05f ? j.rx / fabsf(d.x) : 1e9f, fabsf(d.z) > .05f ? j.rz / fabsf(d.z) : 1e9f);
      };
      float e0 = edge(q.n0), e1 = L - edge(q.n1);
      bool sg0 = gMap.node[q.n0].signal, sg1 = gMap.node[q.n1].signal;
      float s0 = e0 + (sg0 ? 5 : 1), s1 = e1 - (sg1 ? 5 : 1);
      if (s1 - s0 < 6) continue;
      auto at = [&](float s, float o) { return a + d * s + r * o; };
      // crossings and stop lines
      for (int e = 0; e < 2; e++) {
        if (!(e ? sg1 : sg0)) continue;
        bool shared = false;  // where Broadway leaves by the mouth of an avenue, the avenue's crossing does for both
        if (q.kind == RK_BROADWAY)
          for (auto &o : gMap.road)
            if (o.kind == RK_AVENUE)
              for (int z = 0; z < 2; z++)
                shared |= (z ? o.n1 : o.n0) == (e ? q.n1 : q.n0) && dot(norm(o.p.back() - o.p[0]), d) * (z == e ? 1.f : -1.f) > .9f &&
                          fabsf(at(e ? e1 - 2.4f : e0 + 2.4f, 0).x - o.p[0].x) < q.hw + o.hw;
        if (shared) continue;
        float c = e ? e1 - 2.4f : e0 + 2.4f;
        int n = (int)(q.hw * 2 / (farView ? 2.3f : 1.15f));
        for (int i = 0; i < n; i++) bar(at(c, lerp(-q.hw + .5f, q.hw - .5f, (i + .5f) / n)), d, 1.4f, farView ? .55f : .28f);
        bool arrives = e ? true : two;
        if (arrives) {
          float w0 = two ? (e ? .25f : -q.hw + .4f) : -q.hw + .4f, w1 = two ? (e ? q.hw - .4f : -.25f) : q.hw - .4f;
          bar(at(e ? e1 - 4.5f : e0 + 4.5f, (w0 + w1) * .5f), r, (w1 - w0) * .5f, .22f);
        }
      }
      // lanes
      const float gap = 9, dash = 1.5f;
      std::vector<float> dv;
      for (size_t i = 0; i + 1 < q.fwd.size(); i++) dv.push_back((q.fwd[i] + q.fwd[i + 1]) * .5f);
      for (size_t i = 0; i + 1 < q.back.size(); i++) dv.push_back(-(q.back[i] + q.back[i + 1]) * .5f);
      int lane0 = ave && (av == AMAD || av == ALEX || av == A3 || av == A5) ? 1 : 0;  // these avenues keep the right lane for buses
      for (size_t i = 0; i < dv.size(); i++) {
        bool bus = lane0 && !two && i + 1 == dv.size();
        float g = bus ? 7.5f : gap, h = bus ? 3.4f : dash;
        for (float s = s0 + h; s < s1 - h; s += g) bar(at(s, dv[i]), d, h, bus ? .10f : farView ? .11f : .07f);
      }
      if (two && av != APARK && av != A12) {
        m.st = yellow;
        for (float o : {-.14f, .14f})
          for (float s = s0 + 5; s < s1; s += 10) {
            float h = std::min(5.f, s1 - s);
            bar(at(s, o), d, h, farView ? .09f : .055f);
            if (farView) break;
          }
        if (farView)
          for (float s = s0 + 15; s < s1; s += 20) bar(at(s, 0), d, 9.9f, .12f);
        m.st = white;
      }
      if (av == A12) {
        m.st = yellow;
        for (float o : {-1.6f, 1.6f})
          for (float s = s0 + 9; s < s1 - 5; s += 10) bar(at(s, o), d, std::min(5.f, (s1 - 4 - s) * .5f + 2), farView ? .09f : .055f);
        m.st = white;
      }  // along the granite trough
      if (ave && lane0)
        for (float s = s0 + 16; s < s1 - 14; s += 30) stencil(at(s, 3.5f), d, 2.4f, 3.6f, tBusLane, false);
      if (!two && q.kind != RK_BROADWAY && sg1) {
        float s = s1 - 6;
        bool rt = false, lt = false;
        for (int l : gMap.node[q.n1].out) {
          vec3 e;
          gMap.at(l, 0, &e);
          float t = d.x * e.z - d.z * e.x;
          if (t > .8f) rt = true;
          if (t < -.8f) lt = true;
        }
        for (size_t i = 0; i < q.fwd.size(); i++) {
          int k = i == 0 && lt ? 1 : i + 1 == q.fwd.size() && rt ? 2 : 0;
          if (lane0 && i + 1 == q.fwd.size()) continue;
          stencil(at(s, q.fwd[i]), d, k ? 1.35f : .75f, 3.4f, tArrow[k], false);
        }
        if (!ave) stencil(at(s0 + 12, 0), d, .75f, 3.2f, tArrow[0], true);
      }
      // the planted median on Park Avenue, short of the crossings so that turning cars clear it (Twelfth has the shore's granite trough)
      if (av == APARK) {
        vec3 c = at((s0 + s1) * .5f, 0);
        if (mine(c)) median(c, (s1 - s0) * .5f - 6.5f, 1.7f);
      }
      if (farView) continue;  // wear and tear
      for (int i = 0; i < 4; i++) {
        float s = rg.r(s0, s1), o = rg.r(-q.hw + 1.6f, q.hw - 1.6f);
        vec3 c = at(s, o);
        if (!mine(c)) continue;
        if (i < 2) {
          manhole(c.x, c.z, i == 0 && rg.chance(.14f));
          continue;
        }
        float hl = rg.r(.8f, 4), hw = rg.r(.5f, 1.1f);
        m.st = S(rgb(0x3a3a3c) * rg.r(.55f, 1.3f), M_ASPHALT, .95f);
        vec3 e = d * hl, n = r * hw;
        c.y = .004f;
        m.quad(c - e + n, c + e + n, c + e - n, c - e - n);
        m.st = white;
      }
      {
        float s = lerp(s0, s1, .5f), o = q.hw - .5f;
        for (float k : {-1.f, 1.f}) {
          vec3 c = at(s + k * 20, k * o);
          if (!mine(c)) continue;
          m.st = S(0x1c1d1e, M_METAL, .7f);
          m.bbox({c.x - .45f, .001f, c.z - .45f}, {c.x + .45f, .008f, c.z + .45f}, 4);
          m.st = S(0x3e4042, M_METAL, .6f, 0, .4f);
          for (int j = 0; j < 6; j++) m.bbox({c.x - .4f, .008f, c.z - .38f + j * .14f}, {c.x + .4f, .014f, c.z - .32f + j * .14f}, 4);
          m.st = white;
        }
      }
    }
  }
  void median(vec3 c, float hl, float w) {  // Park Avenue's planted strip
    vec3 lo{c.x - w, 0, c.z - hl}, hi{c.x + w, .42f, c.z + hl};
    if (farView) {
      MB m = mb();
      m.st = S(0x9a948a, M_STONE, .8f, 0, 1);
      m.bbox(lo, hi, 4 | 8);
      m.st = S(0x4c5e2c, M_GRASS, .95f);
      m.quad({lo.x, hi.y, hi.z}, {hi.x, hi.y, hi.z}, {hi.x, hi.y, lo.z}, {lo.x, hi.y, lo.z});
      return;
    }
    ledge(lo, hi, S(0x9a948a, M_STONE, .8f, 0, 1), SF_CONCRETE, "Park Avenue Median", S(0xaaa49a, M_STONE, .7f, 0, 1), false);
    MB m = mb();
    m.st = S(0x55682e, M_GRASS, .95f);
    m.quad({lo.x + .25f, hi.y + .01f, hi.z - .25f}, {hi.x - .25f, hi.y + .01f, hi.z - .25f}, {hi.x - .25f, hi.y + .01f, lo.z + .25f},
           {lo.x + .25f, hi.y + .01f, lo.z + .25f});
    Rng r((int)(c.x + c.z * 3));
    for (float z = lo.z + 4; z < hi.z - 3; z += 8.5f) {
      prop(PR_TREE_A + r.i(3), {c.x, hi.y, z}, r.r(0, 6));
      m.st = S(0x3f5a26, M_LEAF, .8f);
      foliage(m, {c.x, hi.y + .22f, z + 4.2f}, {.75f, .22f, 2.0f}, 230, r, .075f, .08f);
      for (int i = 0; i < 130; i++) {
        vec3 p{c.x + r.r(-1.35f, 1.35f), hi.y + r.r(.10f, .30f), z + 4.2f + r.r(-2.1f, 2.1f)}, n = norm(r.dir() + vec3{0, .9f, 0}), u = norm(cross(n, r.dir())),
                                                                                               v = cross(n, u);
        float s = r.r(.050f, .085f);
        static const unsigned fc[] = {0xe0b020, 0xc84a2a, 0xd8d0c0, 0x55702c};
        m.st = S(fc[r.i(4)], M_LEAF);
        m.quadUV(p - u * s - v * s, p + u * s - v * s, p + u * s + v * s, p - u * s + v * s, {0, 0, 1, 1});
      }
    }
  }
  // ---- the block party's own block: what surrounds the old street, and how it looks from far away ----
  // Buildings of 33_block as lots, so that the far version has the same outlines and colours.
  static std::vector<Lot> skateOld(int n) {
    std::vector<Lot> o;
    int k = 0;
    auto add = [&](float x0, float x1, float z0, float z1, unsigned wall, unsigned trim, int floors, int style, bool north) {
      if (north != (n == 47)) return;
      Lot l;
      l.p = {{x0, z1}, {x1, z1}, {x1, z0}, {x0, z0}};
      l.face = {(uint8_t)(z1 < 60 && z1 > 50  ? FC_REAR
                          : z0 > 0 && z1 < 46 ? FC_PARTY
                                              : FC_STREET),
                FC_PARTY, (uint8_t)(z0 > 0 ? FC_STREET : FC_REAR), FC_PARTY};
      l.use = US_RETAIL;
      l.floors = floors;
      l.seed = 7 + k++;
      l.style = style;
      l.G = 4.3f;
      l.F = 3.3f;
      l.H = 4.3f + floors * 3.3f;
      l.wall = wall;
      l.trim = trim;
      l.mat = M_FACADE;
      l.corner = false;
      l.main = false;
      Tier t;
      t.p = l.p;
      t.face = l.face;
      t.y0 = 0;
      t.y1 = l.H;
      l.tier.push_back(t);
      o.push_back(l);
    };
    struct R {
      float w;
      unsigned c, t;
      int f, s;
    };
    float x = -75;
    for (R r : {R{14, 0x8a4632, 0xb8a88c, 4, 0}, R{12, 0x5a3a30, 0xc8bca4, 5, 0}, R{16, 0xb9ae98, 0xd4cab4, 5, 1}, R{15, 0x3f5a58, 0x7a9a94, 4, 6},
                R{13, 0x9c5238, 0xcabfa4, 5, 0}, R{14, 0xc7a27a, 0xe0d2b4, 4, 0}, R{14, 0x74382c, 0xb0a08a, 6, 0}, R{13, 0xcfc8b8, 0xe8e2d2, 4, 6},
                R{14, 0x6a4438, 0x8c7c6a, 4, 6}, R{13, 0x935040, 0xc4b69c, 5, 0}, R{12, 0xa89a84, 0xcabea6, 6, 1}}) {
      add(x, x + r.w, -27.5f, -11.5f, r.c, r.t, r.f, r.s, true);
      x += r.w;
    }
    x = 44;
    for (R r : {R{15, 0x7c4030, 0xb0a08a, 2, 0}, R{14, 0xb09a7c, 0xd0c4a8, 3, 0}, R{15, 0x5c3830, 0x9a8a76, 2, 6}, R{14, 0x94543c, 0xc4b69c, 3, 0},
                R{16, 0x8a8276, 0xb4ac9c, 2, 1}, R{14, 0x6e3a2e, 0xb0a08a, 3, 0}}) {
      add(x - r.w, x, 45, 59, r.c, r.t, r.f, r.s, false);
      x -= r.w;
    }
    add(-60, -44, 11, 45, 0x8a4a36, 0xc4b69c, 3, 0, false);
    add(-75, -60, 11, 45, 0xb4a68c, 0xd8ccb0, 4, 1, false);
    add(60, 75, 11, 45, 0x6a3c30, 0xb8a88c, 3, 0, false);
    add(44, 60, 11, 45, 0x9c8a70, 0xc8bca4, 3, 0, false);
    return o;
  }
  // The rest of the two blocks: a row on 48th Street, thin fronts on 46th against the backs of the plaza's buildings, and the avenue corners.
  static std::vector<Lot> skateLots(int n) {
    std::vector<Lot> o;
    Rng r(n * 11 + 3);
    Poly all = {{-75, n == 47 ? -64.5f : 11.f}, {75, n == 47 ? -64.5f : 11.f}, {75, n == 47 ? -11.5f : 64.5f}, {-75, n == 47 ? -11.5f : 64.5f}};
    std::vector<Side> yard;
    for (auto &s : sides(all))
      if (!(s.st >= 0 && s.st == 47) && !(n == 47 && s.n.y > .9f) && !(n == 46 && s.n.y < -.9f)) yard.push_back(s);
    auto put = [&](float x0, float x1, float z0, float z1, int use) { o.push_back(makeLot({{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}}, use, yard, r)); };
    auto row = [&](float x0, float x1, float z0, float z1, const char *mix) {
      float x = x0;
      while (x < x1 - .1f) {
        int u = useOf(mix[r.i((int)strlen(mix))]);
        float w = usual(u) * r.r(.9f, 1.15f), e = x + w;
        if (x1 - e < 6) e = x1;
        put(x, e, z0, z1, u);
        x = e;
      }
    };
    if (n == 47) {
      for (float s : {-1.f, 1.f}) {
        float a = s < 0 ? -75.f : 51.f;
        put(a, a + 24, -40.6f, -27.6f, US_TENEMENT);
        put(a, a + 24, -48.6f, -40.6f, US_TENEMENT);
        put(a, a + 24, -64.5f, -48.6f, s < 0 ? US_LOFT : US_TENEMENT);
      }
      row(-51, 51, -64.5f, -47.5f, "TTTTWTL");
    } else {
      row(-44, 44, 59.1f, 64.5f, "T");
      for (float s : {-1.f, 1.f}) {
        float a = s < 0 ? -75.f : 44.f;
        put(a, a + 31, 45.1f, 54, US_TENEMENT);
        put(a, a + 31, 54, 64.5f, US_TENEMENT);
      }
    }
    expose(o);
    return o;
  }
  static std::vector<Spot> skateCars() {
    std::vector<Spot> o;
    for (float x : {-60.f, -50.f, -39.f, -32.5f, 27.f, 35.f, 56.f}) o.push_back({{x, 0, -4.85f}, PI, x == -50 || x == 35 ? 2 : 0});
    for (float x : {-64.f, -54.f, 49.f, 57.f, 64.f}) o.push_back({{x, 0, 4.85f}, 0, x == -64 ? 2 : 0});
    return o;
  }  // both kerbs of the closed street
  // Shops and windows for the walls of the old corner buildings that now stand on an avenue.
  void dress(vec3 o, vec3 r, float w, float H, unsigned wall, unsigned trim, int style, int seed) {
    Lot l;
    l.wall = wall;
    l.trim = trim;
    l.style = style;
    l.mat = M_FACADE;
    l.G = 4.3f;
    l.F = 3.3f;
    l.H = H;
    l.seed = seed;
    l.floors = (int)((H - 4.3f) / 3.3f);
    l.use = US_TENEMENT;
    l.corner = false;
    l.main = true;
    vec3 n = cross(r, vec3{0, 1, 0});
    vec3 a = o + n * .04f, b = a + r * w;
    l.p = {{a.x, a.z}, {b.x, b.z}, {b.x - n.x * 4, b.z - n.z * 4}, {a.x - n.x * 4, a.z - n.z * 4}};
    l.face = {FC_AVENUE, FC_PARTY, FC_PARTY, FC_PARTY};
    MB m = facade(a, r, n);
    if (farView) {
      m.st = wallOf(l);
      flatWall(m, 0, w, 0, l.G);
    }
    auto mods = modules(l, 0, seed);
    for (size_t k = 0; k < mods.size(); k++) module(m, l, mods[k], seed * 31 + (int)k, WALK_AV);
    windows(m, l, w * 1.5f, 0, w, l.G, H);
    if (farView) return;
    m.st = S(trim, M_STONE, .7f, 0, 1);
    m.bbox({0, l.G - .08f, 0}, {w, l.G + .16f, .2f}, 16);
    if (w > 12) escapeLite(m, w * .5f - 2, 4, l.G, l.floors, l.F, seed);
  }
  void skateEdges(int n) {
    const vec3 W_{0, 0, 1}, E_{0, 0, -1};
    if (n == 47) {
      dress({-75, CURB, -27.5f}, W_, 16, 17.5f, 0x8a4632, 0xb8a88c, 0, 3);
      dress({75, CURB, -11.5f}, E_, 16, 24.1f, 0xa89a84, 0xcabea6, 1, 5);
    } else {
      dress({-75, CURB, 11}, W_, 34, 17.5f, 0xb4a68c, 0xd8ccb0, 1, 8);
      dress({75, CURB, 45}, E_, 34, 14.2f, 0x6a3c30, 0xb8a88c, 0, 12);
    }
    MB m = mb();
    m.st = S(0xd8d6cc, M_PAINT, .7f);
    if (n == 46)
      for (float s : {-1.f, 1.f})
        for (int i = 0; i < 10; i++) {
          float z = lerp(-5.4f, 5.4f, (i + .5f) / 10), y = farView ? .045f : .012f;
          m.quad({s * 77.6f - 1.4f, y, z + .28f}, {s * 77.6f + 1.4f, y, z + .28f}, {s * 77.6f + 1.4f, y, z - .28f}, {s * 77.6f - 1.4f, y, z - .28f});
        }
  }
  // Keeps the part of everything built so far that lies on this tile's side of 47th Street, without the old blind walls on the avenues.
  void keepHalf(bool north) {
    for (Mesh *q : {&mesh, &glass}) {
      std::vector<uint32_t> idx, map(q->v.size(), ~0u);
      std::vector<Vtx> v;
      for (size_t i = 0; i + 2 < q->i.size(); i += 3) {
        float z = (q->v[q->i[i]].p.z + q->v[q->i[i + 1]].p.z + q->v[q->i[i + 2]].p.z) / 3;
        if ((z < 0) != north || (fabsf(q->v[q->i[i]].p.x) > 74.7f && fabsf(q->v[q->i[i]].p.x) < 75.35f &&
                                 fabsf(q->v[q->i[i]].p.x - q->v[q->i[i + 1]].p.x) + fabsf(q->v[q->i[i]].p.x - q->v[q->i[i + 2]].p.x) < .01f &&
                                 q->v[q->i[i]].p.y > .1f && fabsf(z) > 9))
          continue;
        for (int k = 0; k < 3; k++) {
          uint32_t a = q->i[i + k];
          if (map[a] == ~0u) {
            map[a] = (uint32_t)v.size();
            v.push_back(q->v[a]);
          }
          idx.push_back(map[a]);
        }
      }
      q->v = std::move(v);
      q->i = std::move(idx);
    }
    auto drop = [&](auto &v, auto z) { v.erase(std::remove_if(v.begin(), v.end(), [&](const auto &e) { return (z(e) < 0) != north; }), v.end()); };
    drop(sol, [](const Solid &s) { return s.cz; });
    drop(rails, [](const Rail &r) { return (r.p[0].z + r.p.back().z) * .5f; });
    drop(emit, [](const Emitter &e) { return e.p.z; });
    drop(props, [](const Prop &p) { return p.p.z; });
  }
  void skateNear(const Block &b) {
    ground_();
    plaza();
    park();
    street();
    city();
    keepHalf(b.n == 47);
    roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
    skateEdges(b.n);
    for (auto &l : skateLots(b.n)) raise(l, b.id);
    sidewalkLife(b, skateLots(b.n));
  }
  void skateFar(const Block &b) {
    roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
    for (auto &p : b.pad) pavement(p, {}, 0, false);
    skateEdges(b.n);
    for (auto &l : skateLots(b.n)) raise(l, b.id);
    for (auto &l : skateOld(b.n)) {
      raise(l, b.id);
    }
    if (b.n == 47) return;
    MB m = mb();
    const float y = CURB + .03f;
    m.st = S(0x8a8078, M_PAVER, .85f);
    m.quad({-44, y, 45}, {0, y, 45}, {0, y, 11}, {-44, y, 11});
    m.st = S(0x3a3a3c, M_ASPHALT);
    m.quad({0, y, 45}, {44, y, 45}, {44, y, 11}, {0, y, 11});
    m.st = S(0x7d7a74, M_PAVER, .85f);
    m.bbox({-44, CURB, 31}, {-6, 1.4f, 45}, 4);
    m.st = S(0x8a3f2c, M_BRICK, .9f);
    m.quad({-27, CURB, 27.4f}, {-10, CURB, 27.4f}, {-10, 1.42f, 31}, {-27, 1.42f, 31});
    m.st = S(0xb08a5a, M_PLY, .5f);
    m.bbox({15.4f, CURB, 22.4f}, {28.4f, 1, 27.6f}, 4);
    m.st = S(0x9d978e, M_STONE, .8f, 0, .6f);
    m.cyl({fountain.x, CURB, fountain.z}, {fountain.x, CURB + .46f, fountain.z}, fountainR, fountainR, 14);
    m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
    m.cyl({fountain.x, CURB + .46f, fountain.z}, {fountain.x, CURB + .47f, fountain.z}, fountainR - .4f, fountainR - .4f, 14);
    static const unsigned lf[] = {0xd99a1e, 0xc8761c, 0xb7a52a, 0xa8451c};
    int k = 0;
    for (vec2 t : {vec2{-41.6f, 12.8f}, vec2{-38, 12.8f}, vec2{-7.8f, 12.8f}, vec2{-4.4f, 12.8f}, vec2{-42, 42.8f}, vec2{-33, 43}, vec2{-24, 42.8f},
                   vec2{-16, 43}, vec2{-9, 42.6f}, vec2{12, 41.5f}, vec2{18, 41.8f}, vec2{37, 41.8f}})
      farTree({t.x, t.y > 40 && t.x < 0 ? 1.4f : CURB, t.y}, lf[k++ % 4]);
  }
  void protoProp(int k) {  // prototypes stand on y = 0 and face +x
    const float y0 = CURB;
    bool shift = true;
    switch (k) {  // the old block's fixtures were drawn standing on its sidewalk
      case PR_LAMP:
        lamp(0, 0, 0);
        break;
      case PR_HYDRANT:
        hydrant(0, 0, 0);
        break;
      case PR_MAILBOX:
        mailbox(0, 0, 0);
        break;
      case PR_NEWSBOX:
        newsbox(0, 0, 0, 1);
        break;
      case PR_NEWS2:
      case PR_NEWS3:
      case PR_NEWS4:
        newsbox(0, 0, 0, k == PR_NEWS2 ? 0 : k - PR_NEWS2 + 1);
        break;
      case PR_TRASH:
        trash(0, 0);
        break;
      case PR_PHONE:
        payphone(0, 0, 0);
        break;
      case PR_METER:
        meter(0, 0, 0);
        break;
      case PR_SHELTER:
        busShelter(0, 0, 0);
        break;
      case PR_BIKERACK:
        bikeRack(0, 0, 0, 2);
        break;
      case PR_HOTDOG:
        hotdog(0, 0, 0);
        break;
      case PR_AFRAME:
        aFrame(0, 0, 0, tPosters[5]);
        break;
      case PR_CDTABLE:
        sidewalkSale(0, 0, 0);
        break;
      case PR_FRUITSTAND:
        fruitStand(0, 0, 2.6f);
        break;
      case PR_GUMBALL:
        gumball(0, 0, 0xd8301f);
        break;
      default:
        shift = false;
        break;
    }
    if (shift) {
      for (auto &v : mesh.v) v.p.y -= y0;
      for (auto &v : glass.v) v.p.y -= y0;
      for (auto &s : sol) {
        s.y0 -= y0;
        s.ya -= y0;
        s.yb -= y0;
      }
      for (auto &r : rails)
        for (auto &p : r.p) p.y -= y0;
      for (auto &e : emit) e.p.y -= y0;
      return;
    }
    switch (k) {
      case PR_SIGNAL:
        mastArm(false);
        break;
      case PR_SIGNAL_B:
        mastArm(true);
        break;
      case PR_SIGPOLE:
        shortSignal();
        break;
      case PR_CONE:
        cone(0, 0);
        solid(SOL_CYL, {0, 0, 0}, {.13f, 0, .13f}, 0, 0, .62f, .62f, SF_WOOD, true);
        break;
      case PR_SAWHORSE:
        sawhorse(0, 0, 0);
        break;
      case PR_BENCH:
        bench(0, 0, 0);
        break;
      case PR_TREE_A:
        tree(0, 0, 7.5f, 0xb7a52a, 31, true, 430);
        break;
      case PR_TREE_B:
        tree(0, 0, 7, 0xd99a1e, 32, true, 430);
        break;
      case PR_TREE_C:
        tree(0, 0, 8.2f, 0xc8761c, 33, true, 430);
        break;
      case PR_DUMPSTER:
        dumpster(0, 0, 0, 0x24553a, 1);
        break;
      case PR_JERSEY:
        jersey(0, 0, 0, 4, 0xb8b2a6, 0);
        break;
      case PR_GARBAGE:
        garbage(0, 0, 8, 4);
        break;
      case PR_SIGNPOST:
        signPost();
        break;
      case PR_SHED:
        shedBay();
        break;
      case PR_NEWSSTAND:
        newsstand();
        break;
      case PR_CART:
        foodCart();
        break;
      case PR_PLANTER:
        roundPlanter();
        break;
      case PR_TOLLARM:
        tollArm();
        break;
      case PR_FENCE_LO:
        fenceBay(3.0f, 1.25f, true);
        break;
      case PR_FENCE_MD:
        fenceBay(3.0f, 2.2f, false);
        break;
      case PR_FENCE_HI:
        fenceBay(3.0f, 3.1f, false);
        break;
      case PR_BACKSTOP:
        fenceBay(3.0f, 4.6f, false);
        break;
      case PR_PICKET:
        picketBay();
        break;
      case PR_WOOD_FENCE:
        woodFenceBay();
        break;
      case PR_HOARDING:
        hoardingBay();
        break;
      case PR_IRON_FENCE:
        ironFenceBay(1.25f);
        break;
      case PR_IRON_FENCE_HI:
        ironFenceBay(2.2f);
        break;
      case PR_STOOP_RAIL:
        stoopRailProp();
        break;
      case PR_RIVER_RAIL:
        riverRailBay();
        break;
      case PR_CLIFF_RAIL:
        cliffRailBay();
        break;
      case PR_TIMBER_RAIL:
        timberRailBay();
        break;
      case PR_ORANGE_BARRIER:
        jersey(0, 0, 0, 3, 0xf07818, -1);
        break;
      case PR_BOLLARD:
        bollardProp(.1f, 1.05f, 0xe0b020);
        break;
      case PR_TOLL_BOLLARD:
        bollardProp(.3f, 1.0f, 0xf2b01a);
        break;
      case PR_LANTERN:
        lanternProp();
        break;
      case PR_ROOF_POLE:
        roofPoleProp();
        break;
      case PR_FLOOD_POLE:
        floodPoleProp();
        break;
      case PR_PRECINCT_LAMP:
        precinctLampProp();
        break;
      case PR_STOPSIGN:
        stopSignProp();
        break;
      case PR_ROADSIGN:
        roadSign(0, 0, 0);
        break;
      case PR_CLOSEDSIGN:
        closedSignProp();
        break;
      case PR_STEAMSTACK:
        steamStack(0, 0);
        break;
      case PR_BOX_PLANTER:
        boxPlanterProp();
        break;
      case PR_PARKSIGN:
        parkSignProp();
        break;
      case PR_PARKBOOTH:
        parkBoothProp();
        break;
      case PR_PICNIC:
        picnic(0, 0, 0);
        break;
      case PR_CAFE_TABLE:
        cafeTableProp(false);
        break;
      case PR_CAFE_UMBRELLA:
        cafeTableProp(true);
        break;
      case PR_CHAIR:
        chairProp();
        break;
      case PR_COUCH:
        couch(0, 0, 0);
        break;
      case PR_CRATES:
        cratesProp();
        break;
      case PR_HOOP:
        hoopProp();
        break;
      case PR_MAPBOARD:
        mapBoardProp();
        break;
      case PR_BLEACHER:
        bleacherProp();
        break;
      case PR_BINOCULARS:
        binocularsProp();
        break;
      case PR_CRASHBARREL:
        crashBarrelProp();
        break;
      case PR_TIREWALL:
        tireWallProp();
        break;
      case PR_GASPUMP:
        gasPumpProp();
        break;
      case PR_WATER_TOWER:
        waterTower({0, 0, 0}, 1.0f);
        solid(SOL_CYL, {0, 0, 0}, {1.65f, 0, 1.65f}, 0, 0, 7.9f, 7.9f, SF_WOOD, false);
        break;
      case PR_ROOF_BOARD_0:
      case PR_ROOF_BOARD_1:
      case PR_ROOF_BOARD_2:
      case PR_ROOF_BOARD_3:
      case PR_ROOF_BOARD_4:
      case PR_ROOF_BOARD_5:
        hoardingProp(k - PR_ROOF_BOARD_0);
        break;
      case PR_ROOF_HVAC:
        roofHvacProp();
        break;
      default:
        break;
    }
  }
  void farTree(vec3 p, unsigned leaf) {
    MB m = mb();
    m.st = S(0x4a3a2c, M_WOOD, .9f, 0, 1);
    m.cyl(p, p + vec3{0, 4.6f, 0}, .13f, .08f, 3, false);
    m.crown(p + vec3{0, 5.4f, 0}, {1.75f, 2.0f, 1.75f}, rgb(leaf), p.x + p.z);
  }
  // Posts, props and people magnets along the kerbs of a block; from afar only the trees.
  void sidewalkLife(const Block &b, const std::vector<Lot> &lots) {
    Street st = furnish(b, lots);
    static const unsigned lf[] = {0xb7a52a, 0xd99a1e, 0xc8761c};
    if (farView) {
      for (auto &i : st.item)
        if (i.kind >= PR_TREE_A && i.kind <= PR_TREE_C) farTree(i.p, lf[i.kind - PR_TREE_A]);
      return;
    }
    if (b.special == BK_CITY) {
      size_t k = 0;
      for (auto &p : b.pad) {
        pavement(p, st.cut, k, true);
        k += sides(p).size();
      }
    }
    for (auto &i : st.item) {
      if (i.kind < PR_COUNT)
        prop(i.kind, i.p, i.yaw);
      else if (i.kind == IT_SUBWAY)
        station(i.p, i.yaw);
      else if (i.kind == IT_VENT)
        vent(i.p, i.yaw);
      else if (i.kind == IT_STEAM)
        prop(PR_STEAMSTACK, {i.p.x, 0, i.p.z}, i.yaw);
    }
    posts(b);
  }
  void posts(const Block &b) {
    for (auto &c : corners(b)) {
      if (b.special == BK_BRYANT && (c.p.z < stZ(b.n + 1) || c.p.z > stZ(b.n))) continue; /* its other half does that corner */
      if (c.kind >= 1 && c.kind <= 3)
        prop(c.kind == 1 ? PR_SIGNAL : c.kind == 2 ? PR_SIGNAL_B : PR_SIGPOLE, c.p, c.yaw);
      else if (c.kind == 4)
        cornerLamp(c);
    }
  }
  void openGround(const Lot &l, int salt) {
    if (l.use == US_PARKING)
      parkingLot(l, salt);
    else if (l.use == US_POCKET)
      pocket(l);
    else if (l.use == US_SITE)
      site(l);
  }
  void cityBlock(const Block &b, const LotCollapseMask *mask = nullptr) {
    roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
    auto lots = plan(b);
    if (farView)
      for (auto &p : b.pad) pavement(p, {}, 0, false);
    sidewalkLife(b, lots);
    const bool collapsible = (b.special == BK_CITY);
    const uint32_t colBits = (mask && mask->blockId == b.id) ? mask->collapsedBits : 0u;
    const uint32_t topBits = (mask && mask->blockId == b.id) ? mask->topBrokenBits : 0u;
    for (size_t li = 0; li < lots.size(); li++) {
      const Lot &l = lots[li];
      if (l.tier.empty())
        openGround(l, b.id);
      else if (li < 32 && ((colBits >> li) & 1u))
        buildRuinedStump(l, b.id);
      else if (li < 32 && ((topBits >> li) & 1u) && l.tier.size() > 1)
        raise(l, b.id, collapsible ? b.id : -1, (int)li, 1);
      else
        raise(l, b.id, collapsible ? b.id : -1, (int)li, -1);
    }
    if (!farView) yards(b, lots);
    extVignettesIn(VZ_BLOCK, avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n), !farView);
  }
  // Courtyards between the rows: board fences, a tree, laundry lines.
  void yards(const Block &b, const std::vector<Lot> &lots) {
    Rng r(b.id + 7);
    for (auto &p : b.pad) {
      Poly in = insetPoly(p, [](vec2 n) { return walkDepth(n) + .5f; });
      if (in.size() >= 3) padPoly(in, CURB + .006f, S(0x7c766c, M_STONE, .95f, 0, .5f), Finish(), 0);
    }
    int hung = 0;
    for (auto &l : lots)
      for (size_t i = 0; i < l.p.size(); i++)
        if (l.face[i] == FC_REAR && (l.use == US_TENEMENT || l.use == US_BROWNSTONE) && r.chance(.8f)) {
          vec2 a = l.p[i], e = l.p[(i + 1) % l.p.size()], d = norm(e - a), n{-d.y, d.x};
          vec2 q = a + n * 6.f;
          bool hit = false;
          for (auto &o : lots)
            if (inside(o.p, q) || inside(o.p, a + n * 3.f)) hit = true;
          if (hit || fabsf(d.x) < .9f) continue;
          vec3 A{a.x, CURB, a.y}, B{q.x, CURB, q.y};
          tileRun(PR_WOOD_FENCE, A, B, 3.0f);
          if (r.chance(.25f)) {
            vec2 t = (a + e) * .5f + n * 4.f;
            prop(PR_TREE_A + r.i(3), {t.x, CURB, t.y}, r.r(0, 6));
          }
          if (hung < 3 && len(e - a) > 6 && r.chance(.3f)) {
            hung++;
            vec2 f = e - d * .5f, g = f + n * 7.f;
            laundry({f.x, 9, f.y}, {g.x, 9.2f, g.y}, r.i(99));
          }
        }
  }
  void blockNear(const Block &b, const LotCollapseMask *mask = nullptr) {
    if (b.special == BK_SKATE) {
      skateNear(b);
      return;
    }
    if (specialNear(b)) {
      posts(b);
      return;
    }
    cityBlock(b, mask);
  }
  void blockFar(const Block &b, const LotCollapseMask *mask = nullptr) {
    farView = true;
    if (b.special == BK_SKATE) {
      skateFar(b);
      return;
    }
    if (specialFar(b)) return;
    cityBlock(b, mask);
  }

  // ---- where the map ends: one more row of blocks beyond 33rd and 60th Street, then the skyline ----
  static Block beyond(bool north, int i) {
    Block b;
    b.id = 900 + (north ? 40 : 0) + i;
    b.i = i;
    b.n = north ? ST_HI : ST_LO - 1;
    b.special = BK_CITY;
    b.x0 = avX(i) + avHW(i);
    b.x1 = avX(i + 1) - avHW(i + 1);
    b.z0 = stZ(b.n + 1) + 6;
    b.z1 = stZ(b.n) - 6;
    b.pad = {{{b.x0, b.z0}, {b.x1, b.z0}, {b.x1, b.z1}, {b.x0, b.z1}}};
    return b;
  }
  // Between the last avenue and the water at both ends of the map: a strip of park with a path and a railing on the quay.
  void riverEnd(bool west, float x0, float x1, float z0, float z1) {
    const float a = west ? x0 : avX(A1) + 8, b = west ? avX(A12) - 13 : x1, q = west ? x0 : x1, s = west ? 1.f : -1.f;
    MB m = mb();
    Rng r((int)(x0 + z0));
    padPoly({{a, z0}, {b, z0}, {b, z1}, {a, z1}}, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
    if (!farView) solidBox({a, -.5f, z0}, {b, CURB, z1}, SF_CONCRETE);
    lawn(std::min(q + s * 5, west ? b - 3.4f : a + 3.4f), std::max(q + s * 5, west ? b - 3.4f : a + 3.4f), z0, z1, CURB + .02f);
    m.st = S(0x7c766a, M_STONE, .95f, 0, .6f);
    if (west)
      m.quad({q, RIVERBED, z0}, {q, RIVERBED, z1}, {q, CURB, z1}, {q, CURB, z0});
    else
      m.quad({q, RIVERBED, z1}, {q, RIVERBED, z0}, {q, CURB, z0}, {q, CURB, z1});
    for (float z = z0 + 6; z < z1 - 4; z += 9)
      grove(r.r(std::min(q + s * 8, west ? b - 6 : a + 6), std::max(q + s * 8, west ? b - 6 : a + 6)), CURB, z + r.r(-2, 2), r.r(7, 11), fall(r),
            (int)(z + x0) & 1023, !farView);
    const float x = q + s * .4f;
    if (farView) {
      m.st = S(0x3c4a4a, M_METAL, .5f, 0, .3f);
      for (float y : {.4f, .72f, 1.03f}) strut(m, {x, CURB + y, z0}, {x, CURB + y, z1}, .08f, .06f);
      return;
    }
    tileRun(PR_RIVER_RAIL, {x, CURB, z0}, {x, CURB, z1}, 2.5f);
    for (float z = z0 + 12; z < z1 - 24; z += 26) {
      prop(PR_LAMP, {q + s * 4.4f, CURB, z}, west ? PI : 0);
      prop(PR_BENCH, {q + s * 1.7f, CURB, z + 8}, west ? -PI / 2 : PI / 2);
    }
  }
  void edge(bool north, int i, float x0, float x1, float z0, float z1) {
    roads(x0, x1, z0, z1);
    const float road = north ? stZ(ST_HI) : stZ(ST_LO);
    MB m = mb();
    Block b = beyond(north, i);
    if (i < 0 || i + 1 >= AV_N)
      riverEnd(i < 0, x0, x1, z0, z1);
    else {
      auto lots = plan(b);
      if (farView) pavement(b.pad[0], {}, 0, false);
      sidewalkLife(b, lots);
      for (auto &l : lots) {
        if (l.tier.empty())
          openGround(l, b.id);
        else
          raise(l, b.id);
      }
    }
    Rng r(b.id * 3);
    float zb = north ? z0 : z1 - 22;
    const float sw = (x1 - x0) / roundf((x1 - x0) / 22), bw = sw - 1;
    for (float x = x0; x < x1 - 1; x += sw) {
      float h = 14 + r.r(0, 24) + centre(x, road) * 70;
      m.st = S(rgb(0x8a7c6a) * r.r(.7f, 1.2f), M_FACADE, .9f, 0, r.i(5) / 8.f);
      for (float q : {zb, zb + 22}) {
        MB w = facade({q > zb ? x : x + bw, 0, q}, {q > zb ? 1.f : -1.f, 0, 0}, {0, 0, q > zb ? 1.f : -1.f});
        w.st = m.st;
        float u = r.i(60) * 64.f;
        w.quadUV({0, 0, 0}, {bw, 0, 0}, {bw, h, 0}, {0, h, 0}, {u, 3.4f, u + bw + 1.4f, h + 3.4f});
      }
      m.bbox({x, 0, zb}, {x + bw, h, zb + 22}, 48 | 4 | 8);
      m.st = S(0x5e5850, M_ROOF, .95f);
      m.quad({x, h, zb + 22}, {x + bw, h, zb + 22}, {x + bw, h, zb}, {x, h, zb});
    }
    if (!farView) solidBox({x0, 0, north ? z0 : z1 - 22}, {x1, 60, north ? z0 + 22 : z1}, SF_CONCRETE);
  }
  void edgeNear(bool north, int i, float x0, float x1, float z0, float z1) { edge(north, i, x0, x1, z0, z1); }
  void edgeFar(bool north, int i, float x0, float x1, float z0, float z1) {
    farView = true;
    edge(north, i, x0, x1, z0, z1);
  }
