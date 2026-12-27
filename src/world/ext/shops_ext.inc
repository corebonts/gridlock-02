// ============================================================================
//  GRIDLOCK '02 — Extension Storefront Shops
//
//  Each entry adds a Fall 2002 NYC storefront sign, window neon, and
//  furnished interior automatically across Midtown & Hell's Kitchen!
//
//  Format:
//    {"NAME", "SUBTITLE", bgHex, fgHex, trimHex, FONT, awningStyle(0-2),
//     "NEON TEXT", neonHex, interiorKind('s'|'c'|'b'|'n'|'w'), optionalDistrict},
//
//  Interior kinds:
//    's' = shelves (deli/bodega/hardware/market)
//    'c' = counter/cafe (pizza/bagels/bakery/diner)
//    'b' = bar/bottles (liquor/bar/tavern)
//    'n' = neon/media (records/video/comics/electronics/copy)
//    'w' = wash/cleaners (laundromat/dry cleaners)
// ============================================================================
{"CLINTON BAGELS", "FRESH BAKED * LOX * COFFEE", 0xf4ead0, 0x8c2418, 0x1a5a3a, F_ROCK, 1, "BAGELS", 0xffa830, 'c'},
{"9TH AVE SHOE REPAIR", "HEELS * SOLES * KEYS CUT", 0x2a2420, 0xf2d888, 0x8a3a24, F_COPPER, 0, "KEYS", 0xffd040, 's'},
{"MIDTOWN COPY & PRINT", "24HR XEROX * FAX * BINDING", 0x16387a, 0xffffff, 0xe8481f, F_COND, 0, "COPY 24H", 0x60d8ff, 'n'},
{"LOTUS STEAM HOUSE", "CANTONESE DIM SUM * 7 AM TO 4 PM", 0x982e22, 0xffebbc, 0xd49331, F_COPPER, 1, "DIM SUM", 0xffac37, 'c', DS_LANTERN},
{"HANA VIDEO", "KOREAN MOVIES * VHS * DVD * RENTALS", 0x263e5a, 0xffdf77, 0xb1372b, F_IMPACT, 1, "VIDEO", 0x66ccff, 'n', DS_LANTERN},
{"SAIGON LUNCH", "BANH MI * ICED COFFEE * TAKE OUT", 0x22543d, 0xffeda2, 0xe9a040, F_COND, 1, "OPEN", 0xff6234, 'c', DS_LANTERN},
{"MEI LIN TEA CO.", "OOLONG * JASMINE * TEAPOTS", 0xf6e6c6, 0x7b1f18, 0xb99b47, F_COPPER, 2, "TEA", 0xee9955, 's', DS_LANTERN},
{"SAKURA BOOKS", "JAPANESE BOOKS * MAGAZINES * MANGA", 0x392622, 0xffefd8, 0x993126, F_HELV, 1, "BOOKS", 0xff9855, 's', DS_LANTERN},
{"PLUM TREE GIFTS", "PORCELAIN * PAPER GOODS * LANTERNS", 0x7d2532, 0xffdf9a, 0xc26c3d, F_COND, 1, "GIFTS", 0xffc048, 's', DS_LANTERN},
