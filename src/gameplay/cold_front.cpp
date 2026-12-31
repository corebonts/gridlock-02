#include "game.h"
// Cold Front. The checkpoint already snapshots cnt and num, so partial loads,
// time remaining and the last completed exposure survive a retry.
namespace ColdFront {
constexpr vec3 pressCar{1584, 1, 373}, marketCar{118, 1, -80}, studioVan{-176, 1, 72};
constexpr vec3 gate{-264, 1, 1028}, crane{-135, 1, 1028}, freezer{-2050, 41, -470};
const vec3 apron{AIRPORT_RD, NJ_Y + 1, -470};
constexpr vec3 envelopes[] = {{1101.47f, 1, 158.75f}, {648.69f, 1, -386.75f}, {275, 1, 368}};
constexpr vec3 views[] = {{792, 1, -875}, {792, 1, -840}, {792, 1, -806}};

static bool steady(float &elapsed, bool framed, float duration, float dt, const char *label) {
  elapsed = framed ? elapsed + dt : 0;
  gDash.meterName = label;
  gDash.meter = sat(elapsed / duration);
  gDash.timer = std::max(0.f, duration - elapsed);
  return elapsed >= duration;
}

static bool tail(float &suspicion, float gap, float dt) {
  suspicion = sat(suspicion + dt * (gap < 19 ? .22f : gap > 105 ? .13f : -.09f));
  gDash.meterName = "SUSPICION";
  gDash.meter = suspicion;
  return suspicion < 1;
}

static bool cargo(float &condition, float &last, const Vehicle &c, float spoil, float dt) {
  if (last > 0) condition -= 1.65f * std::max(0.f, last - c.health);
  last = c.health;
  condition -= dt * (spoil + (c.up().y < .55f ? .12f : 0));
  gDash.meter = sat(condition);
  gDash.meterName = "CARGO";
  return condition > 0;
}

static bool reverseBay(const Vehicle &truck, vec3 bay, float &backed) {
  if (!near2(truck.p, bay, 5) || fabsf(truck.fwd().x) < .9f)
    backed = 0;
  else if (truck.speed() < -.5f)
    backed = 1;
  return backed && len(truck.v) < .45f && truck.up().y > .85f;
}
}  // namespace ColdFront

