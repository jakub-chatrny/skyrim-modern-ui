// Mock spellbook and perk trees for the browser, after the Magic / Iter 1 and
// Skills / Iter 1 designs.
import type { Perk, School, SkillTree, SkillTrees, Spell, Spellbook } from './types'

let next = 0x100
const id = () => `0x0000${(next++).toString(16).toUpperCase().padStart(4, '0')}`

const spell = (
  school: School,
  name: string,
  tier: number,
  line: string,
  known: boolean,
  cost: number,
  description: string,
  extra: Partial<Spell> = {},
): Spell => ({
  id: id(),
  name,
  school,
  tier,
  line,
  known,
  cost,
  minimumSkill: tier * 25,
  tome: [30, 80, 340, 700, 1300][tier] ?? null,
  cast: ['Wall of Flames', 'Wall of Frost', 'Wall of Storms', 'Flames', 'Frostbite', 'Sparks'].includes(name)
    ? 'Concentration'
    : 'Fire and Forget',
  hand: null,
  order: /Rune|Wall/.test(name) ? 4 : /Cloak/.test(name) ? 3 : 0,
  twoHanded: tier === 4,
  favorite: false,
  description,
  ...extra,
})

export function mockSpellbook(): Spellbook {
  const d = (n: string, t: number, l: string, k: boolean, c: number, x: Partial<Spell> = {}) =>
    spell('destruction', n, t, l, k, c, `A ${l} spell.`, x)
  return {
    skills: { alteration: 29, conjuration: 22, destruction: 58, illusion: 15, restoration: 44 },
    spells: [
      d('Flames', 0, 'fire', true, 14, { hand: 'right', favorite: true, description: 'A gout of fire that does 8 points per second.' }),
      d('Firebolt', 1, 'fire', true, 41, { description: 'A blast of fire that does 25 points of damage.' }),
      d('Fire Rune', 1, 'fire', true, 155),
      d('Fireball', 2, 'fire', true, 133, { description: 'A fiery explosion that does 40 damage to everyone in a 15 ft radius.' }),
      d('Flame Cloak', 2, 'fire', true, 144),
      d('Incinerate', 3, 'fire', false, 254),
      d('Wall of Flames', 3, 'fire', false, 71),
      d('Fire Storm', 4, 'fire', false, 1360),
      d('Frostbite', 0, 'frost', true, 16),
      d('Ice Spike', 1, 'frost', true, 48),
      d('Frost Rune', 1, 'frost', false, 155),
      d('Ice Storm', 2, 'frost', false, 117),
      d('Frost Cloak', 2, 'frost', false, 144),
      d('Icy Spear', 3, 'frost', false, 254),
      d('Wall of Frost', 3, 'frost', true, 71),
      d('Blizzard', 4, 'frost', true, 1336),
      d('Sparks', 0, 'shock', true, 14),
      d('Lightning Bolt', 1, 'shock', true, 41),
      d('Lightning Rune', 1, 'shock', false, 155),
      d('Chain Lightning', 2, 'shock', true, 133),
      d('Lightning Cloak', 2, 'shock', false, 144),
      d('Thunderbolt', 3, 'shock', false, 254),
      d('Wall of Storms', 3, 'shock', false, 71),
      d('Lightning Storm', 4, 'shock', false, 1360),
      spell('restoration', 'Healing', 0, 'healing', true, 12, 'Heals the caster 10 points per second.', { hand: 'left' }),
      spell('restoration', 'Fast Healing', 1, 'healing', true, 65, 'Heals the caster 50 points.'),
      spell('restoration', 'Lesser Ward', 0, 'wards', true, 34, 'Ward that absorbs 40 points of spell damage.'),
      spell('restoration', 'Turn Undead', 1, 'undead', false, 84, 'Undead up to level 6 flee for 30 seconds.'),
      spell('alteration', 'Oakflesh', 0, 'flesh', true, 100, 'Improves the caster\'s armor rating by 40 points for 60 seconds.'),
      spell('alteration', 'Candlelight', 0, 'light', true, 21, 'Creates a hovering light that lasts for 60 seconds.'),
      spell('conjuration', 'Conjure Familiar', 0, 'atronachs', true, 66, 'Summons a Spectral Wolf for 60 seconds.'),
      spell('conjuration', 'Bound Sword', 0, 'bound', true, 76, 'Creates a magic sword for 120 seconds.'),
      spell('illusion', 'Clairvoyance', 0, 'stealth', true, 25, 'Shows the path to the current goal.'),
    ],
    powers: [
      { id: id(), name: 'Battle Cry', lesser: false, equipped: false, favorite: false, description: 'Targets in the area flee.' },
      { id: id(), name: 'Ritual Stone', lesser: false, equipped: true, favorite: false, description: 'Raises the dead to fight for you.' },
    ],
    shouts: [
      {
        id: id(),
        name: 'Unrelenting Force',
        equipped: false,
        favorite: true,
        words: [
          { word: 'Fus', translation: 'Force', known: true, unlocked: true, cooldown: 20 },
          { word: 'Ro', translation: 'Balance', known: true, unlocked: false, cooldown: 30 },
          { word: 'Dah', translation: 'Push', known: false, unlocked: false, cooldown: 45 },
        ],
        description: 'Your Voice is raw power, pushing aside anything that stands in your path.',
      },
    ],
  }
}

