// Magic tab: schools, their colours and lines, tiers, icons. Colours are the UI
// kit's school variables; Destruction's lines are the Magic / Iter 1 design's,
// the other schools' follow the same idea (plugin/src/Magic.cpp decides them).
import type { School, Spell } from '../bridge/types'
import { MAGIC_TAB_ICONS, POWER_ICONS, SHOUT_ICONS, SKILL_ICONS, SPELL_ICONS } from './magicIcons'

export type MagicCategory = School | 'powers' | 'shouts'

export const SCHOOLS: { id: School; label: string; colour: string }[] = [
  { id: 'alteration', label: 'Alteration', colour: '#8fc4ff' },
  { id: 'conjuration', label: 'Conjuration', colour: '#b9a3ff' },
  { id: 'destruction', label: 'Destruction', colour: '#f2875a' },
  { id: 'illusion', label: 'Illusion', colour: '#e89bc8' },
  { id: 'restoration', label: 'Restoration', colour: '#ffd27a' },
]
export const schoolOf = (id: School) => SCHOOLS.find((s) => s.id === id)!

export const CATEGORIES: { id: MagicCategory; label: string; icon: string }[] = [
  ...SCHOOLS.map((s) => ({ id: s.id, label: s.label, icon: SKILL_ICONS[s.label] })),
  { id: 'powers', label: 'Powers', icon: MAGIC_TAB_ICONS.Powers },
  { id: 'shouts', label: 'Shouts', icon: MAGIC_TAB_ICONS.Shouts },
]

export const TIERS = [
  { label: 'Novice', requires: 'Any skill' },
  { label: 'Apprentice', requires: 'Skill 25' },
  { label: 'Adept', requires: 'Skill 50' },
  { label: 'Expert', requires: 'Skill 75' },
  { label: 'Master', requires: 'Skill 100' },
]

// Lines (rows) per school, in display order.
export const LINES: Record<School, { id: string; label: string; note: string }[]> = {
  destruction: [
    { id: 'fire', label: 'Fire', note: 'Burns over time' },
    { id: 'frost', label: 'Frost', note: 'Slows, drains Stamina' },
    { id: 'shock', label: 'Shock', note: 'Drains Magicka' },
    { id: 'other', label: 'Other', note: 'Other destruction' },
  ],
  restoration: [
    { id: 'healing', label: 'Healing', note: 'Restores Health' },
    { id: 'wards', label: 'Wards', note: 'Absorbs spells' },
    { id: 'undead', label: 'Undead', note: 'Turns the dead' },
    { id: 'other', label: 'Other', note: 'Other restoration' },
  ],
  illusion: [
    { id: 'calm', label: 'Calm', note: 'Stops fights' },
    { id: 'fear', label: 'Fear', note: 'Makes foes flee' },
    { id: 'fury', label: 'Fury', note: 'Turns foes on each other' },
    { id: 'courage', label: 'Courage', note: 'Emboldens allies' },
    { id: 'stealth', label: 'Stealth', note: 'Unseen, unheard' },
  ],
  conjuration: [
    { id: 'atronachs', label: 'Summons', note: 'Calls a creature' },
    { id: 'necromancy', label: 'Necromancy', note: 'Raises the dead' },
    { id: 'bound', label: 'Bound', note: 'Conjured weapons' },
    { id: 'other', label: 'Other', note: 'Other conjuration' },
  ],
  alteration: [
    { id: 'flesh', label: 'Flesh', note: 'Hardens the skin' },
    { id: 'light', label: 'Light', note: 'Lights the way' },
    { id: 'detect', label: 'Detect', note: 'Senses life' },
    { id: 'paralysis', label: 'Paralysis', note: 'Holds foes still' },
    { id: 'utility', label: 'Utility', note: 'Other uses' },
  ],
}

/** The spell's own icon when it is a vanilla spell, else its school's. */
export function spellIcon(spell: Pick<Spell, 'name' | 'school'>): string {
  return SPELL_ICONS[spell.school]?.[spell.name] ?? SKILL_ICONS[schoolOf(spell.school).label]
}
export const powerIcon = (name: string) => POWER_ICONS[name] ?? MAGIC_TAB_ICONS.Powers
export const shoutIcon = (name: string) => SHOUT_ICONS[name] ?? MAGIC_TAB_ICONS.Shouts

/** "#rrggbb" at an opacity. */
export function alpha(hex: string, a: number): string {
  const n = parseInt(hex.slice(1), 16)
  return `rgba(${(n >> 16) & 255}, ${(n >> 8) & 255}, ${n & 255}, ${a})`
}
