// ============================================================================
//  GRIDLOCK '02 — Extension Storefront Shops
//
//  Each entry adds a Fall 2002 NYC storefront sign, window neon, and
//  furnished interior automatically across Midtown & Hell's Kitchen!
//
//  Format:
//    {"NAME", "SUBTITLE", bgHex, fgHex, trimHex, FONT, awningStyle(0-2),
//     "NEON TEXT", neonHex, interiorKind('s'|'c'|'b'|'n'|'w'), optionalDistrict, optionalDisplay},
//
//  Display is a tWin illustration (0..21). Omit it for an unobstructed view of the room.
//  Interior kinds:
//    's' = shelves (deli/bodega/hardware/market)
//    'c' = counter/cafe (pizza/bagels/bakery/diner)
//    'b' = bar/bottles (liquor/bar/tavern)
//    'n' = neon/media (records/video/comics/electronics/copy)
//    'w' = wash/cleaners (laundromat/dry cleaners)
// ============================================================================
{"CLINTON BAGELS", "FRESH BAKED * LOX * COFFEE", 0xf4ead0, 0x8c2418, 0x1a5a3a, F_ROCK, 1, "BAGELS", 0xffa830, 'c', -1, 15},
{"9TH AVE SHOE REPAIR", "HEELS * SOLES * KEYS CUT", 0x2a2420, 0xf2d888, 0x8a3a24, F_COPPER, 0, "KEYS", 0xffd040, 's', -1, 10},
{"MIDTOWN COPY & PRINT", "24HR COPIES * FAX * BINDING", 0x16387a, 0xffffff, 0xe8481f, F_COND, 0, "COPY 24H", 0x60d8ff, 'n'},
{"LOTUS STEAM HOUSE", "CANTONESE DIM SUM * 7 AM TO 4 PM", 0x982e22, 0xffebbc, 0xd49331, F_COPPER, 1, "DIM SUM", 0xffac37, 'c', DS_LANTERN, 8},
{"HANA VIDEO", "KOREAN MOVIES * VHS * DVD * RENTALS", 0x263e5a, 0xffdf77, 0xb1372b, F_IMPACT, 1, "VIDEO", 0x66ccff, 's', DS_LANTERN, 4},
{"SAIGON LUNCH", "BANH MI * ICED COFFEE * TAKE OUT", 0x22543d, 0xffeda2, 0xe9a040, F_COND, 1, "OPEN", 0xff6234, 'c', DS_LANTERN},
{"MEI LIN TEA CO.", "OOLONG * JASMINE * TEAPOTS", 0xf6e6c6, 0x7b1f18, 0xb99b47, F_COPPER, 2, "TEA", 0xee9955, 's', DS_LANTERN},
{"SAKURA BOOKS", "JAPANESE BOOKS * MAGAZINES * MANGA", 0x392622, 0xffefd8, 0x993126, F_HELV, 1, "BOOKS", 0xff9855, 's', DS_LANTERN, 19},
{"PLUM TREE GIFTS", "PORCELAIN * PAPER GOODS * LANTERNS", 0x7d2532, 0xffdf9a, 0xc26c3d, F_COND, 1, "GIFTS", 0xffc048, 's', DS_LANTERN, 11},
{"DIAL TONE PAGER REPAIR", "BEEPERS * BATTERIES * WHILE U WAIT", 0x223751, 0xffd66a, 0x9e3529, F_COND, 1, "PAGERS", 0xffa830, 'n', DS_THEATER, 6},
{"LATE FEE VIDEO", "VHS EXCHANGE * 3 NIGHTS 3 BUCKS", 0x682b35, 0xffedb5, 0x251f40, F_IMPACT, 1, "REWIND", 0xff815a, 's', DS_HELLS, 4},
{"SELVAGE HOUSE", "WOOLENS * LININGS * TRADE ONLY", 0x254338, 0xeadcbb, 0x977448, F_COPPER, 0, "FABRIC", 0xffa830, 's', DS_GARMENT, 21},
{"GRAVEYARD SHIFT PRESS", "OVERNIGHT PRINTING * COPIES * FAX", 0x232934, 0xf2eee3, 0x914637, F_COND, 0, "24 HRS", 0x95c6ee, 'n', DS_MIDTOWN},
// Casino Arcade, west aisle then east aisle, from north to south.
{"JACKPOT DINER", "EGGS * STEAKS * OPEN ALL NIGHT", 0x86282c, 0xffedd2, 0xc18e50, F_ROCK, 1, "24 HRS", 0xff7455, 'c', DS_JERSEY, 15},
{"HIGH ROLLER RECORDS", "VINYL * CD SINGLES * MIX TAPES", 0x282136, 0xffd575, 0xa04030, F_IMPACT, 0, "VINYL", 0xffc635, 'n', DS_JERSEY, 1},
{"ROYAL FLUSH GIFTS", "SOUVENIRS * PLAYING CARDS * T-SHIRTS", 0x156050, 0xfff1d2, 0xb47834, F_COPPER, 1, "GIFTS", 0xffcc63, 's', DS_JERSEY, 11},
{"DOUBLE DOWN PIZZA", "TWO SLICES & A SODA $3.50", 0xae3926, 0xfff6d8, 0x254c2c, F_BRUSH, 2, "PIZZA", 0xff7750, 'c', DS_JERSEY, 2},
{"LUCKY PENNY PAWN", "GOLD * CAMERAS * MUSICAL INSTRUMENTS", 0xf6ba45, 0x3e251c, 0xa34d30, F_ROCK, 0, "CASH", 0xffee79, 's', DS_JERSEY, 17},
{"ACE HIGH JEWELERS", "WATCHES * DIAMONDS * APPRAISALS", 0x172949, 0xffedb5, 0x935c36, F_COPPER, 2, "GOLD", 0xffcf60, 's', DS_JERSEY},
{"BOARDWALK PHOTO", "1 HOUR FILM * PASSPORTS * ENLARGEMENTS", 0x305265, 0xfef5d0, 0xb94629, F_COND, 1, "1 HR", 0x9be0ff, 'n', DS_JERSEY, 9},
{"LAST CALL LOUNGE", "COCKTAILS * LIVE PIANO * NO COVER", 0x532334, 0xffdc9b, 0x9b5630, F_BRUSH, 2, "LOUNGE", 0xff8052, 'b', DS_JERSEY, 14},