const perk = (name: string, x: number, y: number, ranks: number, rank: number, requires: number, links: string[] = [], extra: Partial<Perk> = {}): Perk => ({
  id: name,
  name,
  x,
  y,
  ranks,
  rank,
  requires,
  available: false,
  root: false,
  description: `${name}: does something useful.`,
  links,
  ...extra,
})

const SKILLS: [string, string, SkillTree['tree'], number][] = [
  ['OneHanded', 'One-Handed', 'warrior', 47],
  ['TwoHanded', 'Two-Handed', 'warrior', 18],
  ['Archery', 'Archery', 'warrior', 52],
  ['Block', 'Block', 'warrior', 34],
  ['HeavyArmor', 'Heavy Armor', 'warrior', 41],
  ['Smithing', 'Smithing', 'warrior', 100],
  ['Alteration', 'Alteration', 'mage', 29],
  ['Conjuration', 'Conjuration', 'mage', 22],
  ['Destruction', 'Destruction', 'mage', 56],
  ['Enchanting', 'Enchanting', 'mage', 38],
  ['Illusion', 'Illusion', 'mage', 15],
  ['Restoration', 'Restoration', 'mage', 44],
  ['Alchemy', 'Alchemy', 'thief', 31],
  ['LightArmor', 'Light Armor', 'thief', 20],
  ['Lockpicking', 'Lockpicking', 'thief', 26],
  ['Pickpocket', 'Pickpocket', 'thief', 16],
  ['Sneak', 'Sneak', 'thief', 39],
  ['Speech', 'Speech', 'thief', 35],
]

export function mockSkillTrees(): SkillTrees {
  const oneHanded: Perk[] = [
    perk('Armsman', 3, 0, 5, 2, 0, ['Hack and Slash', 'Bone Breaker', 'Bladesman', 'Fighting Stance', 'Dual Flurry'], { root: true }),
    perk('Hack and Slash', 0.8, 1.2, 3, 1, 30),
    perk('Bone Breaker', 2.2, 2.8, 3, 0, 30, [], {
      available: true,
      description: 'Attacks with maces ignore 25% of armor. Ranks 2 and 3 raise it to 50% and 75%.',
    }),
    perk('Bladesman', 3.3, 4.2, 3, 0, 30, [], { available: true }),
    perk('Fighting Stance', 4.5, 1.6, 1, 1, 20, ['Savage Strike', 'Critical Charge']),
    perk('Savage Strike', 4.2, 3.8, 1, 0, 50, ['Paralyzing Strike']),
    perk('Critical Charge', 5.4, 3.4, 1, 0, 50, ['Paralyzing Strike']),
    perk('Paralyzing Strike', 4.9, 5.5, 1, 0, 100),
    perk('Dual Flurry', 5.6, 0.2, 2, 1, 30, ['Dual Savagery']),
    perk('Dual Savagery', 5.9, 1.8, 1, 0, 70),
  ]
  const chain = (prefix: string, taken: number): Perk[] => [
    perk(`${prefix} I`, 2, 0, 3, Math.min(taken, 3), 0, [`${prefix} II`, `${prefix} III`], { root: true }),
    perk(`${prefix} II`, 1, 1.5, 1, taken > 3 ? 1 : 0, 30, [`${prefix} IV`]),
    perk(`${prefix} III`, 3, 1.8, 1, 0, 40, [`${prefix} IV`]),
    perk(`${prefix} IV`, 2.2, 3.5, 1, 0, 70),
  ]
  return {
    perkPoints: 2,
    skills: SKILLS.map(([skillId, name, tree, level], index) => {
      const perks = skillId === 'OneHanded' ? oneHanded : chain(name, index % 5)
      return {
        id: skillId,
        name,
        tree,
        level,
        progress: skillId === 'OneHanded' ? 0.62 : 0.3,
        ranksTaken: perks.reduce((n, p) => n + p.rank, 0),
        ranksTotal: perks.reduce((n, p) => n + p.ranks, 0),
        perks,
      }
    }),
  }
}
