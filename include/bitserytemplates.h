#pragma once

#include <bitsery/adapter/buffer.h>
#include <bitsery/bitsery.h>
#include <bitsery/brief_syntax.h>
#include <bitsery/brief_syntax/map.h>
#include <bitsery/brief_syntax/set.h>
#include <bitsery/traits/array.h>
#include <bitsery/traits/string.h>
#include <bitsery/traits/vector.h>

#include "damageindicator.h"
#include "entity.h"
#include "particles.h"
#include "player.h"

template <typename S>
void serialize(S& s, ParticleSpawnInfo& o) {
  s.value4b(o.ParticleCode);
  s.container4b(o.position);
  s.container4b(o.direction);
  s.value1b(o.SourceExists);
  s.value1b(o.SourcePlayer);
  s.value8b(o.SourceEntityIndex);
}

template <typename S>
void serialize(S& s, EntityDamageInfo& o) {
  s.value1b(o.TargetIsPlayer);
  s.value8b(o.TargetEntityIndex);
  s.value1b(o.FromPlayer);
  s.value8b(o.SourceEntityIndex);
  s.value4b(o.damage);
  s.value4b(o.push);
  s.container4b(o.pushdir);
}

template <typename S>
void serialize(S& s, DamageLocation& o) {
  s.value4b(o.lifestart);
  s.value4b(o.lifetime);
  s.container4b(o.position);
}

template <typename S>
void serialize(S& s, EntitySpawnInfo& o) {
  s.value4b(o.teamindex);
  s.value4b(o.hp);
  s.text1b(o.name, 32);
  s.value4b(o.EntityIndex);
  s.container4b(o.direction);
  s.container4b(o.position);
  s.container4b(o.velocityvec3);
  s.value4b(o.State);
  s.value1b(o.SourceExists);
  s.value1b(o.SourcePlayer);
  s.value1b(o.Respawn);
  s.value8b(o.SourceEntityIndex);
}

template <typename S>
void serialize(S& s, playerdatapacket& o) {
  s.value1b(o.altattack);
  s.value1b(o.attack);
  s.value1b(o.dash);
  s.value8b(o.ID);
  s.value4b(o.teamindex);
  s.value1b(o.IsGrounded);
  s.value1b(o.currentweapon);
  s.value1b(o.jump);
  s.container4b(o.lookdir);
  s.container4b(o.movevec2);
  s.container4b(o.position);
  s.value4b(o.State);
  s.value1b(o.respawned);
  s.value4b(o.StateFrame);
  s.container4b(o.velocityvec3);
}

template <typename S>
void serialize(S& s, S2CPlayerInfo& o) {
  s.value8b(o.ID);
  s.value4b(o.hp);
}