void Missions::coldFront(float dt) {
  using namespace ColdFront;
  if (st == 0) {
    if (!fresh) return;
    std::vector<Beat> lines;
    switch (cur) {
      case 12:
        lines = {{C_RUTH, "My editor wants two independent sources. I've got a drunk forklift operator and you. Try to look independent."},
                 {C_DEX, "Independent costs extra."},
                 {C_RUTH, "Three paper drops. Park, Sixth, Eighth. Take the envelopes off the bundles before the afternoon edition closes."}};
        break;
      case 13:
        lines = {{C_RUTH, "Same lot number twice. Once on a destruction order, once on a delivery slip."},
                 {C_DEX, "Maybe the tomatoes came back."},
                 {C_RUTH, "Follow the inspector west. Two car lengths and he sees you. A block and a half and I lose my story."}};
        break;
      case 14:
        lines = {{C_RUTH, "Hotel Chateau. Thirty-six exposures. One delivery van. You're driving."},
                 {C_DEX, "What do I do if they see us?"},
                 {C_RUTH, "What I tell the editor when he asks where I am. Make tracks."}};
        break;
      case 15:
        lines = {{C_GUS, "They condemned my tomatoes on Tuesday. Wednesday, I ate one at a forty-dollar restaurant."},
                 {C_DEX, "How'd you know they were yours?"},
                 {C_GUS, "My kid puts a little G on every one. Take the box truck through Hudson Freight. Back up to both loads."}};
        break;
      case 16:
        lines = {{C_GUS, "Look at this toll receipt. My truck went through the Palisade Tunnel AFTER they scrapped it."},
                 {C_DEX, "North Star. I know that freezer."},
                 {C_GUS, "Bring the whole truck home. Once you unplug it, you're driving a very expensive lunchbox."}};
        break;
      case 17:
        lines = {{C_GUS, "White van on Twelfth. Every original invoice is in the glove box."},
                 {C_DEX, "And the black car?"},
                 {C_GUS, "Two gentlemen who strongly prefer copies. Knock them out of the picture first."}};
        break;
      case 18:
        act[1].put(C_GUS, CHANNEL9 + vec3{2, 0, 0}, PI);
        lines = {{C_RUTH, "The contractor bills City Hall for disposal, then sells the same load to the Chateau."},
                 {C_GUS, "I get the bill for carting. That's three customers for one tomato."},
                 {C_RUTH, "Channel 9 wants the handoff on tape. Pick up the crew on Eleventh. Box the truck in under the crane."}};
        break;
    }
    talk(0, std::move(lines), [this] {
      act[0].on = act[1].on = false;
      next();
    });
    return;
  }
  if (talking() || (cur == 18 && st == 7)) return;
  if (cur == 12) {
    gDash.timer = std::max(0.f, 390 - t);
    if (t >= 390) return fail("The presses rolled without us.");
    goal(envelopes[cnt], "Skate to the paper bundles and collect the envelope", 3);
    gDash.countName = "ENVELOPES";
    gDash.count = cnt;
    gDash.countMax = 3;
    if (hero.mode == PM_BOARD && at(envelopes[cnt], 5)) {
      snd.play(SX_CASH);
      if (++cnt == 3) return pass("Lot 814. Destroyed at noon, delivered at two. That's quite a recovery.");
      say(C_RUTH, cnt == 1 ? "A disposal order. Next bundle's on Sixth." : "A hotel receipt. Get me the carbon copy on Eighth.");
    }
    return;
  }

  // Slot zero is the first ride. The recovered shipments in Jersey and
  // Manhattan use slot one, including on a single-car checkpoint restore.
  if (st == 1) {
    vec3 p = cur < 15 ? pressCar : cur == 18 ? studioVan : marketCar;
    int kind = cur == 15 ? VK_TRUCK : cur == 18 ? VK_VAN : cur == 17 ? VK_PICKUP : VK_SEDAN;
    if (dead(0)) return fail("That ride's done for.");
    if (!veh(0) && mine() && len(mine()->p - p) < 9) return noGoal("Move your car clear of the pickup");
    if (!need(0, kind, p, PI, rgb(cur == 18 ? 0xddd8c9 : 0x465465))) return goal(p, "Collect the vehicle");
    if (!atWheel(0, cur == 18 ? "Take the Channel 9 van" : cur == 15 ? "Collect the box truck" : "Get in the waiting car")) return;
    num[0] = 1;
    next();
    keep();
    return;
  }

  // The escort and the inspector move under the existing traffic pilot.
  auto drive = [&](int slot, vec3 destination, float speed) {
    Vehicle &c = *veh(slot);
    c.driver = DR_GANG;
    drv[slot].drive(c, destination, {}, speed, cur != 13, dt);
  };
  auto security = [&](int slot, vec3 p, float yaw) {
    if (num[6] < 5 && car[slot].i < 0 && need(slot, VK_SUV, p, yaw, rgb(0x28272a))) police.enlist(car[slot].i, 2);
  };
  auto escape = [&](vec3 dest, const char *text) {
    bool close = false;
    for (int i : {3, 4})
      if (veh(i) && !dead(i) && veh(i)->driver == DR_GANG) {
        show(i, 0xf85639, BI_ENEMY, "Security");
        if (at(veh(i)->p, 85)) close = true;
      }
    float prior = num[6];
    num[6] = close ? 0 : num[6] + dt;
    if (num[6] < 5) {
      noGoal("Lose security or disable their cars");
      return false;
    }
    if (prior < 5) police.callOff();
    goal(dest, text, 5);
    return at(dest, 7) && len(hero.v) < 1.5f;
  };

  int ride = (cur == 16 && st >= 4) || (cur == 17 && st >= 3) ? 1 : 0;
  if (dead(ride)) return fail("The vehicle is wrecked.");
  if (cur == 15 || (cur == 16 && st >= 5)) {
    if (!veh(ride) || !cargo(num[0], num[1], *veh(ride), cur == 16 ? 1.f / 420 : 0, dt)) return fail("Gus can't sell tomato soup in a cardboard box.");
    if (cur == 16) gDash.timer = num[0] * 420;
  }
  if (cur == 16 && st == 4) {
    // The loading apron is 90 m off the road graph. Guide the player
    // to the driveway first, then switch to the actual truck.
    if (!at(freezer, 115) && !veh(1)) {
      if (dead(0)) return fail("You lost the car on the way to North Star.");
      if (atWheel(0, "Return to the car")) goal(apron, "Follow the toll slip to North Star on Airport Road", 8);
      return;
    }
    if (!need(1, VK_TRUCK, freezer, PI, rgb(0xe4e4d8))) return goal(freezer, "Recover the refrigerated truck");
  }
  if (cur == 18 && st >= 4 && st <= 5 && !aboard(0)) return fail("You left the camera crew.");
  if (cur == 14 && st == 2 && !aboard(0)) num[2] = 0;
  if (cur == 13 && aboard(1)) return fail("You stole the inspector's car.");
  if (cur == 17 && st == 2 && (aboard(1) || aboard(2))) return fail("The escort called for backup.");
  if (cur == 13 && !aboard(0) && veh(1) && !tail(num[2], 0, dt)) return fail("He spotted you.");
  if (cur == 18 && st == 3 && t > 145) return fail("The final shipment left.");
  if (!atWheel(ride, ride ? "Take the shipment and the paperwork" : "Get back in your vehicle")) return;

  switch (cur) {
    case 13: {
      if (dead(1)) return fail("The inspector called it in.");
      Vehicle *c = need(1, VK_INSPECTOR, {1530, 1, 377}, PI);
      if (!c) return goal(pressCar, "Wait for the inspector");
      float gap = len(flat(hero.p - c->p));
      if (!tail(num[2], gap, dt) || rammed(1) > 0) return fail(gap > 105 ? "You lost the inspector." : "He spotted the tail.");
      const vec3 route[] = {{-264, 1, 380}, gate};
      if (near2(c->p, route[cnt], 18, 5)) {
        if (cnt == 1) return pass("Hudson Freight. Now why would a city inspector need a private warehouse?");
        ++cnt;
        say(C_RUTH, "He's turning south. Keep a little traffic between you.");
      }
      drive(1, route[cnt], 10);
      goal(c->p, gap < 19 ? "Back off!" : gap > 105 ? "Catch up!" : "Follow the inspector at 20 to 100 metres", 2, false);
      break;
    }
    case 14:
      if (st == 2) {
        need(1, VK_VAN, {788, 1, -840}, PI / 2, rgb(0xe8e5de));
        if (dead(1)) return fail("The delivery went up in smoke.");
        goal(views[cnt], "Hotel Chateau - park in the circle for Ruth's shot", 4);
        if (steady(num[2], veh(1) && at(views[cnt], 5) && len(hero.v) < .45f, 5, dt, "FRAMING")) {
          num[2] = 0;
          snd.play(SX_DOOR);
          if (++cnt == 3) {
            say(C_RUTH, "Got the plates. They've got ours. MOVE!");
            next();
          } else
            say(C_RUTH, cnt == 1 ? "Got the hotel sign. Pull up to the van." : "City seals still on the boxes. One more angle.");
          keep();
        }
      } else {
        security(3, {792, 1, -912}, PI / 2);
        security(4, {792, 1, -760}, -PI / 2);
        if (escape(pressCar, "Stop at the Globe with the film")) pass("My editor says he's holding page one. That's a first.");
      }
      break;
    case 15:
      if (st == 2) {
        goal(gate, "Enter Hudson Freight from Eleventh Avenue", 7);
        if (at(gate, 10)) next();
      } else if (st < 5) {
        vec3 bay = st == 3 ? vec3{-220, 1, 1028} : vec3{-175, 1, 1028};
        goal(bay, num[2] ? "Brake to load" : "Drive past the bay, reverse into the ring and stop", 4);
        if (reverseBay(*mine(), bay, num[2])) {
          num[2] = 0;
          next();
          keep();
          say(C_GUS, st == 4 ? "That's the greens. Tomatoes in the next bay." : "Out under the crane and home to Ninth.");
        }
      } else {
        goal(marketCar, "Stop at Ninth Market with the produce", 5);
        if (at(marketCar, 7) && len(hero.v) < 1) pass("Hey, there's a toll slip under the lettuce.");
      }
      break;
    case 16:
      if (st == 2) {
        goal(gate, "Take Eleventh Avenue to the Palisade Tunnel", 7);
        if (at(gate, 13)) next();
      } else if (st == 3) {
        vec3 bore{-800, TUN_Y + 1, TUN_Z - TUN_BORE_OFF};
        goal(bore, "Follow the westbound bore to Jersey", 4);
        if (at(bore, 10)) {
          next();
          keep();
        }
      } else if (st == 4) {
        say(C_GUS, "Clock's running. Get back to the Moonlight before the ice goes.");
        next();
        keep(1);
      } else {
        if (at(freezer, 55)) return goal(apron, "Drive west out to Airport Road", 6);
        goal(marketCar, "Deliver the cold shipment to Ninth Market", 5);
        if (at(marketCar, 7) && len(hero.v) < 1) pass("The invoice says 'destroyed'. Tell that to the lettuce.");
      }
      break;
    case 17:
      if (st == 2) {
        const vec3 lead{-440, 1, 810};
        if (dead(1)) return fail("The invoices burned with the van.");
        Vehicle *van = need(1, VK_VAN, lead, PI / 2, rgb(0xf2eee3));
        if (!van) return goal(lead, "Intercept the convoy on Twelfth Avenue");
        Vehicle *escort = need(2, VK_SUV, {-440, 1, 790}, PI / 2, rgb(0x18181a));
        if (!escort && !lost(2)) return goal(lead, "Catch the convoy on Twelfth");
        const vec3 loop[] = {{-440, 1, 988}, {-88, 1, 988}, {-88, 1, 380}, {-440, 1, 380}};
        if (near2(van->p, loop[cnt], 18, 5)) cnt = (cnt + 1) % 4;
        drive(1, loop[cnt], 9);
        if (len(flat(van->p - hero.p)) > 350) return fail("The convoy got away.");
        if (escort) escort->health -= rammed(2) * .035f;
        if (!escort || dead(2) || escort->health < .48f) {
          for (int k : {1, 2})
            if (Vehicle *c = veh(k)) {
              c->driver = DR_NONE;
              c->in = VehCtl();
              c->in.brk = 1;
              c->in.hand = true;
            }
          say(C_GUS, "Driver's had enough. Get the van!");
          next();
        } else {
          drive(2, van->p - van->fwd() * 13, 14);
          goal(escort->p, "Ram the black escort until it gives up", 2, false);
          gDash.meterName = "ESCORT";
          gDash.meter = sat((escort->health - .48f) / .52f);
        }
      } else if (st == 3) {
        next();
        keep(1);
      } else {
        if (fresh) {
          float s;
          int lane = gMap.nearest(hero.p, &s, mine()->fwd(), false, 80);
          if (lane >= 0) {
            for (int i : {3, 4}) {
              vec3 dir;
              float offset = (i - 2) * 18.f;
              vec3 p = gMap.at(lane, s > 38 ? s - offset : std::min(s + offset, gMap.lane[lane].len), &dir);
              if (!at(p, 9) && (!veh(3) || len(p - veh(3)->p) > 8)) security(i, p, atan2f(dir.z, dir.x));
            }
          }
        }
        if (!num[3]) {
          for (int i : {3, 4})
            if (!dead(i)) show(i, 0xf85639, BI_ENEMY, "Security");
          goal(crane, "Cut through Hudson Freight with the invoices", 5);
          if (at(crane, 8)) num[3] = 1;
        } else if (escape(marketCar, "Stop at the Moonlight with the invoices"))
          pass("Disposal fees AND hotel receipts. Get me that reporter.");
      }
      break;
    case 18:
      if (st == 2) {
        vec3 crew{-264, 1, 152};
        if (!act[2].on && at(crew, 100)) {
          act[2].put(C_FARE, Player::freeNear(onLand({-254, 1, 143}), 1), PI, 902);
          act[2].look.wear |= WR_CAMERA;
          act[3].put(C_FARE, Player::freeNear(onLand({-254, 1, 152}), 1), PI, 903);
        }
        goal(crew, "Stop for the Channel 9 camera crew", 6);
        if (at(crew, 8) && len(hero.v) < 1) {
          act[2].on = act[3].on = false;
          say(C_RUTH, "Tape's in. Get us to the east end of the crane before the truck clears it.");
          next();
          keep();
        }
      } else if (st == 3 || st == 4) {
        vec3 block{-110, 1, 1028};
        if (dead(1)) return fail("The evidence went up in flames.");
        Vehicle *truck = need(1, VK_TRUCK, {-175, 1, 1028}, 0, rgb(0xeee9dc));
        if (st == 3) {
          goal(block, "Race to the east entrance of Hudson Freight", 6);
          gDash.timer = std::max(0.f, 145 - t);
          if (truck && at(block, 16)) next();
        } else if (truck) {
          goal(crane, "Block the truck under the crane and hold your ground", 6);
          if (truck->p.x > -120 || t > 55) return fail("The shipment slipped past the crane.");
          bool blocked = near2(truck->p, crane, 13) && at(truck->p, 12) && hero.p.x > truck->p.x && fabsf(hero.p.z - truck->p.z) < 3;
          truck->driver = DR_GANG;
          truck->mode = VM_SIM;
          truck->engine = true;
          truck->in = VehCtl();
          if (blocked || len(truck->v) > 5)
            truck->in.brk = blocked ? 1 : .15f;
          else
            truck->in.thr = .45f;
          if (steady(num[2], blocked && len(truck->v) < 1, 2, dt, "BLOCKADE")) {
            num[2] = 0;
            next();
          }
        }
      } else if (st == 5) {
        if (dead(1) || !at(crane, 40)) return fail("The crew lost the evidence.");
        // Security tries to destroy the evidence. Put the van in its path
        // or drive the attacker away while the crew runs the tape.
        if (need(2, VK_SUV, {-220, 1, 1028}, 0, rgb(0x22242a))) {
          if (!dead(2)) {
            drv[2].ai.way = Pilot::RAM;
            drv[2].ai.prey = car[1].i;
            drive(2, veh(1)->p, 12);
            show(2, 0xf85639, BI_ENEMY, "Security");
          }
        }
        show(1, 0x5dcc83, BI_CAR, "Evidence");
        goal(crane, "Protect the shipment and keep the crew close", 7);
        if (!near2(veh(1)->p, crane, 20, 6)) return fail("The truck moved out of shot.");
        if (at(veh(1)->p, 23)) num[2] += dt;
        gDash.meter = sat(num[2] / 25);
        gDash.meterName = "RECORDING";
        if (num[2] >= 25) {
          if (veh(2)) {
            veh(2)->in = {};
            veh(2)->driver = DR_NONE;
          }
          say(C_RUTH, "We've got it. Get that tape to the tower!");
          next();
          keep();
        }
      } else if (st == 6) {
        security(3, gate, 0);
        security(4, {-88, 1, 988}, PI / 2);
        if (escape(studioVan, "Deliver the tape to Channel 9")) {
          next();
          places.dip([this] {
            if (cur != 18) return;
            if (mine()) mine()->driver = DR_NONE;
            clean();
            W.stream(DINER, {}, true);
            player.toFoot(onLand(DINER + vec3{0, 0, 2}), -PI / 2);
            act[0].put(C_GUS, DINER, PI / 2);
            act[1].put(C_RUTH, DINER + vec3{2, 0, 0}, PI);
            talk(0,
                 {{C_RUTH, "Lead story. City froze the contract. And that's your green wagon outside, Dex."},
                  {C_GUS, "Gus MARINA? They spelled my name wrong. What am I, a place to park a boat?"},
                  {C_DEX, "Want me to call the station?"},
                  {C_GUS, "After pie. Tonight we eat dessert first."}},
                 [this] {
                   act[0].on = act[1].on = false;
                   pass();
                 });
          });
        }
      }
      break;
  }
}
